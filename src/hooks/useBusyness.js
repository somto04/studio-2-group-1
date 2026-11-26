import { useEffect, useState } from 'react';
import { supabase } from '../supabaseClient.js';

// Convert database classifications to the UI's supported format
function normaliseStatus(value) {
    const status = String(value ?? '')
        .trim()
        .toLowerCase()
        .replace(/\s+/g, '_');

    const validStatuses = [
        'not_busy',
        'moderately_busy',
        'very_busy'
    ];

    return validStatuses.includes(status) ? status : null;
}

function useBusyness() {
    const [status, setStatus] = useState(null);
    const [updatedAt, setUpdatedAt] = useState(null);

    useEffect(() => {
        let active = true;

        async function fetchBusyness() {
            const { data, error } = await supabase
                .from('busyness')
                .select('busyness_rating, timestamp')
                .order('timestamp', { ascending: false })
                .limit(1);

            // Prevent updates after the component unmounts
            if (!active) return;

            if (error || !data?.length) {
                setStatus(null);
                setUpdatedAt(null);
                return;
            }

            setStatus(normaliseStatus(data[0].busyness_rating));
            setUpdatedAt(data[0].timestamp);
        }

        fetchBusyness();

        // Preserve the existing five-second refresh interval
        const interval = setInterval(fetchBusyness, 5000);

        return () => {
            active = false;
            clearInterval(interval);
        };
    }, []);

    return { status, updatedAt };
}

export default useBusyness;