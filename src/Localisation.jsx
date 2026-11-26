import { useState, useEffect } from 'react';
import './Localisation.css';
import MovementHistory from './MovementHistory';
import { supabase } from './supabaseClient';

const LOCATION_TIMEOUT_MS = 60000;

function Localisation() {
    // Current zone of the mobile Pico
    const [currentZone, setCurrentZone] = useState(null);

    useEffect(() => {
        async function fetchLocation() {
            try {
                // Retrieve the most recent localisation reading
                const { data, error } = await supabase
                    .from('LocalisationData')
                    .select('sensorZone, timestamp')
                    .order('timestamp', { ascending: false })
                    .limit(1)
                    .maybeSingle();

                if (error) {
                    throw error;
                }

                console.log('Supabase localisation data:', data);

                const zone = Number(data?.sensorZone);

                // Calculate how long ago the Pico last reported its location
                const timestamp = data?.timestamp
                    ? new Date(data.timestamp).getTime()
                    : NaN;

                const readingAge = Date.now() - timestamp;

                // Only display a valid, recent location
                const isRecent =
                    Number.isFinite(timestamp) &&
                    readingAge >= 0 &&
                    readingAge <= LOCATION_TIMEOUT_MS;

                if (data && [1, 2, 3].includes(zone) && isRecent) {
                    setCurrentZone(zone);
                } else {
                    setCurrentZone(null);
                }

            } catch (error) {
                console.error('Location error:', error);
                setCurrentZone(null);
            }
        }

        // Fetch immediately when the page loads
        fetchLocation();

        // Refresh the Pico location every 2 seconds
        const interval = setInterval(fetchLocation, 2000);

        // Stop polling when the component unmounts
        return () => clearInterval(interval);
    }, []);

   return (
    <main className="localisation">
        <header className="location-header">
            <span className="location-eyebrow">
                02 / LOCALISATION
            </span>

            <h1>Laboratory localisation</h1>

            <p>
                Track the mobile Pico's location and explore
                its movement between laboratory zones.
            </p>
        </header>

        <section
            className="location-container"
            aria-labelledby="live-location-heading"
        >
            <div className="location-panel-heading">
                <div>
                    <h2 id="live-location-heading">
                        Live location
                    </h2>
                    <p>B076 laboratory · Three-zone layout</p>
                </div>

                <span
                    className={`location-live ${
                        currentZone === null
                            ? 'tracking-unavailable'
                            : 'tracking-active'
                    }`}
                >
                    <span className="tracking-dot" aria-hidden="true" />

                    {currentZone === null
                        ? 'Tracking unavailable'
                        : 'Live tracking'}
                </span>
            </div>

            <div
                className="zone-map"
                role="group"
                aria-label="Three-zone laboratory layout"
            >
                {[1, 2, 3].map((zone) => (
                    <div
                        key={zone}
                        className={`zone ${
                            currentZone === zone
                                ? 'zone-active'
                                : ''
                        }`}
                    >
                        <strong>Zone {zone}</strong>

                        {currentZone === zone && (
                            <span className="pico-marker">
                                ● Pico
                            </span>
                        )}
                    </div>
                ))}
            </div>

            <div
                className="location-result"
                role="status"
                aria-live="polite"
            >
                <span className="location-result-label">
                    Current location
                </span>

                <span
                    className={`location-status ${
                        currentZone === null
                            ? 'status-unavailable'
                            : 'status-located'
                    }`}
                >
                    {currentZone === null
                        ? 'Unavailable'
                        : `Zone ${currentZone}`}
                </span>
            </div>
        </section>

        <MovementHistory />

    </main>
    );
}

export default Localisation;
