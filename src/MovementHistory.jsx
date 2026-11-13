import { useState, useEffect, useRef } from 'react';
import { Line } from 'react-chartjs-2';
import {
    Chart as ChartJS,
    CategoryScale,
    LinearScale,
    PointElement,
    LineElement,
    Tooltip,
    Legend
} from 'chart.js';

ChartJS.register(
    CategoryScale,
    LinearScale,
    PointElement,
    LineElement,
    Tooltip,
    Legend
);

const DAY_MS = 24 * 60 * 60 * 1000;

const views = {
    seconds: {
        duration: 60 * 1000,
        step: 1000
    },
    minutes: {
        duration: 60 * 60 * 1000,
        step: 60 * 1000
    },
    hours: {
        duration: 6 * 60 * 60 * 1000,
        step: 60 * 60 * 1000
    }

};

function MovementHistory() {
    const [timeRange, setTimeRange] = useState('seconds');
    const [selectedHour, setSelectedHour] = useState(23);
    const [selectedMinute, setSelectedMinute] = useState(0);
    const [selectedMovement, setSelectedMovement] = useState(null);
    const [recordedMovements, setRecordedMovements] = useState([]);
    const [historyLoading, setHistoryLoading] = useState(true);
    const [historyError, setHistoryError] = useState('');
    const [offsetMs, setOffsetMs] = useState(DAY_MS - views.seconds.duration);
    const [now, setNow] = useState(() => Date.now());
    const timelineRef = useRef(null);

    useEffect(() => {
        const interval = setInterval(() => {
            setNow(Date.now());
        }, 1000);

        return () => clearInterval(interval);
    }, []);

    useEffect(() => {
        let active = true;

        async function fetchMovementHistory() {
            try {
                const response = await fetch('/api/movement-history');

                if (!response.ok) {
                    throw new Error('Unable to retrieve movement history');
                }

                const data = await response.json();
                console.log('SQLite movement history:', data);

                if (active) {
                    setRecordedMovements(data);
                    setHistoryError('');
                }
            } catch (error) {
                if (active) {
                    setHistoryError(error.message);
                }
            } finally {
                if (active) {
                    setHistoryLoading(false);
                }
            }
        }

        fetchMovementHistory();

        const interval = setInterval(fetchMovementHistory, 3000);

        return () => {
            active = false;
            clearInterval(interval);
        };
    }, []);

    const view = views[timeRange];
    const maxOffset = DAY_MS - view.duration;

    const windowStart = now - DAY_MS + offsetMs;
    const windowEnd = windowStart + view.duration;

    const currentHourStart = new Date(now);
    currentHourStart.setMinutes(0, 0, 0);

    const hours = Array.from({ length: 24 }, (_, index) => {
        const date = new Date(currentHourStart);

        date.setHours(date.getHours() - (23 - index));

        return date;
    });

    const selectedHourStart = hours[selectedHour].getTime();

    const selectedHourEnd = selectedHourStart + 60 * 60 * 1000;

    const hourlyMovements = recordedMovements.filter((movement) => {
        const timestamp = new Date(movement.timestamp).getTime();

        return timestamp >= selectedHourStart &&
            timestamp < selectedHourEnd &&
            timestamp <= now;
    });

    console.log('Selected hour movemements:', hourlyMovements);

    const demoMovements = [
        { minute: 0, zone: 1 },
        { minute: 8, zone: 2 },
        { minute: 17, zone: 3 },
        { minute: 25, zone: 1 },
        { minute: 43, zone: 2 },
        { minute: 55, zone: 3 }
    ];

    const visibleMovements = demoMovements.filter((movement) => {
        const movementTime = selectedHourStart + movement.minute * 60 * 1000;

        return movementTime <= now;
    })

    function formatMovementTime(minute) {
        const date = new Date(selectedHourStart);
        date.setMinutes(minute);

        return date.toLocaleTimeString('en-GB', {
            hour: '2-digit',
            minute: '2-digit',
            second: '2-digit'
        });
    }

    const zoneAtMinute = (minute) => {
        const minuteTime = selectedHourStart + minute * 60 * 1000;

        const latestMovement = recordedMovements.filter((movement) => {
            const eventTime = new Date(movement.timestamp).getTime();

            return eventTime <= minuteTime && eventTime <= now;
        }).at(-1);

        return latestMovement ? latestMovement.zone : null;
    };

    const selectedZone = selectedMovement
        ? selectedMovement.zone
        : zoneAtMinute(selectedMinute);

    const selectedTime = selectedHourStart + selectedMinute * 60 * 1000;
    const isFutureMinute = selectedTime > now;

    function changeRange(range) {
        setTimeRange(range);
        setOffsetMs(DAY_MS - views[range].duration);
    }

    function previousHour() {
        setSelectedHour((hour) => Math.max(0, hour - 1));
        setSelectedMovement(null);
    }

    function nextHour() {
        setSelectedHour((hour) => Math.min(23, hour + 1));
    }

    // temporary demo data
    const movements = [
        { timestampMs: 0, zone: 1 },
        { timestampMs: 10000, zone: 2 },
        { timestampMs: 20000, zone: 3 },
        { timestampMs: 45000, zone: 2 },
        { timestampMs: 60000, zone: 1 },
    ];

    const chartData = {
        /*labels: movements.map(
            (event) => `${event.timestampMs / 1000}s`
        ),*/
        datasets: [
            {
                label: 'Pico Zone',
                data: movements.map((event) => ({
                    x: now - 60000 + event.timestampMs,
                    y: event.zone
                })),
                stepped: true,
                borderColor: '#2563eb',
                backgroundColor: '#2563eb',
                tension: 0
            }
        ]
    };

    const chartOptions = {
        responsive: true,
        scales: {
            y: {
                min: 1,
                max: 3,
                ticks: {
                    stepSize: 1,
                    callback: (value) => `Zone ${value}`
                }
            },
            x: {
                type: 'linear',
                min: windowStart,
                max: windowEnd,
                ticks: {
                    maxTicksLimit: 7,
                    callback: (value) =>
                        new Date(value).toLocaleTimeString('en-GB', {
                            hour: '2-digit',
                            minute: '2-digit',
                            second: timeRange === 'seconds'
                                ? '2-digit'
                                : undefined
                        })
                },
                title: {
                    display: true,
                    text: 'Time'
                }
            }
        }
    };

    return (
        <section className="movement-history">
            <h2>Movement History</h2>
            <p>Track the Pico's movement between zones.</p>

            {/*<p className="history-connection">
                {historyLoading
                    ? 'Loading movement history...'
                    : historyError
                        ? `Connection error: ${historyError}`
                        : `Database connected · ${recordedMovements.length} stored movements`
                }
            </p>*/}

            <div className="hour-carousel">
                <button
                    onClick={previousHour}
                    disabled={selectedHour === 0}
                    aria-label="Previous hour"
                >
                    ‹
                </button>

                <div className="hour-options">
                    {Array.from({ length: 5 }, (_, index) => {
                        const startIndex = Math.max(0, Math.min(19, selectedHour - 2));
                        const hourIndex = startIndex + index;

                        return (
                            <button
                                key={hourIndex}
                                className={hourIndex === selectedHour ? 'hour-active' : ''}
                                onClick={() => {
                                    setSelectedHour(hourIndex);
                                    setSelectedMovement(null);
                                }}
                            >
                                {hours[hourIndex].toLocaleTimeString('en-GB', {
                                    hour: '2-digit',
                                    minute: '2-digit'
                                })}
                            </button>
                        );
                    })}
                </div>

                <button
                    onClick={nextHour}
                    disabled={selectedHour === 23}
                    aria-label="Next hour"
                >
                    ›
                </button>
            </div>

            <p className="selected-hour-label">
                Viewing: {hours[selectedHour].toLocaleDateString('en-GB', {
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
            <div className="zone-timeline-card" ref={timelineRef}>
                <div className="timeline-heading">
                    <h3>Zone timeline</h3>
                    <span>60-minute overview</span>
                </div>

                <div className="zone-timeline">
                    {Array.from({ length: 60 }, (_, minute) => (
                        <div
                            key={minute}
                            className={selectedHourStart + minute * 60 * 1000 > now
                                ? 'minute-block minute-future'
                                : zoneAtMinute(minute) === null
                                    ? 'minute-block minute-future'
                                    : `minute-block zone-${zoneAtMinute(minute)}`
                            }
                            title={
                                zoneAtMinute(minute) === null
                                    ? `Minute ${minute}: No recorded location`
                                    : `Minute ${minute}: Zone ${zoneAtMinute(minute)}`
                            }
                        />
                    ))}
                </div>

                <div className="timeline-labels">
                    <span>00</span>
                    <span>15</span>
                    <span>30</span>
                    <span>45</span>
                    <span>60</span>
                </div>

                <input
                    className="minute-slider"
                    type="range"
                    min="0"
                    max="59"
                    value={selectedMinute}
                    onChange={(event) => {
                        setSelectedMinute(Number(event.target.value));
                        setSelectedMovement(null);
                    }}
                    aria-label="Select minute"
                />

                <p className="minute-result">
                    {selectedMovement
                        ? new Date(selectedMovement.timestamp).toLocaleTimeString('en-GB')
                        : `${String(hours[selectedHour].getHours()).padStart(2, '0')}:${String(selectedMinute).padStart(2, '0')}`}
                    {' · '}
                    {isFutureMinute
                        ? 'Not yet occurred'
                        : selectedZone === null
                            ? 'No recorded location'
                            : `Zone ${selectedZone}`}
                </p>

                <div className="zone-legend">
                    <span><i className="legend-dot zone-1" /> Zone 1</span>
                    <span><i className="legend-dot zone-2" /> Zone 2</span>
                    <span><i className="legend-dot zone-3" /> Zone 3</span>
                </div>
            </div>
            <div className="movement-events-card">
                <div className="timeline-heading">
                    <h3>Recorded movements</h3>
                    <span>{hourlyMovements.length} zone changes</span>
                </div>

                <div className="movement-events-list">
                    {hourlyMovements.length === 0 ? (
                        <p>No movements recorded during this hour.</p>
                    ) : (
                        hourlyMovements.map((movement) => (
                            <button
                                key={movement.id}
                                type="button"
                                className="movement-event"
                                onClick={() => {
                                    const minute = new Date(movement.timestamp).getMinutes();

                                    setSelectedMinute(minute);
                                    setSelectedMovement(movement);

                                    timelineRef.current?.scrollIntoView({
                                        behaviour:'smooth',
                                        block: 'center'
                                    });
                                }}
                            >
                                <span className={`event-zone-dot zone-${movement.zone}`} />

                                <span className="event-description">
                                    <strong>Entered Zone {movement.zone}</strong>

                                    <small>
                                        {new Date(movement.timestamp).toLocaleTimeString('en-GB', {
                                            hour: '2-digit',
                                            minute: '2-digit',
                                            second: '2-digit'
                                        })}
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