import './BusynessCard.css';

// supported busyness classifications
const levels = [
    { value: 'not_busy', label: 'Not busy' },
    { value: 'moderately_busy', label: 'Moderately busy' },
    { value: 'very_busy', label: 'Very busy' }
];

function BusynessCard({ status = null, updatedAt = null }) {

    // Unrecognised or missing classifications remain unavailable
    const currentLevel = levels.find(level => level.value === status);

    const timestamp = updatedAt ? new Date(updatedAt) : null;

    const validTimestamp =
        timestamp && !Number.isNaN(timestamp.getTime());

    return (
        <section
            className="busyness-card"
            aria-labelledby="busyness-heading"
        >
            <div className="busyness-header">
                <h2 id="busyness-heading">
                    Current lab busyness
                </h2>

                <svg
                    width="24"
                    height="24"
                    viewBox="0 0 24 24"
                    fill="none"
                    stroke="currentColor"
                    strokeWidth="1.5"
                    aria-hidden="true"
                >
                    <circle cx="9" cy="7" r="3" />
                    <path d="M3 20v-3a6 6 0 0 1 12 0v3" />
                    <path d="M16 4a3 3 0 0 1 0 6" />
                    <path d="M21 20v-3a6 6 0 0 0-4-5.7" />
                </svg>
            </div>

            <div className="busyness-status" aria-live="polite">
                <p className="busyness-value">
                    {currentLevel?.label ?? 'Status unavailable'}
                </p>

                <div className="busyness-scale">
                    {levels.map(level => {
                        const isActive = level.value === status;

                        return (
                            <div
                                key={level.value}
                                className={`busyness-level ${level.value}
                                    ${isActive ? 'is-active' : ''}`}
                            >
                                <div
                                    className="busyness-bar"
                                    aria-hidden="true"
                                />

                                <span>
                                    {isActive && (
                                        <span aria-hidden="true">✓ </span>
                                    )}
                                    {level.label}

                                    {isActive && (
                                        <span className="visually-hidden">
                                            {' — Current classification'}
                                        </span>
                                    )}
                                </span>
                            </div>
                        );
                    })}
                </div>

                <div className="busyness-footer">
                    {currentLevel
                        ? validTimestamp
                            ? `Last updated: ${timestamp.toLocaleString('en-GB')}`
                            : 'Update time unavailable'
                        : 'Awaiting laboratory busyness data'}
                </div>
            </div>
        </section>
    );
}

export default BusynessCard;