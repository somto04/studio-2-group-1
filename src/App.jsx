
import { BrowserRouter, Routes, Route, NavLink } from 'react-router-dom';
import Home from './Home.jsx' 
import Sensors from './Sensors.jsx'
import Movement from './Movement.jsx'

function App() {
  return (
    <BrowserRouter>
      <header className="navbar">

        <nav>
          <NavLink to="/">Home</NavLink>
          <NavLink to="/sensors">Sensor Data Chart</NavLink>
          <NavLink to="/movement">Movement</NavLink>
        </nav>
      </header>

      <Routes>
        <Route path="/" element={<Home />} />
        <Route path="/sensors" element={<Sensors />} />
        <Route path="/user" element={<Movement />} />
      </Routes>
    </BrowserRouter>
  );
}

export default App;
export default App;
