import { useState, useEffect } from 'react';
import './Localisation.css';
import MovementHistory from './MovementHistory';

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

    return (
        <main className="page localisation">
            <div className="location-container">
                <header className="location-header">
                    <h1>Live Lab Location</h1>
                    <p>Track the Pico's current zone.</p>
                </header>

                <section className="location-panel" aria-label="Lab Location">
                    <div className="location-panel-heading">
                        <div>
                            <h2>B076 Lab</h2>
                            <p> Three-zone layout</p>
                        </div>
                        <span className="location-live">● Live tracking</span>
                    </div>
                    

                    <div className="zone-map" aria-label="Three-zone Lab map">
                        {[1, 2, 3].map((zone) => (
                            <div
                                key={zone}
                                className={`zone ${currentZone === zone ? 'zone-active' : ''}`}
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
                </section>

                <div className="location-result" role="status" aria-live="polite">
                    <div>
                        <span className = "location-result-label">Current location</span>
                        <h2>
                            {currentZone === null
                                ? 'Location unavailable'
                                : `Zone ${currentZone}`}
                        </h2>
                    </div>

                    <span className="location-status">
                        {currentZone === null ? 'Waiting for Pico...' : 'Live location'}
                    </span>
                </div>
            </div>
            <MovementHistory />
        </main>
    );
}

export default Localisation;
