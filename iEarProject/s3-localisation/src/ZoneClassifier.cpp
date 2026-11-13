#include "ZoneClassifier.h"
#include <climits>
#include <Arduino.h>

// First 9 complete readings at each location
// Coordinates are in centimetres
// AP order: AP1, AP2, AP3, AP4, AP5, AP6

// Average RSSI fingerprints from nine readings per location
// Format: {{AP1, AP2, AP3, AP4, AP5, AP6}, X, Y}

static const ReferenceFingerprint calibration[] = {

    // WAP1 - Zone 1
    {{-25, -74, -56, -63, -64, -53}, 0, 240},

    // WAP2 - Zone 2 boundary
    {{-66, -80, -56, -57, -59, -49}, 540, 0},

    // WAP3 - Zone 3
    {{-57, -58, -72, -68, -60, -75}, 1620, 210},

    // WAP4 - Zone 3
    {{-66, -57, -47, -81, -49, -63}, 1560, 990},

    // WAP5 - Zone 2
    {{-58, -45, -59, -54, -43, -57}, 960, 990},

    // WAP6 - Zone 1
    {{-59, -79, -66, -66, -63, -55}, 0, 570},

    // Zone 1 centre
    {{-74, -54, -48, -64, -65, -57}, 270, 495},

    // Zone 2 centre
    {{-58, -66, -60, -56, -57, -59}, 810, 495},

    // Zone 3 centre
    {{-59, -51, -49, -58, -58, -66}, 1350, 495}

};

constexpr int K = 3;

constexpr int SAMPLE_COUNT =
    sizeof(calibration) / sizeof(calibration[0]);

// Calculate squared Euclidean distance
long calculateDistance(
    const RSSIFingerprint &a,
    const RSSIFingerprint &b
) {
    long distance = 0;

    for (int i = 0; i < NUM_ACCESS_POINTS; i++) {
        long difference =
            (long)a.rssi[i] - b.rssi[i];

        distance += difference * difference;
    }

    return distance;
}

// Estimate position using the three nearest fingerprints
LocationEstimate estimateLocation(
    const RSSIFingerprint &reading
) {
    long nearestDistances[K] = {
        LONG_MAX, LONG_MAX, LONG_MAX
    };

    int nearestIndices[K] = {-1, -1, -1};

    // Search all 81 fingerprints
    for (int sample = 0; sample < SAMPLE_COUNT; sample++) {

        long distance = calculateDistance(
            reading,
            calibration[sample].fingerprint
        );

        // Insert into the sorted nearest-neighbour list
        for (int i = 0; i < K; i++) {

            if (distance < nearestDistances[i]) {

                for (int j = K - 1; j > i; j--) {
                    nearestDistances[j] =
                        nearestDistances[j - 1];

                    nearestIndices[j] =
                        nearestIndices[j - 1];
                }

                nearestDistances[i] = distance;
                nearestIndices[i] = sample;

                break;
            }
        }
    }

    Serial.println("\n--- KNN Nearest Neighbours ---");

    for (int i = 0; i < K; i++) {
        int index = nearestIndices[i];

        Serial.printf(
            "Neighbour %d | Reference %d | X=%d | Y=%d | Distance=%ld\n",
            i + 1,
            index,
            calibration[index].x,
            calibration[index].y,
            nearestDistances[i]
        );
    }

    Serial.println("------------------------------");

    // Average the coordinates of the 3 nearest matches
    // Distance-weighted KNN voting for zone classification
double zoneWeights[3] = {0.0, 0.0, 0.0};

for (int i = 0; i < K; i++) {

    int index = nearestIndices[i];

    int x = calibration[index].x;

    // Determine which zone the reference belongs to
    int zone;

    if (x < 540) {
        zone = 1;
    } else if (x < 1080) {
        zone = 2;
    } else {
        zone = 3;
    }

    // Give closer fingerprints more influence
    double weight = 1.0 / (nearestDistances[i] + 1.0);

    zoneWeights[zone - 1] += weight;
}

// Select the zone with the highest total weight
int predictedZone = 1;

for (int zone = 2; zone <= 3; zone++) {

    if (zoneWeights[zone - 1] >
        zoneWeights[predictedZone - 1]) {

        predictedZone = zone;
    }
}

// Use the closest fingerprint's coordinates for display
int closestIndex = nearestIndices[0];

int estimatedX = calibration[closestIndex].x;
int estimatedY = calibration[closestIndex].y;

Serial.printf(
    "Zone votes | Z1=%.5f | Z2=%.5f | Z3=%.5f\n",
    zoneWeights[0],
    zoneWeights[1],
    zoneWeights[2]
);

return {estimatedX, estimatedY, predictedZone};
}

// Existing main.cpp can continue calling this function
int classifyZone(RSSIFingerprint reading) {
    return estimateLocation(reading).zone;
}