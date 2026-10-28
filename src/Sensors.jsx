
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
const readings = [
  { time: '09:00', temperature: 21, noise: 38, light: 250 },
  { time: '10:00', temperature: 22, noise: 42, light: 400 },
  { time: '11:00', temperature: 23, noise: 55, light: 650 },
  { time: '12:00', temperature: 24, noise: 61, light: 800 },
  { time: '13:00', temperature: 23, noise: 48, light: 720 },
  { time: '14:00', temperature: 22, noise: 45, light: 500 },
  { time: '15:00', temperature: 22, noise: 39, light: 350 },
];

function Sensors() {
  const data = {
    labels: readings.map((reading) => reading.time),
    datasets: [
      {
        label: 'Temperature (°C)',
        data: readings.map((reading) => reading.temperature),
        borderColor: '#ef4444',
        backgroundColor: '#ef4444',
        yAxisID: 'temperature',
        tension: 0.3,
      },
      {
        label: 'Noise (dB)',
        data: readings.map((reading) => reading.noise),
        borderColor: '#3b82f6',
        backgroundColor: '#3b82f6',
        yAxisID: 'noise',
        tension: 0.3,
      },
      {
        label: 'Light (lux)',
        data: readings.map((reading) => reading.light),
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
  };

  return (
    <main className="page">
      <h1>Sensor Dashboard</h1>
      <p>Historical temperature, noise and light readings.</p>

      <section id = "past-readings" className="dashboard-card">
        <div style={{ position: 'relative', height: '420px', width: '100%' }}>
          <Line data={data} options={options} />
        </div>

        <button>Zone 1</button>
        <button>Zone 2</button>
        <button>Zone 3</button>
      </section>

      <section id = "live-readings" className="dashboard-card">
        <button>Zone 1</button>
        <button>Zone 2</button>
        <button>Zone 3</button>

        <div class = "card-container">
          <div id = "temperature" className = "reading-card" >get zone temp</div>
          <div id = "noise" className = "reading-card" >get zone noise</div>
          <div id = "light" className = "reading-card" >get zone light</div>
        </div>
        </section>
    </main>
  );
}

export default Sensors;
