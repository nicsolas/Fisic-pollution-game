# 18 — Architettura Core: Rifugio di Elena (`ElenaWorkshop`), Modalita' Fisica Pura Completa, Fast Travel e Ottica Speculare

**Autore**: `@ingegnere-1` (Core Systems, World & Collectibles Architect)  
**Riferimenti Roadmap**: `docs/TODO_VERSO_1_0.md` — Punti **2.1**, **2.3** e **2.4**  
**File Modificati**:
- `src/core/math_types.h`
- `src/core/story.h`, `src/core/story.cpp`
- `src/core/machine.h`, `src/core/machine.cpp`
- `src/core/tilemap.cpp`
- `src/core/structure_puzzles.h`, `src/core/structure_puzzles.cpp`
- `src/core/simulation.h`, `src/core/simulation.cpp`
- `src/core/save_data.h`, `src/core/save_data.cpp`

---

## 1. Punto 2.1 — Base del Giocatore: `Rifugio di Elena - Loggia dell'Alba` (`StructureId::ElenaWorkshop`)

### 1.1 Modellazione in `math_types.h`, `tilemap.cpp` e `structure_puzzles.*`
- Aggiunto `StructureId::ElenaWorkshop = 3` (`StructureId::Count = 4`) e `LocationId::ElenaWorkshop = 4` con conversioni bidirezionali `LocationFromStructure` / `StructureFromLocation` e metadati:
  - `StructureName(StructureId::ElenaWorkshop)` -> `"Rifugio di Elena - Loggia dell'Alba"`
  - `StructureSubtitle(StructureId::ElenaWorkshop)` -> `"Osservatorio da campo, lavagna delle leggi e galleria delle ere"`
- **Portale nell'Overworld (`ZoneId::DawnTerraces`)**:
  - Collocato nella loggia sud-ovest alle coordinate tile `{18, 6}..{18, 7}` (`world_center = {336.0f, 888.0f}`, `exit_spawn` a `{19, 7}`), accanto allo spawn iniziale delle Terrazze dell'Alba (`{19, 10}`).
- **Mappa Side-Scrolling Interna (`BuildElenaWorkshopMap`, `18 righe x 36 colonne`)**:
  - Pavimento continuo a riga `16..17` (piano di calpestio a riga `15`, `y = 744.0f`).
  - `ExitPortal` a `{15, 2..3}` e spawn d'ingresso a `{15, 5}`.
  - **Coordinate autorevoli delle 3 stazioni diegetiche** esposte in `src/core/structure_puzzles.h`:
    1. `GetWorkshopBlackboardPos(tile_size)` -> tile `{15, 9}` (`{456.0f, 744.0f}`): **Lavagna delle Sei Leggi Fisiche**.
    2. `GetWorkshopRelicPedestalPos(id, tile_size)` -> tile `{15, 13..28}` (`x = 648.0f .. 1368.0f`, `y = 744.0f`): **Galleria Vivente delle 4 Ere (16 Piedistalli Fisici delle Reliquie)**, 4 per ciascuna `CollectibleEra`.
    3. `GetWorkshopFastTravelPos(tile_size)` -> tile `{15, 32}` (`{1560.0f, 744.0f}`): **Tavolo Geodetico / Console di Spedizione (Viaggio Rapido)**.

### 1.2 Interazioni `[E]` e Viaggio Rapido (`WorldContext`)
- In `WorldContext` (`src/core/simulation.h`):
  - `visited_zones`: array `std::array<bool, 6>` aggiornato automaticamente a ogni ingresso/transizione di zona e serializzato in `saves/conca_di_meridia.sav`.
  - `workshop_blackboard_open`, `workshop_fast_travel_open`, `workshop_selected_zone_index`, `workshop_inspected_relic_id`, `blackboard_prompt_visible`, `fast_travel_prompt_visible`, `nearest_pedestal_relic_id`.
  - `IsZoneVisited(ZoneId)`, `VisitedZonesCount()`, `CanFastTravelTo(ZoneId)` ed `ExecuteWorkshopFastTravel(ZoneId)` che chiude gli overlay del Laboratorio, scarica la struttura dalla RAM e trasferisce Elena direttamente nel distretto scelto emettendo `StoryEvent::WorkshopFastTravelUsed`.

---

## 2. Punto 2.3 — Evoluzione Completa della Modalita' Hard ("Fisica Pura")

### 2.1 Copertura Completa degli `ObservationNode` Empirici (6 Zone + 3 Strutture)
Oltre alle 9 stazioni del Vertical Slice (`DawnTerraces`, `CanalQuarter`, `HypogeanCisterns`), tutte le zone dell'Overworld e tutte le strutture dei monumenti dispongono ora di stazioni `ObservationNode` con le grandezze fisiche sperimentali esatte:
- **Terrazze dell'Alba (`SolarArray` — Legge di Lambert)**: stilo gnomonico $H = 1.20\,\text{m}$, ombra $S = 1.20\,\text{m}$ ($\tan\theta_{\text{sole}} = 1.00 \Rightarrow \theta = 45.0^\circ$).
- **Quartiere dei Canali & Cisterne Ipogee (`HydroTurbine` — Legge di Stevino)**: $\rho = 1000\,\text{kg/m}^3$, $g = 9.81\,\text{m/s}^2$, $P_0 = 98.1\,\text{kPa}$ ($h = P_0 / (\rho g) = 10.0\,\text{m}$).
- **Altopiano dei Venti & Torre del Pendolo (`PendulumRegulator` — Isocronismo di Galileo)**: 10 oscillazioni della Campana Madre in $28.40\,\text{s}$ ($T_0 = 2.840\,\text{s}$, $g = 9.81\,\text{m/s}^2 \Rightarrow L = g(T_0/2\pi)^2 = 2.00\,\text{m}$).
- **Giardini Sospesi (`HarmonicResonator` — Risonanza di Lorentz)**: diapason campione $f_{\text{rif}} = 114.0\,\text{Hz}$ con battimento $\Delta f = +6.0\,\text{Hz}$ e $Q = 3.0$ ($f_0 = 120.0\,\text{Hz}$).
- **Caldera delle Fumarole & Camera Geotermica (`ThermalExchanger` — Ciclo di Carnot)**: condensatore freddo $T_C = 300.0\,\text{K}$, rendimento nominale d'incisione $\eta_C = 50.0\%$ ($T_H = T_C / (1 - \eta_C) = 600.0\,\text{K}$).
- **Santuario dell'Armonia (`CentralAstrolabe` — Interferenza di Fase)**: cerchio armillare di $360.0^\circ$ suddiviso in $N = 5$ archi elementali ($\phi_0 = 360^\circ / 5 = 72.0^\circ$).

Esposti in `WorldContext`:
- `GetEmpiricalNodesForMachine(MachineType type)`
- `MachineEmpiricalRawDataSummary(MachineType type)`
- `MachineEmpiricalDerivationHint(MachineType type)`

### 2.2 Certificazione e Persistenza "Maestro della Fisica Pura"
- In `Machine`: `bool calibrated_in_hard_mode = false;` (registrato in `ConfirmClean` / `ConfirmRisky` quando `hard_physics_mode == true`, azzerato su `TriggerBypass`).
- In `WorldContext`: `HardModeMonumentsCount()`, `IsPurePhysicsMasteryEarned()` e `pure_physics_mastery_earned`, con emissione automatica di `StoryEvent::PurePhysicsMasteryUnlocked`.
- In `SaveSummary` e `save_data.cpp`: serializzazione e lettura di `pure_physics_mastery`, `hard_mode_monuments`, `visited_zones` e del 10° campo `calibrated_in_hard_mode` per ciascun monumento `machine_0..5`.

---

## 3. Punto 2.4 — Ottica Speculare Continua ($\theta_i = \theta_r$) e Specchi a 8 Angoli ($45^\circ$)

- In `SolarMirror` (`src/core/simulation.h`):
  - Aggiunti `normal_angle_deg`, `incidence_angle_deg`, `reflection_angle_deg` e `fine_45_mode` (supporto a 8 orientamenti a passo $45^\circ$, inclusi raggi diagonali).
- Implementata `ComputeSpecularReflection(Vec2 incident_dir, float mirror_normal_deg, float* out_theta_deg)` secondo la legge vettoriale della riflessione speculare $\mathbf{r} = \mathbf{d} - 2(\mathbf{d}\cdot\mathbf{n})\mathbf{n}$, aggiornando in tempo reale in `RecomputeSolarBeams` la normale bisettrice e gli angoli $\theta_i = \theta_r$ su ogni specchio colpito.
