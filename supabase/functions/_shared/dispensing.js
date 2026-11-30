const MAX_READING_GAP_MS = 60 * 1000;

// Validate the fluid percentage received from Supabase.
function parseFluidLevel(value) {
    if (
        value === null ||
        value === undefined ||
        String(value).trim() === ''
    ) {
        return null;
    }

    const number = Number(value);

    return Number.isFinite(number) &&
        number >= 0 &&
        number <= 100
        ? number
        : null;
}

// Calculate estimated dispensing from server-processed fluid levels.
export function calculateDispensing(readings) {
    const hourlyTotals = Array(24).fill(null);

    let totalDispensed = 0;
    let previousReading = null;
    let validReadings = 0;
    let validComparisons = 0;

    const sortedReadings = [...readings].sort(
        (a, b) => new Date(a.timestamp) - new Date(b.timestamp)
    );

    for (const reading of sortedReadings) {
        const fluidLevel = parseFluidLevel(reading.fluidLevel);
        const timestamp = new Date(reading.timestamp);

        if (
            fluidLevel === null ||
            !Number.isFinite(timestamp.getTime())
        ) {
            continue;
        }

        validReadings++;

        if (
            !previousReading ||
            timestamp - previousReading.timestamp > MAX_READING_GAP_MS
        ) {
            previousReading = { fluidLevel, timestamp };
            continue;
        }

        const hour = timestamp.getHours();

        validComparisons++;

        if (hourlyTotals[hour] === null) {
            hourlyTotals[hour] = 0;
        }

        const decrease =
            previousReading.fluidLevel - fluidLevel;

        if (decrease > 0) {
            totalDispensed += decrease;
            hourlyTotals[hour] += decrease;
        }

        previousReading = { fluidLevel, timestamp };
    }

    return {
        totalDispensed,
        hourlyTotals,
        validReadings,
        validComparisons
    };
}