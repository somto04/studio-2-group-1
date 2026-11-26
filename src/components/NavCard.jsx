import { Link } from 'react-router-dom';
import './NavCard.css';

// Reusable entry point to a laboratory service
function NavCard({
    number,
    title,
    description,
    icon,
    path,
    available = true
}) {
    const content = (
        <>
            <div className="navigation-card-header">
                <div className="navigation-card-icon" aria-hidden="true">
                    {icon}
                </div>

                <span className="navigation-card-number" aria-hidden="true">
                    {number}
                </span>
            </div>

            <h3>{title}</h3>

            <p className="navigation-card-description">
                {description}
            </p>

            <div className="navigation-card-footer">
                <span>
                    {available ? 'Explore' : 'Coming soon'}
                </span>

                {available && (
                    <span aria-hidden="true">↗</span>
                )}
            </div>
        </>
    );

    // Avoid broken links to services still in development
    if (!available) {
        return (
            <article className="navigation-card is-unavailable">
                {content}
            </article>
        );
    }

    return (
        <Link to={path} className="navigation-card">
            {content}
        </Link>
    );
}

export default NavCard;