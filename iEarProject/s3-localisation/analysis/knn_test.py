import csv
from pathlib import Path
import math

# Find the data folder relative to this script
project_folder = Path(__file__).resolve().parent.parent
training_file = project_folder / "data" / "ble_training.csv"
testing_file = project_folder / "data" / "ble_testing.csv"


def load_data(filename):
    readings = []

    with open(filename, newline="") as file:
        reader = csv.DictReader(file)

        for row in reader:
            fingerprint = [
                float(row["B1"]),
                float(row["B2"]),
                float(row["B3"]),
                float(row["B4"]),
                float(row["B5"]),
                float(row["B6"])
            ]

            readings.append({
                "position": row["position"],
                "zone": int(row["zone"]),
                "rssi": fingerprint
            })

    return readings

def euclidean_distance(reading_a, reading_b):
    squared_differences = 0

    for i in range(6):
        difference = reading_a[i] - reading_b[i]
        squared_differences += difference ** 2

    return math.sqrt(squared_differences)


def manhattan_distance(reading_a, reading_b):
    total = 0

    for i in range(6):
        total += abs(reading_a[i] - reading_b[i])

    return total


def predict_zone_average(test_reading, training_data, distance_function):
    zone_distances = []

    for zone in [1, 2, 3]:
        zone_samples = [
            sample["rssi"]
            for sample in training_data
            if sample["zone"] == zone
        ]

        if not zone_samples:
            continue

        average_fingerprint = [
            sum(sample[i] for sample in zone_samples) / len(zone_samples)
            for i in range(6)
        ]

        distance = distance_function(
            test_reading,
            average_fingerprint
        )

        zone_distances.append((distance, zone))

    return min(zone_distances)[1]


def predict_zone(test_reading, training_data, k=3, distance_function=euclidean_distance):
    distances = []

    # Compare the new reading with every training fingerprint
    for training_sample in training_data:
        distance = distance_function(
            test_reading,
            training_sample["rssi"]
        )

        distances.append({
            "distance": distance,
            "zone": training_sample["zone"],
            "position": training_sample["position"]
        })

    # Sort fingerprints from closest to furthest
    distances.sort(key=lambda sample: sample["distance"])

    # Select the K nearest fingerprints
    nearest_neighbours = distances[:k]

    # Count how many neighbours belong to each zone
    zone_votes = {}

    for neighbour in nearest_neighbours:
        zone = neighbour["zone"]
        zone_votes[zone] = zone_votes.get(zone, 0) + 1

    # Choose the zone with the most votes
    predicted_zone = max(zone_votes, key=zone_votes.get)

    return predicted_zone

training_data = load_data(training_file)
testing_data = load_data(testing_file)

print("Training fingerprints:", len(training_data))
print("Testing fingerprints:", len(testing_data))

# Compare the first test fingerprint against the first training fingerprint
distance = euclidean_distance(
    testing_data[0]["rssi"],
    training_data[0]["rssi"]
)

print("Euclidean distance:", round(distance, 2))

print("\nFirst KNN prediction:")

first_test = testing_data[0]

predicted_zone = predict_zone(
    first_test["rssi"],
    training_data,
    k=3
)

print("Test position:", first_test["position"])
print("Actual zone:", first_test["zone"])
print("Predicted zone:", predicted_zone)

if predicted_zone == first_test["zone"]:
    print("Result: CORRECT")
else:
    print("Result: INCORRECT")


print("\nKNN Evaluation Results")
print("-" * 55)

distance_methods = {
    "Euclidean": euclidean_distance,
    "Manhattan": manhattan_distance
}

for method_name, distance_function in distance_methods.items():
    for k in [1, 3, 5]:
        correct = 0

        for test_sample in testing_data:
            prediction = predict_zone(
                test_sample["rssi"],
                training_data,
                k=k,
                distance_function=distance_function
            )

            if prediction == test_sample["zone"]:
                correct += 1

        accuracy = (correct / len(testing_data)) * 100

        print(
            f"{method_name}, K={k}: "
            f"{correct}/{len(testing_data)} correct "
            f"({accuracy:.1f}%)"
        )

print("\nLeave-One-Position-Out Evaluation")
print("-" * 55)

positions = sorted(set(sample["position"] for sample in training_data))

for method_name, distance_function in distance_methods.items():
    for k in [1, 3, 5]:
        total_correct = 0
        total_tested = 0

        for position in positions:
            # Exclude every reading from the test position
            train_subset = [
                sample for sample in training_data
                if sample["position"] != position
            ]

            test_subset = [
                sample for sample in training_data
                if sample["position"] == position
            ]

            for sample in test_subset:
                prediction = predict_zone(
                    sample["rssi"],
                    train_subset,
                    k=k,
                    distance_function=distance_function
                )

                if prediction == sample["zone"]:
                    total_correct += 1

                total_tested += 1

        accuracy = (total_correct / total_tested) * 100

        print(
            f"{method_name}, K={k}: "
            f"{total_correct}/{total_tested} correct "
            f"({accuracy:.1f}%)"
        )


print("\nAccuracy by Calibration Position")
print("-" * 60)

for position in positions:
    train_subset = [
        sample for sample in training_data
        if sample["position"] != position
    ]

    test_subset = [
        sample for sample in training_data
        if sample["position"] == position
    ]

    predictions = []

    for sample in test_subset:
        prediction = predict_zone(
            sample["rssi"],
            train_subset,
            k=1,
            distance_function=manhattan_distance
        )

        predictions.append(prediction)

    correct = sum(
        prediction == sample["zone"]
        for prediction, sample in zip(predictions, test_subset)
    )

    print(
        f"{position} | "
        f"Actual Zone: {test_subset[0]['zone']} | "
        f"Predictions: {predictions} | "
        f"Correct: {correct}/6"
    )


print("\nZone-Average Leave-One-Position-Out Evaluation")
print("-" * 55)

for method_name, distance_function in distance_methods.items():
    correct = 0
    total = 0

    for position in positions:
        train_subset = [
            sample for sample in training_data
            if sample["position"] != position
        ]

        test_subset = [
            sample for sample in training_data
            if sample["position"] == position
        ]

        for sample in test_subset:
            prediction = predict_zone_average(
                sample["rssi"],
                train_subset,
                distance_function
            )

            if prediction == sample["zone"]:
                correct += 1

            total += 1

    print(
        f"{method_name}: {correct}/{total} correct "
        f"({100 * correct / total:.1f}%)"
    )


print("\nManhattan Zone-Average Accuracy by Position")
print("-" * 60)

for position in positions:
    train_subset = [
        sample for sample in training_data
        if sample["position"] != position
    ]

    test_subset = [
        sample for sample in training_data
        if sample["position"] == position
    ]

    predictions = [
        predict_zone_average(
            sample["rssi"],
            train_subset,
            manhattan_distance
        )
        for sample in test_subset
    ]

    correct = sum(
        prediction == sample["zone"]
        for prediction, sample in zip(predictions, test_subset)
    )

    print(
        f"{position} | "
        f"Actual Zone: {test_subset[0]['zone']} | "
        f"Predictions: {predictions} | "
        f"Correct: {correct}/6"
    )


print("\nFinal Zone Reference Fingerprints")
print("-" * 65)

for zone in [1, 2, 3]:
    zone_readings = [
        sample["rssi"]
        for sample in training_data
        if sample["zone"] == zone
    ]

    average_fingerprint = [
        sum(reading[i] for reading in zone_readings) / len(zone_readings)
        for i in range(6)
    ]

    formatted_values = ", ".join(
        f"{value:.2f}" for value in average_fingerprint
    )

    print(f"Zone {zone}: {{{formatted_values}}}")







