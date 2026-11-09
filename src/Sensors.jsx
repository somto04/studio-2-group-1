
import { useState } from 'react';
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
import { callback } from 'chart.js/helpers';

ChartJS.register(
  CategoryScale,
  LinearScale,
  PointElement,
  LineElement,
  Title,
  Tooltip,
  Legend
);

// Temporary sample data — we can connect your backend later
const readings1 = [
  { time: '2026-11-03T01:40:00Z', temperature: 23, noise: 52, light: 600 },
  { time: '2026-11-03T07:40:00Z', temperature: 24, noise: 41, light: 420 },
  { time: '2026-11-03T13:40:00Z', temperature: 22, noise: 30, light: 350 },
  { time: '2026-11-03T17:40:00Z', temperature: 22, noise: 60, light: 500 },
  { time: '2026-11-03T18:40:00Z', temperature: 23, noise: 48, light: 720 },
  { time: '2026-11-03T19:10:00Z', temperature: 24, noise: 62, light: 800 },
  { time: '2026-11-03T19:30:00Z', temperature: 23, noise: 56, light: 750 },
  { time: '2026-11-03T19:35:00Z', temperature: 22, noise: 47, light: 300 },
  { time: '2026-11-03T19:39:00Z', temperature: 21, noise: 36, light: 100 },
  { time: '2026-11-03T19:40:00Z', temperature: 21, noise: 38, light: 200 },
  { time: '2026-11-04T12:40:00Z', temperature: 21, noise: 38, light: 200 },
  { time: '2026-11-04T13:30:00Z', temperature: 21, noise: 38, light: 200 },
  { time: '2026-11-04T13:40:00Z', temperature: 21, noise: 38, light: 200 },
];

const readings2 = [
  { time: '2026-11-02T01:40:00Z', temperature: 23, noise: 52, light: 600 },
  { time: '2026-11-02T07:40:00Z', temperature: 24, noise: 41, light: 420 },
  { time: '2026-11-02T13:40:00Z', temperature: 22, noise: 30, light: 350 },
  { time: '2026-11-02T17:40:00Z', temperature: 22, noise: 60, light: 500 },
  { time: '2026-11-02T18:40:00Z', temperature: 23, noise: 48, light: 720 },
  { time: '2026-11-02T19:10:00Z', temperature: 24, noise: 62, light: 800 },
  { time: '2026-11-02T19:30:00Z', temperature: 23, noise: 56, light: 750 },
  { time: '2026-11-02T19:35:00Z', temperature: 22, noise: 47, light: 300 },
  { time: '2026-11-02T19:39:00Z', temperature: 21, noise: 36, light: 100 },
  { time: '2026-11-02T19:40:00Z', temperature: 21, noise: 38, light: 200 },
];

const readings3 = [
  { time: '2026-11-02T01:40:00Z', temperature: 23, noise: 52, light: 600 },
  { time: '2026-11-02T07:40:00Z', temperature: 24, noise: 41, light: 420 },
  { time: '2026-11-02T13:40:00Z', temperature: 22, noise: 30, light: 350 },
  { time: '2026-11-02T17:40:00Z', temperature: 22, noise: 60, light: 500 },
  { time: '2026-11-02T18:40:00Z', temperature: 23, noise: 48, light: 720 },
  { time: '2026-11-02T19:10:00Z', temperature: 24, noise: 62, light: 800 },
  { time: '2026-11-02T19:30:00Z', temperature: 23, noise: 56, light: 750 },
  { time: '2026-11-02T19:35:00Z', temperature: 22, noise: 47, light: 300 },
  { time: '2026-11-02T19:39:00Z', temperature: 21, noise: 36, light: 100 },
  { time: '2026-11-02T19:40:00Z', temperature: 21, noise: 38, light: 200 },
];

const hourlyHistoryReadings1 = [
  { time: '09:00', temperature: 25, noise: 38, light: 250 },
  { time: '10:00', temperature: 27, noise: 42, light: 400 },
  { time: '11:00', temperature: 28, noise: 55, light: 650 },
  { time: '12:00', temperature: 25, noise: 61, light: 800 },
  { time: '13:00', temperature: 29, noise: 48, light: 720 },
  { time: '14:00', temperature: 27, noise: 45, light: 500 },
  { time: '15:00', temperature: 22, noise: 39, light: 350 },
];

const hourlyHistoryReadings2 = [
  { time: '09:00', temperature: 25, noise: 38, light: 250 },
  { time: '10:00', temperature: 27, noise: 42, light: 400 },
  { time: '11:00', temperature: 28, noise: 55, light: 650 },
  { time: '12:00', temperature: 25, noise: 61, light: 800 },
  { time: '13:00', temperature: 29, noise: 48, light: 720 },
  { time: '14:00', temperature: 27, noise: 45, light: 500 },
  { time: '15:00', temperature: 22, noise: 39, light: 350 },
];

const hourlyHistoryReadings3 = [
  { time: '09:00', temperature: 24, noise: 40, light: 250 },
  { time: '10:00', temperature: 29, noise: 32, light: 400 },
  { time: '11:00', temperature: 24, noise: 45, light: 650 },
  { time: '12:00', temperature: 27, noise: 11, light: 800 },
  { time: '13:00', temperature: 22, noise: 58, light: 720 },
  { time: '14:00', temperature: 28, noise: 85, light: 500 },
  { time: '15:00', temperature: 27, noise: 99, light: 350 },
];

// change to update from the db the most recent time
const liveReading1 = {temperature: 24, noise: 40, light: 250 };
const liveReading2 = {temperature: 22, noise: 39, light: 350};
const liveReading3 = {temperature: 27, noise: 99, light: 350};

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
  const [hourlyReadings, setHourlyReadings] = useState([]);
  const [liveReading, setLiveReading] = useState(null);
  const [selectedMinutes, setSelectedMinutes] = useState(
    timeRanges[timeRanges.length - 1].minutes
  );
  const rangeIndex = timeRanges.findIndex(
    (range) => range.minutes === selectedMinutes
  );
  
  const filteredReadings = readings.filter((reading) => 
    withinSelectedMinutes(reading.time, selectedMinutes));
  
  const data = {
    labels: filteredReadings.map((reading) => createTimeLabel(reading.time)),
    datasets: [
      {
        label: 'Temperature (°C)',
        data: filteredReadings.map((reading) => reading.temperature),
        borderColor: '#ef4444',
        backgroundColor: '#ef4444',
        yAxisID: 'temperature',
        tension: 0.3,
        borderDash: [8, 8], // Dashed line for temperature
      },
      {
        label: 'Noise (dB)',
        data: filteredReadings.map((reading) => reading.noise),
        borderColor: '#3b82f6',
        backgroundColor: '#3b82f6',
        data: readings.map((reading) => reading.noise), 
        borderColor: 'Orange',
        backgroundColor: 'Orange',
        yAxisID: 'noise',
        tension: 0.3,
      },
      {
        label: 'Light (lux)',
        data: filteredReadings.map((reading) => reading.light),
        borderColor: 'Violet',
        backgroundColor: 'Violet',
        yAxisID: 'light',
        tension: 0.3,
        borderDash: [4,4], // Dotted line for light
      },
    ],
  };

  const hourlyHistoryData = {
    labels: hourlyReadings.map((reading) => createTimeLabel(reading.time)),
    datasets: [
      {
        label: 'Temperature (°C)',
        data: hourlyReadings.map((reading) => reading.temperature),
        borderColor: '#ef4444',
        backgroundColor: '#ef4444',
        yAxisID: 'temperature',
        tension: 0.3,
      },
      {
        label: 'Noise (dB)',
        data: hourlyReadings.map((reading) => reading.noise),
        borderColor: '#3b82f6',
        backgroundColor: '#3b82f6',
        yAxisID: 'noise',
        tension: 0.3,
      },
      {
        label: 'Light (lux)',
        data: hourlyReadings.map((reading) => reading.light),
        borderColor: '#eab308',
        backgroundColor: '#eab308',
        yAxisID: 'light',
        tension: 0.3,
      },
    ],
  };

const options = {
    responsive: true,
    maintainAspectRatio: false,
    interaction: {
      mode: 'index',
      intersect: false,
    },
    plugins: {
      title: {
        display: true,
        text: 'Environmental History',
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
        type: 'linear',
        position: 'left',
        title: {
          display: true,
          text: 'Temperature (°C)',
        },
      },
      noise: {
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
  }

  const HourlyOptions = {
    responsive: true,
    maintainAspectRatio: false,
    interaction: {
      mode: 'index',
      intersect: false,
    },
    plugins: {
      title: {
        display: true,
        text: 'Hourly History',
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
        type: 'linear',
        position: 'left',
        title: {
          display: true,
          text: 'Temperature (°C)',
        },
      },
      noise: {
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
  };

  return (
    <main className="page">
      <h1>Sensor Dashboard</h1>
      <p>Historical temperature, noise and light readings.</p>

      <section id = "hourly-history-readings" className="dashboard-card">
        <div className="chart-container">
          <Line data={hourlyHistoryData} options={HourlyOptions} />
        </div>

        <button onClick={() => setHourlyReadings(hourlyHistoryReadings1)}>Zone 1</button>
        <button onClick={() => setHourlyReadings(hourlyHistoryReadings2)}>Zone 2</button>
        <button onClick={() => setHourlyReadings(hourlyHistoryReadings3)}>Zone 3</button>
      </section>

      <section id = "past-readings" className="dashboard-card">
        <div className="chart-container">
          <Line data={data} options={options} id="historical-chart" alt="Historical sensor readings"  />
        </div>

        <button id = "zone-1-historical-values-button" aria-label = "Show historical data for Zone 1" onClick={() => setReadings(readings1)}>Zone 1</button>
        <button id = "zone-2-historical-values-button" aria-label = "Show historical data for Zone 2" onClick={() => setReadings(readings2)}>Zone 2</button>
        <button id = "zone-3-historical-values-button" aria-label = "Show historical data for Zone 3" onClick={() => setReadings(readings3)}>Zone 3</button>
      </section>
      
      
      {/* Part above for historical readings, part below for live readings  */}
      
      <section id = "live-readings" className="dashboard-card">
        <div className = "card-container">
          <div id = "temperature" className = "reading-card" >Temp: {liveReading?.temperature ?? '--'} &deg;C</div>
          <div id = "noise" className = "reading-card" >Noise: {liveReading?.noise ?? '--'} db </div>
          <div id = "light" className = "reading-card" >Light: {liveReading?.light ?? '--'} lux </div>
        </div>
        <button id = "zone-1-live-values-button" aria-label = "Show live data for Zone 1" onClick={() => setLiveReading(liveReading1)}>Zone 1</button>
        <button id = "zone-2-live-values-button" aria-label = "Show live data for Zone 2" onClick={() => setLiveReading(liveReading2)}>Zone 2</button>
        <button id = "zone-3-live-values-button" aria-label = "Show live data for Zone 3" onClick={() => setLiveReading(liveReading3)}>Zone 3</button>
        </section>
    </main>
  );
}

export default Sensors;
