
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

// Temporary sample readings
const readings = [
  { time: '09:00', temperature: 21, noise: 38, light: 250 },
  { time: '10:00', temperature: 22, noise: 42, light: 400 },
  { time: '11:00', temperature: 23, noise: 55, light: 650 },
  { time: '12:00', temperature: 24, noise: 61, light: 800 },
  { time: '13:00', temperature: 23, noise: 48, light: 720 },
  { time: '14:00', temperature: 22, noise: 45, light: 500 },
  { time: '15:00', temperature: 22, noise: 39, light: 350 },
];

function App() {
  const data = {
    labels: readings.map(r => r.time),
    datasets: [
      {
        label: 'Temperature (°C)',
        data: readings.map(r => r.temperature),
        borderColor: '#ef4444',
        backgroundColor: '#ef4444',
        yAxisID: 'temperature',
        tension: 0.3,
      },
      {
        label: 'Noise (dB)',
        data: readings.map(r => r.noise),
        borderColor: '#3b82f6',
        backgroundColor: '#3b82f6',
        yAxisID: 'noise',
        tension: 0.3,
      },
      {
        label: 'Light (lux)',
        data: readings.map(r => r.light),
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
    <main className="dashboard">
      <h1>Environmental Monitoring</h1>
      <p>Historical temperature, noise and light readings.</p>

      <section className="chart-card">
        <div className="chart-container">
          <Line data={data} options={options} />
        </div>
      </section>
    </main>
  );
}

export default App;
