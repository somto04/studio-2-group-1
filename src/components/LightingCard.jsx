function LightingCard({ zone, isOn = null, brightness = null }) {
    const validStatus = typeof isOn === 'boolean';

    const validBrightness =
        Number.isFinite(brightness) &&
        brightness >= 0 &&
        brightness <= 100;

    const status = !validStatus
        ? 'Unavailable'
        : isOn
            ? 'On'
            : 'Off';

    return (
        <article className="lighting-card">
            <div className="lighting-card-header">
                <h3>Zone {zone}</h3>

                <span className={`lighting-status ${
                    !validStatus
                        ? 'lighting-unavailable'
                        : isOn
                            ? 'lighting-on'
                            : 'lighting-off'
                }`}>
                    {status}
                </span>
            </div>

            <div className={`lighting-icon ${
                isOn === true ? 'light-active' : ''
            }`}>
                <svg
                    viewBox="0 0 24 24"
                    fill="none"
                    stroke="currentColor"
                    strokeWidth="1.5"
                    strokeLinecap="round"
                    strokeLinejoin="round"
                    aria-hidden="true"
                >
                    <path d="M9 18h6M10 22h4" />
                    <path d="M9 18c0-3-4-4-4-9a7 7 0 0 1 14 0c0 5-4 6-4 9" />
                </svg>
            </div>

            <div className="lighting-brightness">
                <span>Brightness</span>

                <strong>
                    {validBrightness ? `${brightness}%` : '—'}
                </strong>
            </div>

            <div
                className="brightness-track"
                aria-hidden="true"
            >
                {validBrightness && (
                    <div
                        className="brightness-fill"
                        style={{ width: `${brightness}%` }}
                    />
                )}
            </div>
        </article>
    );
}

export default LightingCard;