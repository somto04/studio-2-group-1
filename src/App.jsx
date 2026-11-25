import { BrowserRouter, Routes, Route, NavLink } from 'react-router-dom';
import Home from './Home.jsx' 
import Sensors from './Sensors.jsx'
import Localisation from './Localisation.jsx'


function App() {
  return (
    <BrowserRouter>
      <header className="navbar">

        <nav aria-label="Main navigation">
          <NavLink to="/">Home</NavLink>
          <NavLink to="/sensors">Sensor Data Chart</NavLink>
          <NavLink to="/localisation">Localisation</NavLink>
        </nav>
      </header>

      <Routes>
        <Route path="/" element={<Home />} />
        <Route path="/sensors" element={<Sensors />} />
        <Route path="/localisation" element={<Localisation />} />
      </Routes>
    </BrowserRouter>
  );
}

export default App;
