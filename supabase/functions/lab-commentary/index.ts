// Follow this setup guide to integrate the Deno language server with your editor:
// https://deno.land/manual/getting_started/setup_your_environment
// This enables autocomplete, go to definition, etc.

import { createClient } from "@supabase/supabase-js";

import {
    generateCommentary,
    type ClimateReading,
    type LabSnapshot
} from "./commentary.ts";

import { sendTelegramMessage } from "./telegram.ts";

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

        // Pending services will be integrated here.
        const snapshot: LabSnapshot = {
            climate,
            busyness: null,
            interactions: null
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
