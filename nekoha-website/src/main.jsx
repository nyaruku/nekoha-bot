import { StrictMode } from 'react'
import { createRoot } from 'react-dom/client'
import { BrowserRouter, Routes, Route } from 'react-router-dom'

// Components
import Navbar from './components/navbar.jsx'
import Footer from './components/footer.jsx'

// Pages
import Index from './pages/index.jsx'
import Privacy from './pages/privacy.jsx'

// SCSS
import './scss/theme.scss'

createRoot(document.getElementById('root')).render(
    <StrictMode>
        <BrowserRouter>
            <Navbar />
            <div className="flex-grow-1 p-4">
                <Routes>
                    <Route path="/" element={<Index />} />
                    <Route path="/privacy" element={<Privacy />} />
                </Routes>
            </div>
            <Footer />
        </BrowserRouter>
    </StrictMode>,
)