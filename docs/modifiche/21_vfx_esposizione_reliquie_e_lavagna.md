# 21 — Rendering World-Space & Overlay UI del Rifugio di Elena, Taccuino Fisica Pura, Badge & Animazioni Espressive

**Autore**: `@artista-2` (Characters, Monuments, Collectibles, VFX & UI Style Artist)  
**Data**: 2026-11-28  
**Riferimenti Roadmap**: `docs/TODO_VERSO_1_0.md` — Punti **2.1**, **2.3** e **2.4**

---

## 1. Punto 2.1 — Rendering World-Space & Overlay del `Rifugio / Laboratorio di Elena` (`StructureId::ElenaWorkshop`)

### 1.1 Stazioni World-Space (`src/app/render/world_entities.cpp` — `DrawElenaWorkshopStationsWorldSpace`)
All'interno della quarta struttura side-scrolling (`StructureId::ElenaWorkshop`, *Rifugio di Elena — Loggia dell'Alba*), `world_entities.cpp` disegna sopra le cornici architettoniche di `procedural_art.cpp`:

1. **Lavagna delle Sei Leggi Fisiche (`eco::GetWorkshopBlackboardPos()`)**:
   - Griglia world-space a **6 quadranti di gesso** (`1.LAMBERT`, `2.STEVINO`, `3.GALILEO`, `4.LORENTZ`, `5.CARNOT`, `6.ASTROLABIO`), con colore dinamico in base allo stato del monumento (`pal::kChalkEmerald` per Armonia Pulita, `pal::kChalkAmber` per Regime Critico, `pal::kAccentDirty` per Bypass a Pece, `pal::kChalkCyan` se inattivo) e sigillo ottagonale dorato sui quadranti risolti in **Fisica Pura**.
   - Medaglione superiore `DrawPurePhysicsBadge` e prompt contestuale `[E] Consulta Lavagna delle Sei Leggi & Rilievi Empirici`.
2. **Galleria Vivente delle Quattro Ere — Esposizione Fisica delle 16 Reliquie (`eco::GetWorkshopRelicPedestalPos(id)`)**:
   - **16 piedistalli fisici** in travertino scolpito e bronzo con targhetta codice (`I.1`..`IV.4`) e teca protettiva di cristallo e bronzo, suddivisi nelle 4 arcate delle Ere (`Era1_Dawn`, `Era2_WatersAndSound`, `Era3_PitchWinter`, `Era4_HarmonySeal`).
   - Quando una reliquia è stata raccolta (`world.collectibles.IsCollected(id)`), la teca si illumina con l'aura cromatica dell'Era (`EraAccentColor(meta.era)`), proietta un fascio verticale e un anello armonico alla base, e mostra l'**icona 2.5D della reliquia** (`DrawRelicGlyph` per `Stele`, `Astrolabe`, `Prism`, `Cylinder`, `FossilSeed`) fluttuante con 2 scintille orbitali.
   - Avvicinandosi o premendo `[E]`, compare il cartiglio world-space con codice, titolo, nome dello strumento e sintesi dell'effetto attivo (`GetRelicGameplaySpec(id)`).
3. **Tavolo Geodetico dei Viaggi Rapidi (`eco::GetWorkshopFastTravelPos()`)**:
   - Console circolare in pietra geodetica e ottone con globo/costellazione olografica rotante dei 6 distretti della Conca di Meridia (nodi accesi col colore del bioma per i distretti visitati) e prompt `[E] Tavolo Geodetico — Viaggio Rapido verso i Distretti`.

### 1.2 Overlay Screen-Space (`src/app/calibration_ui.cpp` & `src/app/structure_state.cpp`)
- **`DrawWorkshopBlackboardModal`**:
  - Lavagna a pieno schermo (`1140x644`) con fascia delle **Costanti Fondamentali di Meridia** ($\rho = 1000\,\text{kg/m}^3$, $g = 9.81\,\text{m/s}^2$, $Q = 3.0$, $T_C = 300.0\,\text{K}$) e **6 Schede Legge** (3x2) contenenti formula matematica, contatore e testo dei **Rilievi Empirici sul Campo** (`GetEmpiricalNodesForMachine`, `MachineEmpiricalRawDataSummary`), **Guida al Calcolo Manuale** (`MachineEmpiricalDerivationHint`) e stato attuale del monumento senza alcuno spoiler del valore target per i monumenti non ancora calibrati.
- **`DrawWorkshopFastTravelModal`**:
  - Console di Spedizione (`1120x632`) con diagramma della rete anulare dei condotti geodetici e 6 schede distretto selezionabili via tastiera (`A/D`, `W/S`, frecce, `1..6`, `INVIO`) o click del mouse, che invocano `world.ExecuteWorkshopFastTravel(zid)` effettuando la transizione immediata in `OverworldState` (`src/app/structure_state.cpp`, `src/app/overworld_state.cpp`).

---

## 2. Punto 2.3 — Evoluzione della Modalità Hard ("Fisica Pura") & Badge Dedicato

1. **Medaglione / Coccarda `DrawPurePhysicsBadge` (`src/app/render/ui_style.h`, `src/app/render/ui_style.cpp`)**:
   - Coccarda ottagonale vettoriale in ardesia, ottone e oro solare (`pal::kPurePhysicsGold`) con compasso geometrico inciso e nucleo di giada.
   - Integrata nella barra superiore HUD (`calibration_ui.cpp` con contatore `FISICA PURA X/6`), sulla Lavagna del Laboratorio e nel Banco di Calibrazione.
2. **Taccuino dei Rilievi Empirici nel Banco di Calibrazione (`src/app/calibration_ui.cpp`)**:
   - In modalità **Fisica Pura (`hard_physics_mode`)**, mentre lo slider resta privo di tacche target, barre verdi o anteprime live, il banco espone il **Taccuino di Campo** con i dati grezzi misurati dagli `ObservationNode` del monumento (`MachineEmpiricalRawDataSummary`), la nota rilevata sul posto e l'equazione di derivazione (`MachineEmpiricalDerivationHint`), permettendo al giocatore di calcolare a mano il valore esatto e impostarlo con la rotellina del mouse (`Shift` = regolazione fine `0.25x`).

---

## 3. Punto 2.4 — Evoluzione Artistica, Animazioni Espressive & Goniometro Ottico Continuo

1. **Animazioni Espressive di Elena Valli (`DrawScientistProtagonist` in `src/app/render/world_entities.cpp`)**:
   - **Sciarpa / Mantello Articolato Reattivo**: coda a segmenti dinamici che ondeggia con la velocità di movimento e reagisce fisicamente alle raffiche dell'Altopiano dei Venti (`zone_mechanics.wind`).
   - **Postura di Studio con Taccuino & Stilo d'Ottone**: quando Elena è ferma vicino a un `ObservationNode`, davanti alle stazioni del Rifugio o durante una scansione empirica `[Q]`, apre il taccuino di pergamena e annota le misure con micro-movimento dello stilo d'ottone e riflesso ottico continuo sulla lente oculare.
2. **Animazioni Espressive dei 4 NPC (`DrawWorldNpcCharacter` in `src/app/render/world_entities.cpp`)**:
   - **Clara Sereni**: srotola e consulta una cianografia idraulica ciano.
   - **Lorenzo Altieri**: lanterna-astrolabio con oscillazione pendolare continua e codice membranaceo.
   - **Miriam Ferro**: spore di polline dorato bio-luminescente che salgono dalla fiala di vetro-giada.
   - **Matteo Verrini**: manometro tascabile d'ottone con lancetta oscillante.
3. **Goniometro Ottico Continuo ($\theta_i = \theta_r$) & Particelle del Laboratorio (`world_entities.cpp`, `particles.cpp`)**:
   - Sugli specchi solari (`SolarMirror`) delle Terrazze dell'Alba viene disegnato il goniometro ottico con vettore normale $\hat{n}$ e lettura live `theta_i = theta_r = XX deg`.
   - In `particles.cpp`, `StructureId::ElenaWorkshop` dispone di pulviscolo dorato sospeso nei fasci solari, micro-scintille cromatiche d'Era sopra le teche delle reliquie raccolte e pulviscolo geodetico ciano sopra il Tavolo dei Viaggi Rapidi.
