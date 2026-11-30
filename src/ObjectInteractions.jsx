import './ObjectInteractions.css';
import SmartCup from './components/SmartCup';
import DispensingReport from './components/DispensingReport';
import LightingCard from './components/LightingCard';
import useSmartCup from './hooks/useSmartCup';

function ObjectInteractions() {
    // Temporary unavailable states until database integration.
    const {
        angle,
        fillLevel,
        deviceStatus,
        updatedAt,
        loading,
        error
    } = useSmartCup();

    return (
        <main className="objects-page">
            <header className="objects-header">
                <span className="objects-eyebrow">
                    03 / OBJECT INTERACTIONS
                </span>

                <h1>Object interactions</h1>

                <p>
                    Monitor connected objects and intelligent lighting within the lab.
                </p>
            </header>

            {/* Smart cup */}
            <section
                className="object-section"
                aria-labelledby="smart-cup-heading"
            >
                <div className="object-section-heading">
                    <h2 id="smart-cup-heading">Smart cup</h2>
                    <p>
                        Monitor the cup's orientation and
                        estimated fluid level.
                    </p>
                </div>

                <div className="smart-cup-card">
                    <div className="smart-cup-visual">
                        <SmartCup
                            angle={angle}
                            fillLevel={fillLevel}
                        />

                        <span className="cup-visual-caption">
                            {angle === null
                                ? 'Orientation unavailable'
                                : 'Current cup orientation'}
                        </span>
                    </div>

                    <div className="cup-metrics">

                        <div className="cup-metric">
                            <span>Tilt angle</span>
                            <strong>
                                {angle === null
                                    ? '—'
                                    : `${angle}°`}
                            </strong>
                        </div>

                        <div className="cup-metric">
                            <span>Estimated fill level</span>
                            <strong>
                                {fillLevel === null
                                    ? '—'
                                    : `${fillLevel}%`}
                            </strong>
                        </div>

                        <div className="cup-metric">
                            <span>Device status</span>
                            <strong>
                                {loading
                                    ? 'Loading...'
                                    : error
                                        ? 'Unavailable'
                                        : deviceStatus}
                            </strong>
                        </div>

                        <div className="cup-metric">
                            <span>Last updated</span>
                            <strong className="cup-timestamp">
                                {updatedAt
                                    ? new Date(updatedAt)
                                        .toLocaleString('en-GB')
                                    : 'Unavailable'}
                            </strong>
                        </div>

                    </div>
                </div>
            </section>
            <DispensingReport />
            {/* lighting */}
            <section
                className="object-section"
                aria-labelledby="lighting-heading"
            >
                <div className="object-section-heading">
                    <h2 id="lightinunsg-heading">
                        Intelligent lighting
                    </h2>

                    <p>
                        Monitor LED activity and brightness
                        across the three laboratory zones.
                    </p>
                </div>

                <div className="lighting-grid">
                    {[1, 2, 3].map((zone) => (
                        <LightingCard
                            key={zone}
                            zone={zone}
                        />
                    ))}
                </div>
            </section>
        </main>
    );
}

export default ObjectInteractions;