import { test } from 'node:test';
import assert from 'node:assert/strict';
import { calculateDispensing } from '../../supabase/functions/_shared/dispensing.js';

function createReading(seconds, fluidLevel) {
    return {
        timestamp: new Date(
            Date.UTC(2026, 10, 30, 10, 0, seconds)
        ).toISOString(),
        fluidLevel: String(fluidLevel)
    };
}

test('Calculates decreases in remaining fluid', () => {
    const result = calculateDispensing([
        createReading(0, 100),
        createReading(2, 85),
        createReading(4, 60)
    ]);

    assert.equal(result.totalDispensed, 40);
});

test('Does not count unchanged fluid levels', () => {
    const result = calculateDispensing([
        createReading(0, 80),
        createReading(2, 80)
    ]);

    assert.equal(result.totalDispensed, 0);
});

test('Handles refills without counting them as dispensing', () => {
    const result = calculateDispensing([
        createReading(0, 100),
        createReading(2, 60),
        createReading(4, 100),
        createReading(6, 90)
    ]);

    assert.equal(result.totalDispensed, 50);
});

test('Does not calculate dispensing across long reporting gaps', () => {
    const result = calculateDispensing([
        createReading(0, 100),
        createReading(120, 50)
    ]);

    assert.equal(result.totalDispensed, 0);
    assert.equal(result.validComparisons, 0);
});

test('Rejects invalid fluid levels', () => {
    const result = calculateDispensing([
        createReading(0, 100),
        createReading(2, -20),
        createReading(4, 150),
        createReading(6, 80)
    ]);

    assert.equal(result.totalDispensed, 20);
    assert.equal(result.validReadings, 2);
});

test('Handles empty datasets', () => {
    const result = calculateDispensing([]);

    assert.equal(result.totalDispensed, 0);
    assert.equal(result.validComparisons, 0);
});

test('Processes readings in chronological order', () => {
    const result = calculateDispensing([
        createReading(4, 60),
        createReading(0, 100),
        createReading(2, 80)
    ]);

    assert.equal(result.totalDispensed, 40);
});

test('Allocates dispensing to the correct hour', () => {
    const result = calculateDispensing([
        createReading(0, 100),
        createReading(2, 75)
    ]);

    const hour = new Date(
        createReading(2, 75).timestamp
    ).getHours();

    assert.equal(result.hourlyTotals[hour], 25);
});