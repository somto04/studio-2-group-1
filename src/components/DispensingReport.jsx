import { useState } from 'react';
import { Bar } from 'react-chartjs-2';
import {
    Chart as ChartJS,
    CategoryScale,
    LinearScale,
    BarElement,
    Tooltip,
    Legend
} from 'chart.js';
import useDispensingReport from '../hooks/useDispensingReport';

ChartJS.register(
    CategoryScale,
    LinearScale,
    BarElement,
    Tooltip,
    Legend
);

function DispensingReport() {
    const now = new Date();

    const today = [
        now.getFullYear(),
        String(now.getMonth() + 1).padStart(2, '0'),
        String(now.getDate()).padStart(2, '0')
    ].join('-');

    const [selectedDate, setSelectedDate] = useState(today);

    const {
        report,
        loading,
        error,
        generateReport
    } = useDispensingReport();

    function handleSubmit(event) {
        event.preventDefault();
        generateReport(selectedDate);
    }

    const hasData = report && report.validComparisons > 0;

    const chartData = {
        labels: Array.from(
            { length: 24 },
            (_, hour) =>
                `${String(hour).padStart(2, '0')}:00`
        ),
        datasets: [
            {
                label: 'Estimated dispensing',
                data: report?.hourlyTotals ?? [],
                backgroundColor: '#147D60',
                borderRadius: 4
            }
        ]
    };

    const chartOptions = {
        responsive: true,
        maintainAspectRatio: false,
        plugins: {
            legend: {
                display: false
            },
            tooltip: {
                callbacks: {
                    label: (context) =>
                        `${context.parsed.y.toFixed(2)} pp`
                }
            }
        },
        scales: {
            x: {
                ticks: {
                    maxTicksLimit: 12
                },
                grid: {
                    display: false
                }
            },
            y: {
                beginAtZero: true,
                title: {
                    display: true,
                    text: 'Fluid level decrease (pp)'
                }
            }
        }
    };

    return (
        <section
            className="object-section"
            aria-labelledby="dispensing-heading"
        >
            <div className="object-section-heading">
                <h2 id="dispensing-heading">
                    Daily dispensing report
                </h2>

                <p>
                    Explore estimated fluid dispensing activity
                    for a selected day.
                </p>
            </div>

            <div className="dispensing-card">
                <form
                    className="dispensing-controls"
                    onSubmit={handleSubmit}
                >
                    <div className="dispensing-date-field">
                        <label htmlFor="dispensing-date">
                            Report date
                        </label>

                        <input
                            id="dispensing-date"
                            type="date"
                            value={selectedDate}
                            max={today}
                            required
                            disabled={loading}
                            onChange={(event) =>
                                setSelectedDate(event.target.value)
                            }
                        />
                    </div>

                    <button
                        className="generate-report-button"
                        type="submit"
                        disabled={loading}
                    >
                        {loading
                            ? 'Generating...'
                            : 'Generate report'}
                    </button>
                </form>

                <div
                    className="dispensing-summary"
                    aria-live="polite"
                >
                    <span>Estimated total dispensed</span>

                    <strong>
                        {hasData
                            ? `${report.totalDispensed.toFixed(2)} pp`
                            : '—'}
                    </strong>
                </div>

                {hasData ? (
                    <>
                        <div className="dispensing-chart">
                            <h3>Hourly dispensing activity</h3>

                            <p>Report date: {report.date}</p>

                            <div className="dispensing-chart-container">
                                <Bar
                                    data={chartData}
                                    options={chartOptions}
                                    role="img"
                                    aria-label="Hourly estimated fluid dispensing chart"
                                />
                            </div>
                        </div>

                        <p className="dispensing-note">
                            Estimates are based on decreases in the
                            server-calculated remaining fluid level.
                            Values are expressed in percentage points
                            (pp). Hours without valid comparisons
                            contain no recorded estimate.
                        </p>
                    </>
                ) : (
                    <div
                        className="dispensing-empty"
                        role="status"
                    >
                        <h3>
                            {loading
                                ? 'Generating report'
                                : error
                                    ? 'Report unavailable'
                                    : report
                                        ? 'Insufficient readings'
                                        : 'No report generated'}
                        </h3>

                        <p>
                            {loading
                                ? 'Retrieving historical cup readings.'
                                : error
                                    ? error
                                    : report
                                        ? 'No valid dispensing comparisons were available for this date.'
                                        : 'Select a date and generate a report.'}
                        </p>
                    </div>
                )}
            </div>
        </section>
    );
}

export default DispensingReport;