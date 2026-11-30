import { useState } from 'react';
import { supabase } from '../supabaseClient';
import { calculateDispensing } from '../../supabase/functions/_shared/dispensing.js';

function useDispensingReport() {
    const [report, setReport] = useState(null);
    const [loading, setLoading] = useState(false);
    const [error, setError] = useState(null);

    async function generateReport(selectedDate) {
        setLoading(true);
        setError(null);
        setReport(null);

        try {

            const start = new Date(`${selectedDate}T00:00:00`);
            const end = new Date(start);

            end.setDate(end.getDate() + 1);

            const readings = [];
            const pageSize = 1000;

            let offset = 0;

            while (true) {
                const { data, error } = await supabase
                    .from('tiltData')
                    .select('timestamp, tiltAngle, fluidLevel')
                    .gte('timestamp', start.toISOString())
                    .lt('timestamp', end.toISOString())
                    .order('timestamp', { ascending: true })
                    .range(offset, offset + pageSize - 1);

                if (error) {
                    throw error;
                }

                readings.push(...data);

                if (data.length < pageSize) {
                    break;
                }

                offset += pageSize;
            }

            // Calculate the estimated dispensing activity.
            const result = calculateDispensing(readings);

            setReport({
                ...result,
                date: selectedDate,
                readingCount: readings.length
            });

        } catch (error) {
            console.error(
                'Unable to generate dispensing report:',
                error.message
            );

            setError('Unable to generate dispensing report.');

        } finally {
            setLoading(false);
        }
    }

    return {
        report,
        loading,
        error,
        generateReport
    };
}

export default useDispensingReport;