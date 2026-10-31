import { BrowserRouter, Routes, Route, NavLink } from 'react-router-dom';
import Home from './Home.jsx' 
import Sensors from './Sensors.jsx'
import Movement from './Movement.jsx'
import Localisation from './Localisation.jsx';

function App() {
  return (
    <BrowserRouter>
      <header className="navbar">

        <nav>
          <NavLink to="/">Home</NavLink>
          <NavLink to="/sensors">Sensor Data Chart</NavLink>
          <NavLink to="/movement">Movement</NavLink>
          <NavLink to="/localisation">Live Location</NavLink>
        </nav>
      </header>

      <Routes>
        <Route path="/" element={<Home />} />
        <Route path="/sensors" element={<Sensors />} />
        <Route path="/user" element={<Movement />} />
        <Route path="/localisation" element={<Localisation />} />
      </Routes>
    </BrowserRouter>
  );
}

export default App;
