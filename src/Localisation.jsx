import { useState, useEffect } from 'react';
import './Localisation.css';

function Localisation() {
    // current zone of the pico
    const [currentZone, setCurrentZone] = useState(null); // start with no known location

    useEffect(() => {
        async function fetchLocation() {
            try {
                const response = await fetch('/location'); // get current zone from server pico

                if (!response.ok) {
                    throw new Error('Failed to fetch location');
                }

                const data = await response.json(); // read server response

                if ([1, 2, 3].includes(data.zone)) {
                    setCurrentZone(data.zone); // update website
                } else {
                    setCurrentZone(null);
                }
            } catch (error) {
                console.error('Location error', error);
                setCurrentZone(null);
            }
        }

        fetchLocation();

        const interval = setInterval(fetchLocation, 2000); // repeat every 2 seconds

        return () => clearInterval(interval); // stop repeated requests when component is removed
    }, []);

    function checkLocation() {
        setDisplayedZone(currentZone);
    }

    return (
        <main className="page localisation">
            <hi>Live Lab Location</hi>
            <p>Find the current zone of the Pico.</p>

            <p className="demo label">
                Simulation mode - no live sensor connected
            </p>

            <section className="location-panel" aria-label="Lab Location">
                <h2>B076 Lab</h2>

                <div className="zone-map" aria-label="Three-zone Lab map">
                    {[1, 2, 3].map((zone) => (
                        <div
                            key={zone}
                            className={`zone $(currentZone === zone ? 'zone-active' : ''}`}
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

                <p className="map-note">
                    Provisional layout. Measured B076 will replace.
                </p>

                <div className="location-result" role="status" aroa-live="polite">
                    {currentZone === null
                        ? 'Location unavailable - unable to determine Pico zone'
                        : `Pico is currently in Zone ${currentZone}`}
                </div>
            </section>

            <section className="simulation-controls">
                <h2>Test zone changes</h2>
                <p>
                    These buttons simulate the pico moving between zones (temporary)
                </p>

                {[1, 2, 3].map((zone) => (
                    <button
                        key={zone}
                        type="button"
                        onClick={() => setCurrentZone(zone)}
                        aria-pressed={currentZone === zone}
                    >
                        Simulate Zone {zone}
                    </button>
                ))}
                <button
                    type="button"
                    onClick={() => setCurrentZone(null)}
                    aria-pressed={currentZone === null}
                >
                    Simulate Signal Loss
                </button>
            </section>
        </main>
    );
}

export default Localisation;
