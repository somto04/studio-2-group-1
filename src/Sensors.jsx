import { useEffect, useState } from 'react';
import {
  Chart as ChartJS,
  CategoryScale,
  LinearScale,
  PointElement,
  LineElement,
  Title,
  Tooltip,
  Legend,
} from 'chart.js';

import { Line } from 'react-chartjs-2';
import Slider from '@mui/material/Slider';
import { supabase } from './supabaseClient.js';
import './Sensors.css';

ChartJS.register(
  CategoryScale,
  LinearScale,
  PointElement,
  LineElement,
  Title,
  Tooltip,
  Legend
);
/*
const hourlyHistoryReadings1 = [
  { time: '2026-11-09T09:00:00Z', temperature: 25, noise: 38, light: 250 },
  { time: '2026-11-09T10:00:00Z', temperature: 27, noise: 42, light: 400 },
  { time: '2026-11-09T11:00:00Z', temperature: 28, noise: 55, light: 650 },
  { time: '2026-11-09T12:00:00Z', temperature: 25, noise: 61, light: 800 },
  { time: '2026-11-09T13:00:00Z', temperature: 29, noise: 48, light: 720 },
  { time: '2026-11-09T14:00:00Z', temperature: 27, noise: 45, light: 500 },
  { time: '2026-11-09T15:00:00Z', temperature: 22, noise: 39, light: 350 },
];

const hourlyHistoryReadings2 = [
  { time: '2026-11-09T09:00:00Z', temperature: 26, noise: 22, light: 320 },
  { time: '2026-11-09T10:00:00Z', temperature: 27, noise: 67, light: 540 },
  { time: '2026-11-09T11:00:00Z', temperature: 23, noise: 192, light: 750 },
  { time: '2026-11-09T12:00:00Z', temperature: 28, noise: 89, light: 550 },
  { time: '2026-11-09T13:00:00Z', temperature: 22, noise: 48, light: 990 },
  { time: '2026-11-09T14:00:00Z', temperature: 20, noise: 45, light: 500 },
  { time: '2026-11-09T15:00:00Z', temperature: 21, noise: 39, light: 350 },
];

const hourlyHistoryReadings3 = [
  { time: '2026-11-09T09:00:00Z', temperature: 24, noise: 40, light: 250 },
  { time: '2026-11-09T10:00:00Z', temperature: 29, noise: 32, light: 400 },
  { time: '2026-11-09T11:00:00Z', temperature: 24, noise: 45, light: 650 },
  { time: '2026-11-09T12:00:00Z', temperature: 27, noise: 11, light: 800 },
  { time: '2026-11-09T13:00:00Z', temperature: 22, noise: 58, light: 720 },
  { time: '2026-11-09T14:00:00Z', temperature: 28, noise: 85, light: 500 },
  { time: '2026-11-09T15:00:00Z', temperature: 27, noise: 99, light: 350 },
];

// change to update from the db the most recent time
//const liveReading1 = {temperature: 24, noise: 40, light: 250 };
//const liveReading2 = {temperature: 22, noise: 39, light: 350};
//const liveReading3 = {temperature: 27, noise: 99, light: 350};
]]
*/

// Config for environmental measurements
const measurements = {
    temperature: {
        label: 'Temperature',
        unit: '°C',
        color: '#147D60'
    },
    light: {
        label: 'Light',
        unit: 'lux',
        color: '#147D60'
    },
    noise: {
        label: 'Sound',
        unit: 'dB',
        color: '#147D60'
    }
};

const timeRanges = [
  { minutes: 1, label: '1 min' },
  { minutes: 5, label: '5 mins' },
  { minutes: 10, label: '10 mins' },
  { minutes: 30, label: '30 mins' },
  { minutes: 60, label: '1 hr' },
  { minutes: 120, label: '2 hrs' },
  { minutes: 360, label: '6 hrs' },
  { minutes: 720, label: '12 hrs' },
  { minutes: 1080, label: '18 hrs' },
  { minutes: 1440, label: '24 hrs' },
];

const marks = timeRanges.map((range, value) => ({
  value,
  label: range.label,
}));

const MAX_CHART_POINTS = 20;

function createTimeLabel(t) {
  const hour = new Date(t).getHours();
  return `${String(hour).padStart(2, '0')}:00`;
}

function withinSelectedMinutes(t, selectedMinutes) {
  const minutesAgo = Math.floor((Date.now() - new Date(t).getTime()) / 60000);
  return minutesAgo <= selectedMinutes;
}

function limitChartPoints(readings) {
  if (readings.length <= MAX_CHART_POINTS) return readings;

  const bucketSize = readings.length / MAX_CHART_POINTS;
  return Array.from({ length: MAX_CHART_POINTS }, (_, index) => {
    const start = Math.floor(index * bucketSize);
    const end = Math.floor((index + 1) * bucketSize);
    const bucket = readings.slice(start, end);
    const averages = ['temperature', 'noise', 'light'].reduce((result, key) => {
      const values = bucket
        .map((reading) => Number(reading[key]))
        .filter(Number.isFinite);
      result[key] = values.length
        ? values.reduce((sum, value) => sum + value, 0) / values.length
        : null;
      return result;
    }, {});

    return {
      ...averages,
      time: new Date(
        bucket.reduce((sum, reading) => sum + new Date(reading.time).getTime(), 0) /
          bucket.length
      ).toISOString(),
    };
  });
}

function Sensors() {
  const [readings, setReadings] = useState([]);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState('');
  const [selectedMinutes, setSelectedMinutes] = useState(
    timeRanges[timeRanges.length - 1].minutes
  );
  const [selectedMeasurement, setSelectedMeasurement] =
    useState('temperature');

useEffect(() => {
  async function fetchReadings() {
    const { data, error: queryError } = await supabase
      .from('ClimateData')
      .select(`
        temperatureC,
        soundLevel,
        lightR,
        lightG,
        lightB,
        lightC,
        objectAccessed,
        ids (
          timestamp,
          sensorZone
        )
      `)
      .order('timestamp', {
        referencedTable: 'ids',
        ascending: true,
      });

    if (queryError) {
      setError(queryError.message);
    } else {
      setReadings(data ?? []);
    }

    setLoading(false);
  }

  // Fetch immediately when the page loads
  fetchReadings();

  // Refresh both sets of data every 5 seconds
  const refreshInterval = setInterval(() => {
    fetchReadings();
  }, 5000);

  // Stop refreshing when the component is removed
  return () => clearInterval(refreshInterval);
}, []);

  const rangeIndex = timeRanges.findIndex(
    (range) => range.minutes === selectedMinutes
  );
  const readingsByZone = [1, 2, 3].map((zone) =>
    readings
      .filter((reading) => {
        const sensorZone = String(reading.ids?.sensorZone ?? '').replace(
          /^Zone\s*/i,
          ''
        );
        return sensorZone === String(zone);
      })
      .map((reading) => ({
        time: reading.ids?.timestamp,
        temperature: reading.temperatureC,
        noise: reading.soundLevel,
        light: reading.lightC,
      }))
      .filter((reading) => reading.time)
      .sort((a, b) => new Date(a.time) - new Date(b.time))
  );

  const hourlyReadingsByZone = readingsByZone.map((zoneReadings) => {
    const buckets = new Map();

    zoneReadings.forEach((reading) => {
      const hour = new Date(reading.time);
      hour.setMinutes(0, 0, 0);
      const key = hour.toISOString();

      if (!buckets.has(key)) {
        buckets.set(key, {
          time: key,
          temperature: 0,
          noise: 0,
          light: 0,
          count: 0,
        });
      }

      const bucket = buckets.get(key);
      bucket.temperature += Number(reading.temperature) || 0;
      bucket.noise += Number(reading.noise) || 0;
      bucket.light += Number(reading.light) || 0
      bucket.count += 1;
    });

    return Array.from(buckets.values()).map((bucket) => ({
      time: bucket.time,
      temperature: bucket.temperature / bucket.count,
      noise: bucket.noise / bucket.count,
      light: bucket.light / bucket.count,


    }));
  });

  const latestReadingsByZone = readingsByZone.map((zoneReadings) =>
      zoneReadings[zoneReadings.length - 1] || null
    );

    const activeMeasurement = measurements[selectedMeasurement];

    // Preserve the existing historical time-range filtering
    const historicalReadingsByZone = readingsByZone.map((zoneReadings) =>
        zoneReadings.filter((reading) =>
            withinSelectedMinutes(reading.time, selectedMinutes)
        )
    );

    // Validate measurement values without converting missing data to zero
    function getMeasurementValue(reading) {
        const value = reading[selectedMeasurement];

        if (
            value === null ||
            value === undefined ||
            value === '' ||
            !Number.isFinite(Number(value))
        ) {
            return null;
        }

        return Number(value);
    }

    // Reusable chart data configuration
    function createChartData(zoneReadings) {
        return {
            labels: zoneReadings.map((reading) =>
                createTimeLabel(reading.time)
            ),
            datasets: [
                {
                    label: `${activeMeasurement.label} (${activeMeasurement.unit})`,
                    data: zoneReadings.map(getMeasurementValue),
                    borderColor: activeMeasurement.color,
                    backgroundColor: activeMeasurement.color,
                    borderWidth: 2,
                    tension: 0,
                    pointRadius: zoneReadings.length > 30 ? 0 : 3,
                    pointHoverRadius: 5,
                    pointHitRadius: 10,
                    spanGaps: false
                }
            ]
        };
    }

    // Calculate a shared Y-axis range for all three zones
    function getSharedScale(zoneGroups) {
        const values = zoneGroups
            .flat()
            .map(getMeasurementValue)
            .filter((value) => value !== null);

        if (values.length === 0) {
            return {};
        }

        const minimum = Math.min(...values);
        const maximum = Math.max(...values);

        const padding = Math.max(
            (maximum - minimum) * 0.1,
            1
        );

        return {
            min: Math.floor(minimum - padding),
            max: Math.ceil(maximum + padding)
        };
    }

    const hourlyScale = getSharedScale(hourlyReadingsByZone);
    const historicalScale = getSharedScale(historicalReadingsByZone);

    // Reusable chart appearance and behaviour
    function createChartOptions(zone, sharedScale) {
        return {
            responsive: true,
            maintainAspectRatio: false,
            interaction: {
                mode: 'index',
                intersect: false
            },
            plugins: {
                title: {
                    display: true,
                    text: `Zone ${zone}`,
                    color: '#25332E',
                    font: {
                        family: 'Space Grotesk',
                        size: 16,
                        weight: '600'
                    },
                    padding: {
                        bottom: 20
                    }
                },
                legend: {
                    display: false
                }
            },
            scales: {
                x: {
                    title: {
                        display: true,
                        text: 'Time'
                    },
                    ticks: {
                        color: '#52655B',
                        maxTicksLimit: 5,
                        maxRotation: 0
                    },
                    grid: {
                        display: false
                    }
                },
                y: {
                    ...sharedScale,
                    title: {
                        display: true,
                        text: activeMeasurement.unit
                    },
                    ticks: {
                        color: '#52655B',
                        maxTicksLimit: 6
                    },
                    grid: {
                        color: '#D8DED5'
                    }
                }
            }
        };
    }

    /* const data = (zoneReadings) => {
      const filtered = zoneReadings.filter((reading) =>
        withinSelectedMinutes(reading.time, selectedMinutes)
      );

    return {
      labels: filtered.map((reading) => createTimeLabel(reading.time)),
      datasets: [
        {
          label: 'Temperature (°C)',
          data: filtered.map((reading) => reading.temperature),
          borderColor: '#b91c1c',
          backgroundColor: '#b91c1c',
          yAxisID: 'temperature',
          tension: 0.3,
          borderDash: [8, 5],
          pointStyle: 'circle',
        },
        {
          label: 'Noise (dB)',
          data: filtered.map((reading) => reading.noise),
          borderColor: '#1d4ed8',
          backgroundColor: '#1d4ed8',
          yAxisID: 'noise',
          tension: 0.3,
          pointStyle: 'rect',
        },
        {
          label: 'Light (lux)',
          data: filtered.map((reading) => reading.light),
          borderColor: '#854d0e',
          backgroundColor: '#854d0e',
          yAxisID: 'light',
          tension: 0.3,
          borderDash: [2, 4],
          pointStyle: 'triangle',
        },
      ],
    };
  };

  const activeMeasurement = measurements[selectedMeasurement];

  const hourlyHistoryData = (hourlyReadings) => ({
  labels: hourlyReadings.map((reading) => createTimeLabel(reading.time)),
    datasets: [
      {
        label: 'Temperature (°C)',
        data: hourlyReadings.map((reading) => reading.temperature),
        borderColor: '#b91c1c',
        backgroundColor: '#b91c1c',
        yAxisID: 'temperature',
        tension: 0.3,
        borderDash: [8, 5],
        pointStyle: 'circle',
      },
      {
        label: 'Noise (dB)',
        data: hourlyReadings.map((reading) => reading.noise),
        borderColor: '#1d4ed8',
        backgroundColor: '#1d4ed8',
        yAxisID: 'noise',
        tension: 0.3,
        pointStyle: 'rect',
      },
      {
        label: 'Light (lux)',
        data: hourlyReadings.map((reading) => reading.light),
        borderColor: '#854d0e',
        backgroundColor: '#854d0e',
        yAxisID: 'light',
        tension: 0.3,
        borderDash: [2, 4],
        pointStyle: 'triangle',
      },
    ],
  });

const options = (zone) => ({
    responsive: true,
    maintainAspectRatio: false,
    interaction: {
      mode: 'index',
      intersect: false,
    },
    plugins: {
      title: {
        display: true,
        text: `Zone ${zone} - Environmental History`,
      },
      legend: {
        position: 'bottom',   
        
      },
    },
    scales: {
      x: {
        title: {
          display: true,
          text: 'Time',
        },
        // ticks: {
        //   callback(value) {
        //     const index = Number(value);
        //     const label = data.labels[index];
        //     const previousLabel = data.labels[index - 1];
        //     return label === previousLabel ? '' : label;
        //   }
        // }
      },
      temperature: {
        display: 'auto',
        type: 'linear',
        position: 'left',
        title: {
          display: true,
          text: 'Temperature (°C)',
        },
      },
      noise: {
        display: 'auto',
        type: 'linear',
        position: 'right',
        title: {
          display: true,
          text: 'Noise (dB)',
        },
        grid: {
          drawOnChartArea: false,
        },
      },
      light: {
        display: 'auto',
        type: 'linear',
        position: 'right',
        offset: true,
        title: {
          display: true,
          text: 'Light (lux)',
        },
        grid: {
          drawOnChartArea: false,
        },
      },
    },
  })

  const HourlyOptions = (zone) => ({
    responsive: true,
    maintainAspectRatio: false,
    interaction: {
      mode: 'index',
      intersect: false,
    },
    plugins: {
      title: {
        display: true,
        text: `Zone ${zone} - Hourly History`,
      },
      legend: {
        position: 'bottom',
      },
    },
    scales: {
      x: {
        title: {
          display: true,
          text: 'Time',
        }
      },
      temperature: {
        display: 'auto',
        type: 'linear',
        position: 'left',
        title: {
          display: true,
          text: 'Temperature (°C)',
        },
      },
      noise: {
        display: 'auto',
        type: 'linear',
        position: 'right',
        title: {
          display: true,
          text: 'Noise (dB)',
        },
        grid: {
          drawOnChartArea: false,
        },
      },
      light: {
        display: 'auto',
        type: 'linear',
        position: 'right',
        offset: true,
        title: {
          display: true,
          text: 'Light (lux)',
        },
        legend: {
          
        },
        grid: {
          drawOnChartArea: false,
        },
      },
    },
  }); */

 return (
      <main className="sensors-page">

          <header className="sensors-header">
              <p className="sensors-eyebrow">
                  01 / ENVIRONMENT
              </p>

              <h1>Environmental monitoring</h1>

              <p className="sensors-description">
                  Monitor temperature, light and sound across
                  all three laboratory zones.
              </p>
          </header>

          {/* Shared environmental measurement selector */}
          <div
              className="measurement-selector"
              role="group"
              aria-label="Environmental measurement"
          >
              {Object.entries(measurements).map(([key, measurement]) => (
                  <button
                      key={key}
                      type="button"
                      className={`measurement-button ${
                          selectedMeasurement === key ? 'is-active' : ''
                      }`}
                      aria-pressed={selectedMeasurement === key}
                      onClick={() => setSelectedMeasurement(key)}
                  >
                      {measurement.label}
                  </button>
              ))}
          </div>

          {/* Latest readings across all zones */}
          <section
              className="sensor-section"
              aria-labelledby="latest-readings-heading"
          >
              <div className="sensor-section-heading">
                  <h2 id="latest-readings-heading">
                      Latest readings
                  </h2>

                  <p>
                      {activeMeasurement.label} across all three zones.
                  </p>
              </div>

              <div className="latest-readings-grid">
                  {latestReadingsByZone.map((reading, index) => {
                      const rawValue = reading?.[selectedMeasurement];

                      const hasValue =
                          rawValue !== null &&
                          rawValue !== undefined &&
                          rawValue !== '' &&
                          Number.isFinite(Number(rawValue));

                      return (
                          <article
                              className="latest-reading-card"
                              key={index + 1}
                          >
                              <div className="latest-reading-header">
                                  <h3>Zone {index + 1}</h3>

                                  <span className={`reading-status ${
                                      hasValue ? '' : 'is-unavailable'
                                  }`}>
                                      {hasValue ? 'Recorded' : 'Unavailable'}
                                  </span>
                              </div>

                              <p className="latest-reading-value">
                                  {hasValue ? (
                                      <>
                                          {Number(rawValue).toFixed(1)}
                                          <span className="reading-unit">
                                              {activeMeasurement.unit}
                                          </span>
                                      </>
                                  ) : '—'}
                              </p>

                              <p className="latest-reading-label">
                                  {activeMeasurement.label}
                              </p>

                              <div className="latest-reading-footer">
                                  {hasValue && reading?.time
                                      ? `Recorded: ${new Date(
                                          reading.time
                                      ).toLocaleString('en-GB')}`
                                      : 'No reading available'}
                              </div>
                          </article>
                      );
                  })}
              </div>
          </section>
      {loading && <p>Loading readingsâ€¦</p>}
      {error && <p role="alert">Could not load readings: {error}</p>}

      <section
          className="sensor-section"
          aria-labelledby="hourly-readings-heading"
      >
          <div className="sensor-section-heading">
              <h2 id="hourly-readings-heading">Hourly readings</h2>
              <p>
                  Average hourly {activeMeasurement.label.toLowerCase()}
                  {' '}readings across all three zones.
              </p>
          </div>

          <div
              id="hourly-history-readings-container"
              className="sensor-charts-grid"
          >
              {hourlyReadingsByZone.map((zoneReadings, index) => (
                  <article
                      className="sensor-chart-card"
                      id={`zone${index + 1}-hourly-history`}
                      key={index + 1}
                  >
                      {zoneReadings.some(
                          (reading) => getMeasurementValue(reading) !== null
                      ) ? (
                          <div className="sensor-chart">
                              <Line
                                  data={createChartData(zoneReadings)}
                                  options={createChartOptions(
                                      index + 1,
                                      hourlyScale
                                  )}
                                  role="img"
                                  aria-label={`Zone ${index + 1} hourly ${activeMeasurement.label.toLowerCase()} readings`}
                              />
                          </div>
                      ) : (
                          <div className="sensor-chart-empty">
                              <h3>Zone {index + 1}</h3>
                              <div className="chart-empty-message">
                                  <p>No data available</p>
                                  <span>No hourly readings recorded.</span>
                              </div>
                          </div>
                      )}
                  </article>
              ))}
          </div>
      </section>

      <section
          className="sensor-section"
          aria-labelledby="historical-readings-heading"
      >
          <div className="sensor-section-heading">
              <h2 id="historical-readings-heading">
                  Historical readings
              </h2>
              <p>
                  Explore recorded {activeMeasurement.label.toLowerCase()}
                  {' '}readings over your selected time range.
              </p>
          </div>

          <div
              id="past-readings-container"
              className="sensor-charts-grid"
          >
              {historicalReadingsByZone.map((zoneReadings, index) => (
                  <article
                      className="sensor-chart-card"
                      id={`zone${index + 1}-past-readings`}
                      key={index + 1}
                  >
                      {zoneReadings.some(
                          (reading) => getMeasurementValue(reading) !== null
                      ) ? (
                          <div className="sensor-chart">
                              <Line
                                  data={createChartData(zoneReadings)}
                                  options={createChartOptions(
                                      index + 1,
                                      historicalScale
                                  )}
                                  id={index === 1
                                      ? 'historical-chart'
                                      : undefined}
                                  role="img"
                                  aria-label={`Zone ${index + 1} historical ${activeMeasurement.label.toLowerCase()} readings`}
                              />
                          </div>
                      ) : (
                          <div className="sensor-chart-empty">
                              <h3>Zone {index + 1}</h3>

                              <div className="chart-empty-message">
                                  <p>No data available</p>
                                  <span>
                                      No readings in the selected time range.
                                  </span>
                              </div>
                          </div>
                      )}
                  </article>
              ))}
          </div>

          {/* Historical time-range control */}
          <div className="historical-range-card">
              <div className="historical-range-header">
                  <h3>Time range</h3>

                  <span className="selected-range">
                      Last {timeRanges[rangeIndex].label}
                  </span>
              </div>

              <div className="historical-slider">
                  <Slider
                      aria-label="Historical time range"
                      min={0}
                      max={timeRanges.length - 1}
                      value={rangeIndex}
                      step={null}
                      valueLabelDisplay="auto"
                      valueLabelFormat={(value) =>
                          timeRanges[value].label
                      }
                      getAriaValueText={(value) =>
                          timeRanges[value].label
                      }
                      marks={marks}
                      onChange={(_, value) =>
                          setSelectedMinutes(timeRanges[value].minutes)
                      }
                      sx={{ color: '#147D60' }}
                  />
              </div>
          </div>
      </section>
    </main>
  );
}

export default Sensors;
