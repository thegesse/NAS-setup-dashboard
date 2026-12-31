import { render } from 'preact';
import { LocationProvider, Router, Route } from 'preact-iso';

import { Header } from './components/Header.jsx';
import { Home } from './pages/Home/index.jsx';
import { Install } from './pages/Install.jsx';
import { Dashboard } from './pages/Dashboard.jsx';
import { Logs } from './pages/Logs.jsx';
import { Documentation } from './pages/Documentation/index.jsx';
import { Footer } from './components/Footer.jsx';
import { NotFound } from './pages/_404.jsx';
import './i18n/i18n.js';
import './style.css';

export function App() {
  return (
    <LocationProvider>
      <Header />
      <main>
        <Router>
          <Route path="/" component={Home} />
          <Route path="/install" component={Install} />
          <Route path="/dashboard" component={Dashboard} />
          <Route path="/logs" component={Logs} />
          <Route path="/documentation" component={Documentation} />
          <Route default component={NotFound} />
        </Router>
      </main>
      <Footer />
    </LocationProvider>
  );
}

render(<App />, document.getElementById('app'));
