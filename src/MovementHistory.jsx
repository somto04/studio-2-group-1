import { useState, useEffect } from 'react';
import { supabase } from './supabaseClient';

const REFRESH_INTERVAL = 15000;
const MAX_GAP_MS = 60000;

function MovementHistory() {
    const [selectedHour, setSelectedHour] = useState(23);
    const [selectedMinute, setSelectedMinute] = useState(0);
    const [now, setNow] = useState(() => Date.now());
    const [readings, setReadings] = useState([]);
    const [loading, setLoading] = useState(true);
    const [errorMessage, setErrorMessage] = useState('');

    // Keep the clock and movement history updated automatically.
    useEffect(() => {
        let active = true;

        async function fetchMovements() {
            const currentTime = Date.now();
            const startTime = new Date(
                currentTime - 25 * 60 * 60 * 1000
            ).toISOString();

            const { data, error } = await supabase
                .from('LocalisationData')
                .select('sensorZone, timestamp')
                .gte('timestamp', startTime)
                .order('timestamp', { ascending: true })
                .limit(10000);

            if (!active) return;

            setNow(currentTime);

            if (error) {
                console.error('Movement history error:', error);
                setErrorMessage('Unable to load movement history.');
            } else {
                setReadings(
                    (data ?? [])
                        .map((reading) => ({
                            zone: Number(reading.sensorZone),
                            time: new Date(reading.timestamp).getTime()
                        }))
                        .filter(
                            (reading) =>
                                [1, 2, 3].includes(reading.zone) &&
                                Number.isFinite(reading.time)
                        )
                );
                setErrorMessage('');
            }

            setLoading(false);
        }

        fetchMovements();

        const interval = setInterval(
            fetchMovements,
            REFRESH_INTERVAL
        );

        return () => {
            active = false;
            clearInterval(interval);
        };
    }, []);

    // Generate the previous 24 hours.
    const currentHourStart = new Date(now);
    currentHourStart.setMinutes(0, 0, 0);

    const hours = Array.from({ length: 24 }, (_, index) => {
        const date = new Date(currentHourStart);
        date.setHours(date.getHours() - (23 - index));
        return date;
    });

    const selectedHourStart = hours[selectedHour].getTime();
    const selectedHourEnd = selectedHourStart + 60 * 60 * 1000;

    const isCurrentHour = selectedHour === 23;

    // Include the reading immediately before the selected hour.
    // This allows us to identify the starting zone when data
    // continues across an hour boundary.
    const previousReading = readings
        .filter((reading) => reading.time < selectedHourStart)
        .at(-1);

    const hourReadings = readings.filter(
        (reading) =>
            reading.time >= selectedHourStart &&
            reading.time < selectedHourEnd
    );

    const relevantReadings = [
        ...(previousReading ? [previousReading] : []),
        ...hourReadings
    ];

    // Find the most recent reading at a particular timestamp.
    // A zone is only considered known for 60 seconds after
    // its last recorded reading.
    function zoneAtTime(timestamp) {
        const latestReading = relevantReadings
            .filter((reading) => reading.time <= timestamp)
            .at(-1);

        if (!latestReading) return null;

        const age = timestamp - latestReading.time;

        if (age > MAX_GAP_MS) return null;

        return latestReading.zone;
    }

    function getMinuteStatus(minute) {
        const minuteStart =
            selectedHourStart + minute * 60 * 1000;

        if (minuteStart > now) {
            return 'future';
        }

        return zoneAtTime(minuteStart) === null
            ? 'unknown'
            : 'recorded';
    }

    function zoneAtMinute(minute) {
        const timestamp =
            selectedHourStart + minute * 60 * 1000;

        if (timestamp > now) return null;

        return zoneAtTime(timestamp);
    }

    const selectedZone = zoneAtMinute(selectedMinute);
    const selectedStatus = getMinuteStatus(selectedMinute);

    function formatMovementTime(minute) {
        const date = new Date(selectedHourStart);
        date.setMinutes(minute);

        return date.toLocaleTimeString('en-GB', {
            hour: '2-digit',
            minute: '2-digit',
            second: '2-digit'
        });
    }

    function formatTimestamp(timestamp) {
        return new Date(timestamp).toLocaleTimeString('en-GB', {
            hour: '2-digit',
            minute: '2-digit',
            second: '2-digit'
        });
    }

    function changeHour(hourIndex) {
        setSelectedHour(hourIndex);
        setSelectedMinute(0);
    }

    function previousHour() {
        changeHour(Math.max(0, selectedHour - 1));
    }

    function nextHour() {
        changeHour(Math.min(23, selectedHour + 1));
    }

    // Record a movement only when consecutive readings
    // indicate different zones, with no large data gap.
    const zoneChanges = [];

    for (let index = 1; index < relevantReadings.length; index++) {
        const previous = relevantReadings[index - 1];
        const current = relevantReadings[index];

        if (
            current.time >= selectedHourStart &&
            current.time < selectedHourEnd &&
            current.time - previous.time <= MAX_GAP_MS &&
            current.zone !== previous.zone
        ) {
            zoneChanges.push({
                time: current.time,
                minute: Math.floor(
                    (current.time - selectedHourStart) / 60000
                ),
                previousZone: previous.zone,
                zone: current.zone
            });
        }
    }

    return (
        <section className="movement-history">
            <h2>Movement History</h2>
            <p>Track the Pico's movement between zones.</p>

            {/* Hour selection */}
            <div className="hour-carousel">
                <button
                    type="button"
                    onClick={previousHour}
                    disabled={selectedHour === 0}
                    aria-label="Previous hour"
                >
                    ‹
                </button>

                <div className="hour-options">
                    {Array.from({ length: 5 }, (_, index) => {
                        const startIndex = Math.max(
                            0,
                            Math.min(19, selectedHour - 2)
                        );

                        const hourIndex = startIndex + index;

                        return (
                            <button
                                key={hourIndex}
                                type="button"
                                className={
                                    hourIndex === selectedHour
                                        ? 'hour-active'
                                        : ''
                                }
                                onClick={() => changeHour(hourIndex)}
                                aria-pressed={hourIndex === selectedHour}
                            >
                                {hours[hourIndex].toLocaleTimeString(
                                    'en-GB',
                                    {
                                        hour: '2-digit',
                                        minute: '2-digit'
                                    }
                                )}
                            </button>
                        );
                    })}
                </div>

                <button
                    type="button"
                    onClick={nextHour}
                    disabled={selectedHour === 23}
                    aria-label="Next hour"
                >
                    ›
                </button>
            </div>

            <p className="selected-hour-label">
                Viewing:{' '}
                {hours[selectedHour].toLocaleDateString('en-GB', {
                    weekday: 'short',
                    day: 'numeric',
                    month: 'short'
                })}
                {' · '}
                {hours[selectedHour].toLocaleTimeString('en-GB', {
                    hour: '2-digit',
                    minute: '2-digit'
                })}
            </p>

            {errorMessage && (
                <p role="alert">{errorMessage}</p>
            )}

            {/* Zone timeline */}
            <div className="zone-timeline-card">
                <div className="timeline-heading">
                    <h3>Zone timeline</h3>
                    <span>60-minute overview</span>
                </div>

                <div className="zone-timeline">
                    {Array.from({ length: 60 }, (_, minute) => {
                        const status = getMinuteStatus(minute);
                        const zone = zoneAtMinute(minute);

                        const blockClass = zone
                            ? `zone-${zone}`
                            : status === 'future'
                                ? 'minute-future'
                                : 'minute-unknown';

                        const description = zone
                            ? `Zone ${zone}`
                            : status === 'future'
                                ? 'Future minute'
                                : 'No recorded data';

                        return (
                            <div
                                key={minute}
                                className={`minute-block ${blockClass}`}
                                title={`${formatMovementTime(minute)}: ${description}`}
                            />
                        );
                    })}
                </div>

                <div className="timeline-labels">
                    <span>00</span>
                    <span>15</span>
                    <span>30</span>
                    <span>45</span>
                    <span>60</span>
                </div>

                {/* Minute selection */}
                <input
                    className="minute-slider"
                    type="range"
                    min="0"
                    max="59"
                    value={selectedMinute}
                    onChange={(event) =>
                        setSelectedMinute(Number(event.target.value))
                    }
                    aria-label="Select minute"
                />

                <p className="minute-result">
                    {formatMovementTime(selectedMinute)}
                    {' · '}
                    {selectedZone
                        ? `Zone ${selectedZone}`
                        : selectedStatus === 'future'
                            ? 'Future minute'
                            : 'No recorded data'}
                </p>

                {/* Zone legend */}
                <div className="zone-legend">
                    <span>
                        <i className="legend-dot zone-1" />
                        Zone 1
                    </span>

                    <span>
                        <i className="legend-dot zone-2" />
                        Zone 2
                    </span>

                    <span>
                        <i className="legend-dot zone-3" />
                        Zone 3
                    </span>

                </div>
            </div>

            {/* Recorded movement events */}
            <div className="movement-events-card">
                <div className="timeline-heading">
                    <h3>Recorded movements</h3>
                    <span>{zoneChanges.length} zone changes</span>
                </div>

                <div className="movement-events-list">
                    {loading ? (
                        <p>Loading movement history...</p>
                    ) : zoneChanges.length === 0 ? (
                        <p>No movement data available for this hour.</p>
                    ) : (
                        zoneChanges.map((movement, index) => (
                            <button
                                key={`${movement.time}-${index}`}
                                type="button"
                                className="movement-event"
                                onClick={() =>
                                    setSelectedMinute(movement.minute)
                                }
                            >
                                <span
                                    className={`event-zone-dot zone-${movement.zone}`}
                                />

                                <span className="event-description">
                                    <strong>
                                        Zone {movement.previousZone} → Zone{' '}
                                        {movement.zone}
                                    </strong>

                                    <small>
                                        {formatTimestamp(movement.time)}
                                    </small>
                                </span>

                                <span className="event-arrow">↗</span>
                            </button>
                        ))
                    )}
                </div>
            </div>
        </section>
    );
}

export default MovementHistory;
