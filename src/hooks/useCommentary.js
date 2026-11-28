import { useState, useEffect } from 'react';
import { supabase } from '../supabaseClient';

function useCommentary() {
    const [commentary, setCommentary] = useState(null);
    const [updatedAt, setUpdatedAt] = useState(null);
    const [loading, setLoading] = useState(true);
    const [error, setError] = useState(null);

    useEffect(() => {
        let active = true;

        async function fetchCommentary() {
            const { data, error } = await supabase
                .from('lab_commentary')
                .select('message, created_at')
                .order('created_at', { ascending: false })
                .order('id', { ascending: false })
                .limit(1)
                .maybeSingle();

            if (!active) return;

            if (error) {
                console.error(
                    'Unable to retrieve commentary:',
                    error.message
                );

                setCommentary(null);
                setUpdatedAt(null);
                setError('Unable to retrieve commentary.');
            } else {
                setCommentary(data?.message ?? null);
                setUpdatedAt(data?.created_at ?? null);
                setError(null);
            }

            setLoading(false);
        }

        // Retrieve commentary when the page opens.
        fetchCommentary();

        // Check periodically for newly generated commentary.
        const interval = setInterval(fetchCommentary, 60000);

        // Clean up when the component unmounts.
        return () => {
            active = false;
            clearInterval(interval);
        };
    }, []);

    return {
        commentary,
        updatedAt,
        loading,
        error
    };
}

export default useCommentary;