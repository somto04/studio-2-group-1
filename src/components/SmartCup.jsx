import { useId } from 'react';

function SmartCup({ angle = null, fillLevel = null }) {
    const clipId = useId();

    const validAngle =
        Number.isFinite(angle) &&
        angle >= 0 &&
        angle <= 360;

    const validFill =
        Number.isFinite(fillLevel) &&
        fillLevel >= 0 &&
        fillLevel <= 100;

    /// The server stores tilt relative to the upright position.
    // 0 degrees is upright and 90 degrees is horizontal.
    const rotation = validAngle ? angle : 0;

    const liquidHeight = validFill
        ? (fillLevel / 100) * 130
        : 0;

    return (
        <svg
            className="smart-cup-svg"
            viewBox="0 0 320 320"
            role="img"
            aria-label={`Smart cup. ${
                validAngle
                    ? `Tilt angle ${angle} degrees.`
                    : 'Tilt angle unavailable.'
            } ${
                validFill
                    ? `Estimated fill ${fillLevel} percent.`
                    : 'Fluid level unavailable.'
            }`}
        >
            <defs>
                <clipPath id={clipId}>
                    <path
                        d="M95 85 H215 V195
                           Q215 215 195 215
                           H115 Q95 215 95 195 Z"
                    />
                </clipPath>
            </defs>

            <g
                className="cup-rotation"
                transform={`rotate(${rotation} 160 160)`}
            >
                {/* Cup handle */}
                <path
                    d="M215 105 H235
                       C275 105 275 175 215 175"
                    fill="none"
                    stroke="#147D60"
                    strokeWidth="6"
                />

                {/* Cup body */}
                <path
                    d="M95 85 H215 V195
                       Q215 215 195 215
                       H115 Q95 215 95 195 Z"
                    fill="#FCFAF5"
                />

                {/* Estimated fluid level */}
                {validFill && (
                    <rect
                        x="95"
                        y={215 - liquidHeight}
                        width="120"
                        height={liquidHeight}
                        fill="#B6D6C2"
                        clipPath={`url(#${clipId})`}
                    />
                )}

                {/* Cup outline */}
                <path
                    d="M95 85 H215 V195
                       Q215 215 195 215
                       H115 Q95 215 95 195 Z"
                    fill="none"
                    stroke="#147D60"
                    strokeWidth="4"
                    strokeLinejoin="round"
                />
            </g>
        </svg>
    );
}

export default SmartCup;