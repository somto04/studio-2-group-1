import './Home.css';
import BusynessCard from './components/BusynessCard.jsx';
import NavCard from './components/NavCard.jsx';
import useBusyness from './hooks/useBusyness.js';

function Home() {
  const { status, updatedAt } = useBusyness();

    return (
        <main className="home-page">

            {/* lab introduction */}
            <section className="home-hero" aria-labelledby="hero-heading">

              <div className="hero-content">

                    <p className="hero-eyebrow">
                        <span className="eyebrow-line" aria-hidden="true" />
                        B076 / SMART LAB
                    </p>

                    <h1 id="hero-heading">
                        A smarter space.
                        <span>A connected lab.</span>
                    </h1>

                    <p className="hero-description">
                        Monitor, understand and interact with your
                        lab through one connected
                        platform.
                    </p>

                </div>

                {/* geometric illustration 
                <div className="hero-visual" aria-hidden="true">
                    <svg viewBox="0 0 320 320" fill="none">

                        {[260, 210, 160, 110].map(size => (
                            <rect
                                key={size}
                                x={(320 - size) / 2}
                                y={(320 - size) / 2}
                                width={size}
                                height={size}
                                rx="28"
                                stroke="currentColor"
                                strokeWidth="1.2"
                                opacity="0.45"
                            />
                        ))}

                        <rect
                            x="135"
                            y="135"
                            width="50"
                            height="50"
                            rx="12"
                            fill="currentColor"
                        />

                        <circle cx="290" cy="160" r="5" fill="currentColor" />
                        <circle cx="55" cy="100" r="5" fill="currentColor" />
                        <circle cx="160" cy="265" r="5" fill="currentColor" />

                    </svg>
                </div>*/}

            </section>
          <BusynessCard
              status={status}
              updatedAt={updatedAt}
          />

          {/* service navigation */}
          <section
              className="home-services"
              aria-labelledby="services-heading"
          >
              <div className="services-heading">
                  <h2 id="services-heading">
                      Explore the lab
                  </h2>

                  <p>
                      Access the connected services within B076.
                  </p>
              </div>

              <div className="services-grid">

                  <NavCard
                      number="01"
                      title="Environment"
                      description="Monitor temperature, light and sound across the laboratory."
                      path="/sensors"
                      icon={
                          <svg viewBox="0 0 24 24" fill="none"
                              stroke="currentColor" strokeWidth="1.6">
                              <path d="M9 14.5V5a3 3 0 0 1 6 0v9.5a5 5 0 1 1-6 0Z" />
                              <path d="M12 9v9" />
                              <circle cx="12" cy="18" r="1.5" />
                          </svg>
                      }
                  />

                  <NavCard
                      number="02"
                      title="Localisation"
                      description="Track device location and explore movement history."
                      path="/localisation"
                      icon={
                          <svg viewBox="0 0 24 24" fill="none"
                              stroke="currentColor" strokeWidth="1.6">
                              <path d="M20 10c0 6-8 11-8 11S4 16 4 10a8 8 0 1 1 16 0Z" />
                              <circle cx="12" cy="10" r="3" />
                          </svg>
                      }
                  />

                  <NavCard
                      number="03"
                      title="Object interactions"
                      description="Explore smart cup activity and intelligent lighting."
                      path="/objects"
                      available={false}
                      icon={
                          <svg viewBox="0 0 24 24" fill="none"
                              stroke="currentColor" strokeWidth="1.6">
                              <path d="M3 8h14v8a4 4 0 0 1-4 4H7a4 4 0 0 1-4-4Z" />
                              <path d="M17 9h2a3 3 0 0 1 0 6h-2" />
                              <path d="M7 2v3M12 2v3" />
                          </svg>
                      }
                  />

                  <NavCard
                      number="04"
                      title="Commentary"
                      description="Stay informed with automated laboratory updates."
                      path="/commentary"
                      available={false}
                      icon={
                          <svg viewBox="0 0 24 24" fill="none"
                              stroke="currentColor" strokeWidth="1.6">
                              <path d="M21 11a8 8 0 0 1-8 8H8l-5 3V11a9 9 0 0 1 18 0Z" />
                              <path d="M7 9h10M7 13h7" />
                          </svg>
                      }
                  />

              </div>
          </section>
        </main>
    );
}

export default Home;