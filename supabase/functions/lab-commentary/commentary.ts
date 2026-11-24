// Environmental reading combined with its zone and timestamp.
export interface ClimateReading {
    temperatureC: number | null;
    soundLevel: number;
    lightC: number;
    CO2Level: string;
    sensorZone: number;
    timestamp: string;
}

// Supported lab activity classifications.
export type Busyness =
    | "not busy"
    | "moderately busy"
    | "very busy";

// Object interaction information.
export interface ObjectInteraction {
    description: string;
    timestamp: string;
}

// Combined information used to generate lab commentary.
export interface LabSnapshot {
    climate: ClimateReading[];
    busyness: Busyness | null;
    interactions: ObjectInteraction[] | null;
}

// Readings older than five minutes are stale.
export const STALE_THRESHOLD_MS = 5 * 60 * 1000;

// Determines whether a reading is recent enough to represent the current lab conditions.
export function isReadingFresh(
    timestamp: string,
    now: number = Date.now()
): boolean {
    const readingTime = Date.parse(timestamp);

    if (!Number.isFinite(readingTime)) {
        return false;
    }

    const age = now - readingTime;

    return age >= 0 && age <= STALE_THRESHOLD_MS;
}

// Selects the most recent environmental reading for each zone.
export function getLatestZoneReadings(readings: ClimateReading[]): ClimateReading[] {
    const latest = new Map<number, ClimateReading>();

    for (const reading of readings) {
        const timestamp = Date.parse(reading.timestamp);

        if (!Number.isFinite(timestamp)) {
            continue;
        }

        const existing = latest.get(reading.sensorZone);

        if (
            !existing ||
            timestamp > Date.parse(existing.timestamp)
        ) {
            latest.set(reading.sensorZone, reading);
        }
    }

    return Array.from(latest.values()).sort(
        (a, b) => a.sensorZone - b.sensorZone
    );
}

// Generates environmental commentary for all the three lab zones.
export function generateClimateCommentary(readings: ClimateReading[], now: number = Date.now()): string {
    const latest = getLatestZoneReadings(readings);

    const fresh = latest.filter(
        reading =>
            [1, 2, 3].includes(reading.sensorZone) &&
            isReadingFresh(reading.timestamp, now)
    );

    if (fresh.length === 0) {
        return "I'm waiting for new readings from our sensors. Hopefully I'll have more to share in the next update :)";
    }

    const lines: string[] = [];

    for (const zone of [1, 2, 3]) {
        const reading = fresh.find(
            item => item.sensorZone === zone
        );

        if (!reading) {
            lines.push(
                `I'm still waiting for an update from Zone ${zone}.`
            );
            continue;
        }

        const temperature =
            reading.temperatureC !== null &&
                Number.isFinite(reading.temperatureC)
                ? `sitting at ${reading.temperatureC.toFixed(1)}°C`
                : "currently missing a temperature reading";

        lines.push(
            `Zone ${zone} is ${temperature}, with a sound reading of ${reading.soundLevel} and a light reading of ${reading.lightC}.`
        );
    }

    return lines.join("\n\n");
}

// Combines environmental, busyness and object interaction nformation into a single lab commentary message.
export function generateCommentary(snapshot: LabSnapshot, now: number = Date.now()): string {
    const date = new Date(now);

    // Determine the greeting using the lab's local time.
    const hour = Number(
        date.toLocaleString("en-GB", {
            timeZone: "Europe/London",
            hour: "2-digit",
            hourCycle: "h23"
        })
    );

    const greeting =
        hour < 12
            ? "Good morning, B076! ☀️"
            : hour < 18
                ? "Good afternoon, B076! ☀️"
                : "Good evening, B076! 🌙";

    const timestamp = date.toLocaleString("en-GB", {
        timeZone: "Europe/London"
    });

    const climate = generateClimateCommentary(
        snapshot.climate,
        now
    );

    // Translate activity classifications into natural language.
    const activityMessages: Record<Busyness, string> = {
        "not busy":
            "It's fairly quiet in the lab right now.",
        "moderately busy":
            "There's a steady level of activity in the lab.",
        "very busy":
            "It's a busy period in B076 right now!"
    };

    const busyness =
        snapshot.busyness === null
            ? "I'm still waiting for an update on how busy the lab is."
            : activityMessages[snapshot.busyness];

    // Summarise reported object interactions.
    const interactions =
        snapshot.interactions === null
            ? "I don't have any object interaction information to share at the moment."
            : snapshot.interactions.length === 0
                ? "No object interactions have been reported during this period."
                : "Here's some activity from around the lab:\n" +
                snapshot.interactions
                    .map(item => `• ${item.description}`)
                    .join("\n");

    const farewell =
        hour < 12
            ? "Have a lovely morning!"
            : hour < 18
                ? "Have a productive afternoon!"
                : "Enjoy your evening!";

    return [
        greeting,
        "",
        "Here's your latest check-in from the smart lab.",
        "",
        "🌡 Around the lab",
        climate,
        "",
        "👥 How busy are we?",
        busyness,
        "",
        "💡 What's happening?",
        interactions,
        "",
        "I'll keep an eye on things and be back with another update soon.",
        "",
        `${farewell} 💚`,
        "",
        `Updated: ${timestamp}`,
        "— Your B076 Smart Lab Assistant"
    ].join("\n");
}
