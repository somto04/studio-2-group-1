import { useState } from 'react';

function DispensingReport() {
    const today = new Date().toLocaleDateString('en-CA');

    const [selectedDate, setSelectedDate] = useState(today);
    const [reportDate, setReportDate] = useState(null);

    function generateReport(event) {
        event.preventDefault();
        setReportDate(selectedDate);
    }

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
                    Explore fluid dispensing activity
                    for a selected day.
                </p>
            </div>

            <div className="dispensing-card">
                <form
                    className="dispensing-controls"
                    onSubmit={generateReport}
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
                            onChange={(event) =>
                                setSelectedDate(event.target.value)
                            }
                        />
                    </div>

                    <button
                        className="generate-report-button"
                        type="submit"
                    >
                        Generate report
                    </button>
                </form>

                <div className="dispensing-summary">
                    <span>Total dispensed</span>
                    <strong>—</strong>
                </div>

                <div
                    className="dispensing-empty"
                    role="status"
                >
                    <h3>
                        {reportDate
                            ? 'Dispensing data unavailable'
                            : 'No report generated'}
                    </h3>

                    <p>
                        {reportDate
                            ? 'Dispensing data is not yet connected.'
                            : 'Select a date and generate a report.'}
                    </p>
                </div>
            </div>
        </section>
    );
}

export default DispensingReport;