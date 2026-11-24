import {
    assert,
    assertEquals,
    assertStringIncludes
} from "jsr:@std/assert@1";

import {
    isReadingFresh,
    getLatestZoneReadings,
    generateCommentary,
    type ClimateReading,
    type LabSnapshot
} from "./commentary.ts";

// Fixed reference time
const NOW = Date.parse("2026-11-24T12:00:00Z");

// Creates a sample environmental reading
function createReading(
    overrides: Partial<ClimateReading> = {}
): ClimateReading {
    return {
        temperatureC: 23.31,
        soundLevel: 44.46,
        lightC: 23,
        CO2Level: "-1",
        sensorZone: 1,
        timestamp: new Date().toISOString(),
        ...overrides
    };
}

// Creates a snapshot with default unavailable services
function createSnapshot(
    overrides: Partial<LabSnapshot> = {}
): LabSnapshot {
    return {
        climate: [],
        busyness: null,
        interactions: null,
        ...overrides
    };
}

// Sensor freshness validation
Deno.test("UT01 - Accept fresh sensor reading", () => {
    const timestamp = new Date(NOW - 60000).toISOString();

    assertEquals(isReadingFresh(timestamp, NOW), true);
});

Deno.test("UT02 - Reject stale sensor reading", () => {
    const timestamp = new Date(NOW - 600000).toISOString();

    assertEquals(isReadingFresh(timestamp, NOW), false);
});

Deno.test("UT03 - Reject invalid timestamp", () => {
    assertEquals(isReadingFresh("invalid", NOW), false);
});

Deno.test("UT04 - Reject future timestamp", () => {
    const timestamp = new Date(NOW + 60000).toISOString();

    assertEquals(isReadingFresh(timestamp, NOW), false);
});

Deno.test("UT05 - Accept five-minute freshness boundary", () => {
    const timestamp = new Date(NOW - 300000).toISOString();

    assertEquals(isReadingFresh(timestamp, NOW), true);
});

// Latest reading selection
Deno.test("UT06 - Select latest reading for each zone", () => {
    const older = createReading({
        sensorZone: 1,
        timestamp: new Date(NOW - 60000).toISOString()
    });

    const newer = createReading({
        sensorZone: 1,
        timestamp: new Date(NOW).toISOString()
    });

    const secondZone = createReading({
        sensorZone: 2,
        timestamp: new Date(NOW).toISOString()
    });

    const result = getLatestZoneReadings([
        newer,
        secondZone,
        older
    ]);

    assertEquals(result.length, 2);
    assertEquals(result[0], newer);
    assertEquals(result[1], secondZone);
});

// Environmental commentary
Deno.test("UT07 - Include fresh environmental measurements", () => {
    const snapshot = createSnapshot({
        climate: [createReading()]
    });

    const result = generateCommentary(snapshot);

    assertStringIncludes(result, "Zone 1");
    assertStringIncludes(result, "23.3");
    assertStringIncludes(result, "44.46");
});

Deno.test("UT08 - Handle missing zone readings", () => {
    const snapshot = createSnapshot({
        climate: [createReading()]
    });

    const result = generateCommentary(snapshot);

    assertStringIncludes(result, "Zone 2");
    assertStringIncludes(result, "Zone 3");
    assertStringIncludes(result, "waiting");
});

Deno.test("UT09 - Exclude stale environmental measurements", () => {
    const snapshot = createSnapshot({
        climate: [
            createReading({
                temperatureC: 99.99,
                timestamp: new Date(
                    Date.now() - 600000
                ).toISOString()
            })
        ]
    });

    const result = generateCommentary(snapshot);

    assertStringIncludes(result, "waiting");
    assert(!result.includes("99.99"));
    assert(!result.includes("100.0"));
});

// Busyness commentary
Deno.test("UT10 - Handle unavailable busyness data", () => {
    const result = generateCommentary(createSnapshot());

    assertStringIncludes(
        result,
        "waiting for an update on how busy"
    );
});

Deno.test("UT11 - Include available busyness information", () => {
    const snapshot = createSnapshot({
        busyness: "very busy"
    });

    const result = generateCommentary(snapshot);

    assertStringIncludes(result.toLowerCase(), "busy");

    assert(
        !result.includes("waiting for an update on how busy")
    );
});

// Object interaction commentary
Deno.test("UT12 - Handle unavailable interaction data", () => {
    const result = generateCommentary(createSnapshot());

    assertStringIncludes(
        result,
        "I don't have any object interaction information"
    );
});

Deno.test("UT13 - Include reported object interaction", () => {
    const snapshot = createSnapshot({
        interactions: [
            {
                description: "An object was accessed in Zone 1.",
                timestamp: new Date().toISOString()
            }
        ]
    });

    const result = generateCommentary(snapshot);

    assertStringIncludes(
        result,
        "An object was accessed in Zone 1."
    );
});

Deno.test("UT14 - Handle no reported interactions", () => {
    const snapshot = createSnapshot({
        interactions: []
    });

    const result = generateCommentary(snapshot);

    assertStringIncludes(result.toLowerCase(), "interaction");

    assert(
        !result.includes(
            "I don't have any object interaction information"
        )
    );
});