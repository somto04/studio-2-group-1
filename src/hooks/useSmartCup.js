import { useState, useEffect } from 'react';
import { supabase } from '../supabaseClient';

// Convert database text values into numbers.
function parseReading(value, min, max) {
    if (
        value === null ||
        value === undefined ||
        String(value).trim() === ''
    ) {
        return null;
    }

    const number = Number(value);

    return Number.isFinite(number) &&
        number >= min &&
        number <= max
        ? number
        : null;
}

function useSmartCup() {
    const [reading, setReading] = useState(null);
    const [loading, setLoading] = useState(true);
    const [error, setError] = useState(null);

    useEffect(() => {
        let active = true;

        async function fetchReading() {
            const { data, error } = await supabase
                .from('tiltData')
                .select('tiltAngle, fluidLevel, timestamp')
                .order('timestamp', { ascending: false })
                .limit(1)
                .maybeSingle();

            if (!active) return;

            if (error) {
                console.error(
                    'Unable to retrieve smart cup data:',
                    error.message
                );

                setReading(null);
                setError('Unable to retrieve smart cup data.');
            } else {
                setReading(data);
                setError(null);
            }

            setLoading(false);
        }

        fetchReading();

        // Refresh the latest cup reading every two seconds.
        const interval = setInterval(fetchReading, 2000);

        return () => {
            active = false;
            clearInterval(interval);
        };
    }, []);

    const angle = parseReading(reading?.tiltAngle, 0, 360);
    const fillLevel = parseReading(reading?.fluidLevel, 0, 100);
    const updatedAt = reading?.timestamp ?? null;

    // Determine whether the device is reporting recent data.
    const age = updatedAt
        ? Date.now() - new Date(updatedAt).getTime()
        : Infinity;

    const deviceStatus = !updatedAt || !Number.isFinite(age)
        ? 'Unavailable'
        : age >= 0 && age <= 60000
            ? 'Reporting'
            : 'Not reporting';

    return {
        angle,
        fillLevel,
        updatedAt,
        deviceStatus,
        loading,
        error
    };
}

export default useSmartCup;