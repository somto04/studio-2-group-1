﻿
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

ChartJS.register(
  CategoryScale,
  LinearScale,
  PointElement,
  LineElement,
  Title,
  Tooltip,
  Legend
);
<<<<<<< HEAD
/*
=======

// Temporary sample data — we can connect your backend later
const readings1 = [
  { time: '2026-11-08T01:40:00Z', temperature: 23, noise: 52, light: 600 },
  { time: '2026-11-08T07:40:00Z', temperature: 24, noise: 41, light: 420 },
  { time: '2026-11-08T13:40:00Z', temperature: 22, noise: 30, light: 350 },
  { time: '2026-11-08T17:40:00Z', temperature: 22, noise: 60, light: 500 },
  { time: '2026-11-08T18:40:00Z', temperature: 23, noise: 48, light: 720 },
  { time: '2026-11-08T19:10:00Z', temperature: 24, noise: 62, light: 800 },
  { time: '2026-11-08T19:30:00Z', temperature: 23, noise: 56, light: 750 },
  { time: '2026-11-08T19:35:00Z', temperature: 22, noise: 47, light: 300 },
  { time: '2026-11-08T19:39:00Z', temperature: 21, noise: 36, light: 100 },
  { time: '2026-11-08T19:40:00Z', temperature: 21, noise: 38, light: 200 },
  { time: '2026-11-09T12:40:00Z', temperature: 21, noise: 38, light: 200 },
  { time: '2026-11-09T13:30:00Z', temperature: 21, noise: 38, light: 200 },
  { time: '2026-11-09T13:40:00Z', temperature: 21, noise: 38, light: 200 },
];

const readings2 = [
  { time: '2026-11-08T01:40:00Z', temperature: 23, noise: 52, light: 600 },
  { time: '2026-11-08T07:40:00Z', temperature: 24, noise: 41, light: 420 },
  { time: '2026-11-08T13:40:00Z', temperature: 22, noise: 30, light: 350 },
  { time: '2026-11-08T17:40:00Z', temperature: 22, noise: 60, light: 500 },
  { time: '2026-11-08T18:40:00Z', temperature: 23, noise: 48, light: 720 },
  { time: '2026-11-08T19:10:00Z', temperature: 24, noise: 62, light: 800 },
  { time: '2026-11-08T19:30:00Z', temperature: 23, noise: 56, light: 750 },
  { time: '2026-11-09T19:35:00Z', temperature: 22, noise: 47, light: 300 },
  { time: '2026-11-09T19:39:00Z', temperature: 21, noise: 36, light: 100 },
  { time: '2026-11-09T19:40:00Z', temperature: 21, noise: 38, light: 200 },
];

const readings3 = [
  { time: '2026-11-08T01:40:00Z', temperature: 23, noise: 52, light: 600 },
  { time: '2026-11-08T07:40:00Z', temperature: 24, noise: 41, light: 420 },
  { time: '2026-11-08T13:40:00Z', temperature: 22, noise: 30, light: 350 },
  { time: '2026-11-08T17:40:00Z', temperature: 22, noise: 60, light: 500 },
  { time: '2026-11-08T18:40:00Z', temperature: 23, noise: 48, light: 720 },
  { time: '2026-11-08T19:10:00Z', temperature: 24, noise: 62, light: 800 },
  { time: '2026-11-08T19:30:00Z', temperature: 23, noise: 56, light: 750 },
  { time: '2026-11-08T19:35:00Z', temperature: 22, noise: 47, light: 300 },
  { time: '2026-11-08T19:39:00Z', temperature: 21, noise: 36, light: 100 },
  { time: '2026-11-08T19:40:00Z', temperature: 21, noise: 38, light: 200 },
];

>>>>>>> 742e875 (made it so that graphs for zone 1 2 and 3 are on the same card and dont have to switch between them)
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

function createTimeLabel(t) {
  const hour = new Date(t).getHours();
  return `${String(hour).padStart(2, '0')}:00`;
}

function withinSelectedMinutes(t, selectedMinutes) {
  const minutesAgo = Math.floor((Date.now() - new Date(t).getTime()) / 60000);
  return minutesAgo <= selectedMinutes;
}

function Sensors() {
  const [readings, setReadings] = useState([]);
  const [liveReading, setLiveReading] = useState(null);
  const [historicalZone, setHistoricalZone] = useState(null);
  const [hourlyZone, setHourlyZone] = useState(null);
  const [liveZone, setLiveZone] = useState(null);
  const [selectedMinutes, setSelectedMinutes] = useState(
    timeRanges[timeRanges.length - 1].minutes
  );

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

    fetchReadings();
  }, []);

  const rangeIndex = timeRanges.findIndex(
    (range) => range.minutes === selectedMinutes
  );
<<<<<<< HEAD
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
    zoneReadings[zoneReadings.length - 1] || null);
=======
>>>>>>> 742e875 (made it so that graphs for zone 1 2 and 3 are on the same card and dont have to switch between them)

  const data = (zoneReadings) => {
    const filtered = zoneReadings.filter((reading) =>
      withinSelectedMinutes(reading.time, selectedMinutes)
    );

  return {
    labels: filtered.map((reading) => createTimeLabel(reading.time)),
    datasets: [
      {
        label: 'Temperature (°C)',
<<<<<<< HEAD
        data: filteredReadings.map((reading) => reading.temperature),
        borderColor: '#b91c1c',
        backgroundColor: '#b91c1c',
=======
        data: filtered.map((reading) => reading.temperature),
        borderColor: '#ef4444',
        backgroundColor: '#ef4444',
>>>>>>> 742e875 (made it so that graphs for zone 1 2 and 3 are on the same card and dont have to switch between them)
        yAxisID: 'temperature',
        tension: 0.3,
        borderDash: [8, 5],
        pointStyle: 'circle',
        borderDash: [8, 5],
        pointStyle: 'circle',
      },
      {
        label: 'Noise (dB)',
<<<<<<< HEAD
        data: filteredReadings.map((reading) => reading.noise),
        borderColor: '#1d4ed8',
        backgroundColor: '#1d4ed8',
=======
        data: filtered.map((reading) => reading.noise),
        borderColor: '#3b82f6',
        backgroundColor: '#3b82f6',
        data: readings.map((reading) => reading.noise), 
        borderColor: 'Orange',
        backgroundColor: 'Orange',
>>>>>>> 742e875 (made it so that graphs for zone 1 2 and 3 are on the same card and dont have to switch between them)
        yAxisID: 'noise',
        tension: 0.3,
        pointStyle: 'rect',
        pointStyle: 'rect',
      },
      {
        label: 'Light (lux)',
<<<<<<< HEAD
        data: filteredReadings.map((reading) => reading.light),
        borderColor: '#854d0e',
        backgroundColor: '#854d0e',
=======
        data: filtered.map((reading) => reading.light),
        borderColor: 'Violet',
        backgroundColor: 'Violet',
>>>>>>> 742e875 (made it so that graphs for zone 1 2 and 3 are on the same card and dont have to switch between them)
        yAxisID: 'light',
        tension: 0.3,
        borderDash: [2, 4],
        pointStyle: 'triangle',
        borderDash: [2, 4],
        pointStyle: 'triangle',
      },
    ],
  };
};

  const hourlyHistoryData = (hourlyReadings) => ({
  labels: hourlyReadings.map((reading) => createTimeLabel(reading.time)),
    datasets: [
      {
        label: 'Temperature (°C)',
        data: hourlyReadings.map((reading) => reading.temperature),
        borderColor: '#b91c1c',
        backgroundColor: '#b91c1c',
        borderColor: '#b91c1c',
        backgroundColor: '#b91c1c',
        yAxisID: 'temperature',
        tension: 0.3,
        borderDash: [8, 5],
        pointStyle: 'circle',
        borderDash: [8, 5],
        pointStyle: 'circle',
      },
      {
        label: 'Noise (dB)',
        data: hourlyReadings.map((reading) => reading.noise),
        borderColor: '#1d4ed8',
        backgroundColor: '#1d4ed8',
        borderColor: '#1d4ed8',
        backgroundColor: '#1d4ed8',
        yAxisID: 'noise',
        tension: 0.3,
        pointStyle: 'rect',
        pointStyle: 'rect',
      },
      {
        label: 'Light (lux)',
        data: hourlyReadings.map((reading) => reading.light),
        borderColor: '#854d0e',
        backgroundColor: '#854d0e',
        borderColor: '#854d0e',
        backgroundColor: '#854d0e',
        yAxisID: 'light',
        tension: 0.3,
        borderDash: [2, 4],
        pointStyle: 'triangle',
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
  });

 return (
    <main className="page">
      <h1>Sensor Dashboard</h1>
      <p>Historical temperature, noise and light readings.</p>

<<<<<<< HEAD
      <section id="hourly-history-readings" className="dashboard-card" aria-labelledby="hourly-history-title">
        <h2 id="hourly-history-title">Hourly history</h2>
        <div className="chart-container">
          <Line data={hourlyHistoryData} options={HourlyOptions} />
        </div>

        {[[1, hourlyHistoryReadings1], [2, hourlyHistoryReadings2], [3, hourlyHistoryReadings3]].map(([zone, values]) => <button key={zone} id={`zone-${zone}-hourly-values-button`} aria-pressed={hourlyZone === zone} onClick={() => { setHourlyReadings(values); setHourlyZone(zone); }}>Zone {zone}</button>)}
      </section>

      <section id="past-readings" className="dashboard-card" aria-labelledby="past-readings-title">
        <h2 id="past-readings-title">Recent readings</h2>
        <div className="chart-container">
          <Line data={data} options={options} role="img" aria-label="Line chart showing temperature, noise, and light readings over time. Exact filtered values are provided in the table below." />
        </div>

        <table className="readings-table">
          <caption>Recent sensor readings by time</caption>
          <thead><tr><th scope="col">Time</th><th scope="col">Temperature (°C)</th><th scope="col">Noise (dB)</th><th scope="col">Light (lux)</th></tr></thead>
          <tbody>{filteredReadings.map((reading, index) => <tr key={`${reading.time}-${index}`}><th scope="row">{createTimeLabel(reading.time)}</th><td>{reading.temperature}</td><td>{reading.noise}</td><td>{reading.light}</td></tr>)}</tbody>
        </table>

        {[[1, readings1], [2, readings2], [3, readings3]].map(([zone, values]) => <button key={zone} id={`zone-${zone}-historical-values-button`} aria-pressed={historicalZone === zone} onClick={() => { setReadings(values); setHistoricalZone(zone); }}>Zone {zone}</button>)}

        <Slider
        aria-label="Time ranges"
        getAriaValueText={(value) => timeRanges[value].label}
        min={0}
        max={timeRanges.length - 1}
        value={rangeIndex}
        defaultValue={0}
        step={null}
        valueLabelDisplay="auto"
        marks={marks}
        onChange={(_, value) => setSelectedMinutes(timeRanges[value].minutes)}
        sx={{color: '#1d5843'}}
      />
      </section>

      <section id="live-readings" className="dashboard-card" aria-labelledby="live-readings-title">
        <h2 id="live-readings-title">Live readings</h2>
        <div className="card-container">
=======
      <div className = "dashboard-card">
        <h3>Hourly Readings</h3>
        <section id = "hourly-history-readings-container" className="card-container">
          <div className="chart-container" id = "zone1-hourly-history">
            <Line data={hourlyHistoryData(hourlyHistoryReadings1)} options={HourlyOptions(1)} />
          </div>

          <div className="chart-container" id = "zone2-hourly-history">
            <Line data={hourlyHistoryData(hourlyHistoryReadings2)} options={HourlyOptions(2)} />
          </div>

          <div className="chart-container" id = "zone3-hourly-history">
            <Line data={hourlyHistoryData(hourlyHistoryReadings3)} options={HourlyOptions(3)} />
          </div>
        </section>
      </div>

      <div className = "dashboard-card">
        <h3>Past Readings</h3>
        <section id = "past-readings-container" className="card-container">
          <div className="chart-container" id = "zone1-past-readings">
            <Line data={data(readings1)} options={options(1)} />
          </div>

          <div className="chart-container" id = "zone2-past-readings">
            <Line data={data(readings2)} options={options(2)} id="historical-chart" alt="Historical sensor readings"  />
          </div>

          <div className="chart-container" id = "zone3-past-readings">
            <Line data={data(readings3)} options={options(3)} />
          </div>

          <Slider
          aria-label="Time ranges"
          min={0}
          max={timeRanges.length - 1}
          value={rangeIndex}
          defaultValue={0}
          step={null}
          valueLabelDisplay="auto"
          marks={marks}
          onChange={(_, value) => setSelectedMinutes(timeRanges[value].minutes)}
          sx={{color: '#1d5843'}}
        />
        </section>
      </div>

      <section id = "live-readings" className="dashboard-card">
        <h3>Live Readings</h3>
        <div className = "card-container">
          
>>>>>>> 742e875 (made it so that graphs for zone 1 2 and 3 are on the same card and dont have to switch between them)
          <div id = "temperature" className = "reading-card" >Temp: {liveReading?.temperature ?? '--'} &deg;C</div>
          <div id = "noise" className = "reading-card" >Noise: {liveReading?.noise ?? '--'} db </div>
          <div id = "light" className = "reading-card" >Light: {liveReading?.light ?? '--'} lux </div>
        </div>
        <p className="visually-hidden" aria-live="polite" aria-atomic="true">
          {liveReading && `Zone ${liveZone} live readings: temperature ${liveReading.temperature} degrees Celsius, noise ${liveReading.noise} decibels, light ${liveReading.light} lux.`}
        </p>
        {[[1, liveReading1], [2, liveReading2], [3, liveReading3]].map(([zone, value]) => <button key={zone} id={`zone-${zone}-live-values-button`} aria-pressed={liveZone === zone} onClick={() => { setLiveReading(value); setLiveZone(zone); }}>Zone {zone}</button>)}
        </section>
    </main>
  );
}

export default Sensors;