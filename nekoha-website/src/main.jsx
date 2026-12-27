import { StrictMode } from 'react'
import { createRoot } from 'react-dom/client'

// Components
import Navbar from './components/navbar.jsx'
import Footer from './components/footer.jsx'

// Pages
import Index from './pages/index.jsx'

// SCSS
import './scss/theme.scss'

createRoot(document.getElementById('root')).render(
    <StrictMode>
        <Navbar />
        <div className="flex-grow-1 p-4">
            <Index />
        </div>
        <Footer />
    </StrictMode>,
)