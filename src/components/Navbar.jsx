import { NavLink } from 'react-router-dom';
import './Navbar.css';

// navigation bar
const navigation = [
    { path: '/', label: 'Home' },
    { path: '/sensors', label: 'Environment' },
    { path: '/localisation', label: 'Localisation' },
    { path: '/objects', label: 'Object Interactions' },
    { path: '/commentary', label: 'Commentary' }
];

function Navbar() {
    return (
        <header className="navbar">
            <div className="navbar-inner">

                <NavLink
                    to="/"
                    className="navbar-brand"
                    aria-label="B076 Smart Lab home"
                >
                    <span className="brand-symbol" aria-hidden="true">
                        <span />
                    </span>

                    <span>
                        B076<span className="brand-dot">.</span>
                    </span>
                </NavLink>

                <nav aria-label="Main navigation">
                    {navigation.map(({ path, label }) => (
                        <NavLink
                            key={path}
                            to={path}
                            end={path === '/'}
                            className="nav-link"
                        >
                            {label}
                        </NavLink>
                    ))}
                </nav>

            </div>
        </header>
    );
}

export default Navbar;