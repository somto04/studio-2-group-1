import './Commentary.css';
import useCommentary from './hooks/useCommentary';

function Commentary() {
    const {
        commentary,
        updatedAt,
        loading,
        error
    } = useCommentary();
    const telegramUrl = import.meta.env.VITE_TELEGRAM_CHANNEL_URL;

    // Allow a 5 minute grace period after the scheduled update.
    const STALE_THRESHOLD_MS = 20 * 60 * 1000;

    const isStale = updatedAt &&
        Date.now() - new Date(updatedAt).getTime() > STALE_THRESHOLD_MS;

    return (
        <main className="commentary-page">
            <header className="commentary-header">
                <span className="commentary-eyebrow">
                    04 / COMMENTARY
                </span>

                <h1>Laboratory commentary</h1>

                <p>
                    Stay informed about activity and
                    conditions within B076.
                </p>
            </header>

            {/* Scheduled commentary information */}
            <section
                className="commentary-schedule"
                aria-labelledby="schedule-heading"
            >
                <div className="commentary-icon">
                    <svg
                        viewBox="0 0 24 24"
                        fill="none"
                        stroke="currentColor"
                        strokeWidth="1.5"
                        aria-hidden="true"
                    >
                        <circle cx="12" cy="12" r="9" />
                        <path d="M12 6v6l4 2" />
                    </svg>
                </div>

                <div>
                    <h2 id="schedule-heading">
                        Automated lab updates
                    </h2>

                    <p>
                        Commentary is scheduled every 15 minutes.
                    </p>
                </div>
            </section>

            {/* Latest generated commentary */}
            <section
                className="commentary-card"
                aria-labelledby="latest-commentary-heading"
            >
                <div className="commentary-card-header">
                    {isStale && (
                    <div className="commentary-stale" role="status">
                        <strong>Commentary update delayed</strong>
                        <p>
                            The latest update is overdue.
                            The information below may no longer
                            reflect current lab conditions.
                        </p>
                    </div>
                )}
                    <h2 id="latest-commentary-heading">
                        Latest commentary
                    </h2>

                    {updatedAt && (
                        <time dateTime={updatedAt}>
                            {new Date(updatedAt).toLocaleString('en-GB')}
                        </time>
                    )}
                </div>

                {loading ? (
                    <div className="commentary-empty" role="status">
                        <h3>Loading commentary</h3>
                        <p>Retrieving the latest laboratory update.</p>
                    </div>
                ) : commentary ? (
                    <div className="commentary-message">
                        {commentary}
                    </div>
                ) : (
                    <div className="commentary-empty" role="status">
                        <svg
                            viewBox="0 0 24 24"
                            fill="none"
                            stroke="currentColor"
                            strokeWidth="1.5"
                            aria-hidden="true"
                        >
                            <path d="M4 4h16v12H9l-5 4V4Z" />
                            <path d="M8 8h8M8 12h5" />
                        </svg>

                        <h3>Commentary unavailable</h3>

                        <p>
                            {error
                                ? 'Unable to retrieve the latest lab update.'
                                : 'No lab commentary is currently available.'}
                        </p>
                    </div>
                )}
            </section>

            {/* Telegram channel */}
            <section
                className="commentary-card telegram-card"
                aria-labelledby="telegram-heading"
            >
                <div className="telegram-content">
                    <div className="commentary-icon">
                        <svg
                            viewBox="0 0 24 24"
                            fill="none"
                            stroke="currentColor"
                            strokeWidth="1.5"
                            strokeLinejoin="round"
                            aria-hidden="true"
                        >
                            <path d="m3 10 18-7-7 18-4-7-7-4Z" />
                            <path d="m10 14 11-11" />
                        </svg>
                    </div>

                    <div>
                        <h2 id="telegram-heading">
                            B076 | Lab Commentary
                        </h2>

                        <p>
                            Follow automated laboratory
                            updates through Telegram.
                        </p>
                    </div>
                </div>

                {telegramUrl ? (
                    <a
                        className="telegram-link"
                        href={telegramUrl}
                        target="_blank"
                        rel="noopener noreferrer"
                    >
                        View Telegram channel ↗
                    </a>
                ) : (
                    <span className="telegram-unavailable">
                        Channel link unavailable
                    </span>
                )}
            </section>
        </main>
    );
}

export default Commentary;