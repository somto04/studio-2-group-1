import { BrowserRouter, Routes, Route } from 'react-router-dom';

import Navbar from './components/Navbar.jsx';
import Home from './Home.jsx';
import Sensors from './Sensors.jsx';
import Localisation from './Localisation.jsx';

function App() {
    return (
        <BrowserRouter>
            <Navbar />

            <Routes>
                <Route path="/" element={<Home />} />
                <Route path="/sensors" element={<Sensors />} />
                <Route path="/localisation" element={<Localisation />} />
            </Routes>
        </BrowserRouter>
    );
}

export default App;