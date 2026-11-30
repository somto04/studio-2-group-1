// Follow this setup guide to integrate the Deno language server with your editor:
// https://deno.land/manual/getting_started/setup_your_environment
// This enables autocomplete, go to definition, etc.

import { createClient } from "@supabase/supabase-js";
import {
    generateCommentary,
    isReadingFresh,
    type ClimateReading,
    type LabSnapshot
} from "./commentary.ts";
import { sendTelegramMessage } from "./telegram.ts";
import { calculateDispensing } from "../_shared/dispensing.js";

// Initialise the Supabase database connection.
const supabase = createClient(
    Deno.env.get("SUPABASE_URL")!,
    Deno.env.get("SUPABASE_SERVICE_ROLE_KEY")!
);

// Retrieves the latest environmental reading from each zone.
async function fetchClimateReadings(): Promise<ClimateReading[]> {
    const readings: ClimateReading[] = [];

    for (const zone of [1, 2, 3]) {
        const { data, error } = await supabase
            .from("ClimateData")
            .select(`
                temperatureC,
                soundLevel,
                lightC,
                ids!inner (
                    timestamp,
                    sensorZone
                )
            `)
            .eq("ids.sensorZone", zone)
            .order("ids(timestamp)", {
                ascending: false
            })
            .limit(1)
            .maybeSingle();

        // Prevent database failures from being mistaken
        // for unavailable sensor readings.
        if (error) {
            console.error(
                `Climate query failed for Zone ${zone}:`,
                error.message
            );

            throw new Error("Unable to retrieve climate data.");
        }

        // A zone may not have any recorded measurements.
        if (!data) {
            continue;
        }

        const metadata = Array.isArray(data.ids)
            ? data.ids[0]
            : data.ids;

        if (!metadata) {
            continue;
        }

        readings.push({
            temperatureC: data.temperatureC,
            soundLevel: data.soundLevel,
            lightC: data.lightC,
            sensorZone: Number(metadata.sensorZone),
            timestamp: metadata.timestamp
        });
    }

    return readings;
}

// Retrieves and validates the latest busyness classification.
async function fetchBusyness(): Promise<LabSnapshot["busyness"]> {
    try {
        const { data, error } = await supabase
            .from("busyness")
            .select("busyness_rating, timestamp")
            .order("timestamp", {
                ascending: false
            })
            .limit(1)
            .maybeSingle();

        if (error) {
            console.error(
                "Busyness query failed:",
                error.message
            );

            return null;
        }

        // Reject missing or outdated readings.
        if (!data || !isReadingFresh(data.timestamp)) {
            return null;
        }

        // Normalise the classification.
        const status = String(data.busyness_rating ?? "")
            .trim()
            .toLowerCase();

        // Only accept recognised classifications.
        if (
            status === "not busy" ||
            status === "moderately busy" ||
            status === "very busy"
        ) {
            return status;
        }

        return null;

    } catch (error) {
        console.error("Unable to retrieve busyness:", error);
        return null;
    }
}

// get recent smart cup readings for commentary.
async function fetchSmartCupInteractions():
    Promise<LabSnapshot["interactions"]> {

    try {
        const now = new Date();

        const intervalStart = new Date(
            now.getTime() - 15 * 60 * 1000
        );

        const { data, error } = await supabase
            .from("tiltData")
            .select("tiltAngle, fluidLevel, timestamp")
            .gte("timestamp", intervalStart.toISOString())
            .lte("timestamp", now.toISOString())
            .order("timestamp", { ascending: true });

        if (error) {
            console.error(
                "Smart cup query failed:",
                error.message
            );

            return null;
        }

        if (!data || data.length === 0) {
            return null;
        }

        const interactions = [];
        const latest = data[data.length - 1];

        const age =
            now.getTime() - Date.parse(latest.timestamp);

        const angle = Number(latest.tiltAngle);
        const fluidLevel = Number(latest.fluidLevel);

        // Only describe the current cup state if recently reported.
        if (
            age >= 0 &&
            age <= 60 * 1000 &&
            latest.tiltAngle !== null &&
            latest.fluidLevel !== null &&
            String(latest.tiltAngle).trim() !== "" &&
            String(latest.fluidLevel).trim() !== "" &&
            Number.isFinite(angle) &&
            angle >= 0 &&
            angle <= 270 &&
            Number.isFinite(fluidLevel) &&
            fluidLevel >= 0 &&
            fluidLevel <= 100
        ) {
            interactions.push({
                description:
                    `The smart cup is at a tilt angle of ${angle.toFixed(1)}° ` +
                    `with an estimated fluid level of ${fluidLevel.toFixed(1)}%.`,
                timestamp: latest.timestamp
            });
        }

        // Reuse the same calculation as the website.
        const dispensing = calculateDispensing(data);

        if (
            dispensing.validComparisons > 0 &&
            dispensing.totalDispensed > 0
        ) {
            interactions.push({
                description:
                    `An estimated ${dispensing.totalDispensed.toFixed(2)} ` +
                    `percentage points of fluid were dispensed ` +
                    `during the last 15 minutes.`,
                timestamp: latest.timestamp
            });
        }

        if (
            interactions.length === 0 &&
            dispensing.validComparisons === 0
        ) {
            return null;
        }

        return interactions;

    } catch (error) {
        console.error(
            "Unable to retrieve smart cup activity:",
            error
        );

        return null;
    }
}

// Retrieve detected object movement from the last 15 minutes.
async function fetchObjectInteractions():
    Promise<LabSnapshot["interactions"]> {

    try {
        const now = new Date();

        const intervalStart = new Date(
            now.getTime() - 15 * 60 * 1000
        );

        const interactions = [];
        let hasReadings = false;

        for (const zone of [1, 2, 3]) {
            const { data, error } = await supabase
                .from("ClimateData")
                .select(`
                    objectAccessed,
                    ids!inner(timestamp, sensorZone)
                `)
                .eq("ids.sensorZone", zone)
                .gte("ids.timestamp", intervalStart.toISOString())
                .lte("ids.timestamp", now.toISOString())
                .not("objectAccessed", "is", null);

            if (error) {
                console.error(
                    `Object movement query failed for Zone ${zone}:`,
                    error.message
                );
                continue;
            }

            if (!data || data.length === 0) {
                continue;
            }

            hasReadings = true;

            const movement = data
                .filter(reading => reading.objectAccessed === true)
                .map(reading =>
                    Array.isArray(reading.ids)
                        ? reading.ids[0]
                        : reading.ids
                )
                .filter(metadata => metadata?.timestamp)
                .sort((a, b) =>
                    Date.parse(b.timestamp) -
                    Date.parse(a.timestamp)
                );

            if (movement.length > 0) {
                interactions.push({
                    description:
                        `Object movement was detected in Zone ${zone} ` +
                        `during the last 15 minutes.`,
                    timestamp: movement[0].timestamp
                });
            }
        }

        return hasReadings ? interactions : null;

    } catch (error) {
        console.error(
            "Unable to retrieve object movement:",
            error
        );

        return null;
    }
}

// Main entry point for the commentary service.
Deno.serve(async (request: Request) => {

    // Only accept POST requests.
    if (request.method !== "POST") {
        return Response.json(
            { error: "Method not allowed." },
            { status: 405 }
        );
    }

    // Restrict message delivery to authorised callers.
    const secret = Deno.env.get("COMMENTARY_TRIGGER_SECRET");

    if (
        !secret ||
        request.headers.get("x-commentary-secret") !== secret
    ) {
        return Response.json(
            { error: "Unauthorised." },
            { status: 401 }
        );
    }

    try {
        const climate = await fetchClimateReadings();
        const busyness = await fetchBusyness();

        const [smartCup, objectMovement] = await Promise.all([
            fetchSmartCupInteractions(),
            fetchObjectInteractions()
        ]);

        // Combine available interaction data without treating
        // unavailable services as confirmed inactivity.
        const interactions =
            smartCup === null && objectMovement === null
                ? null
                : [
                    ...(smartCup ?? []),
                    ...(objectMovement ?? [])
                ];

        const snapshot: LabSnapshot = {
            climate,
            busyness,
            interactions
        };

        // Generate the lab update.
        const commentary = generateCommentary(snapshot);

        // Store the generated commentary for the web interface.
        const { error: storageError } = await supabase
            .from("lab_commentary")
            .insert({
                message: commentary
            });

        // Log storage failures without interrupting Telegram delivery.
        if (storageError) {
            console.error(
                "Unable to store commentary:",
                storageError.message
            );
        }

        // Deliver the update to Telegram.
        const messageId = await sendTelegramMessage(commentary);

        console.log(
            `Commentary delivered. Message ID: ${messageId}`
        );

        return Response.json({
            success: true,
            messageId,
            commentary
        });

    } catch (error) {
        console.error(
            "Commentary service failed:",
            error instanceof Error
                ? error.message
                : "Unknown error"
        );

        return Response.json(
            {
                success: false,
                error: "Unable to deliver lab commentary."
            },
            { status: 500 }
        );
    }
});
