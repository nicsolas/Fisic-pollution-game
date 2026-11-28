# 20 — Architettura del Rifugio di Elena (Loggia dell'Alba) & Stazioni Empiriche di Fisica Pura

**Autore**: `@artista-1` (World Environments, Biomes & Architecture Artist)
**File modificati**:
- `src/app/render/palette.h`
- `src/app/render/procedural_art.h`
- `src/app/render/procedural_art.cpp`
- `docs/ART_DIRECTION.md`

---

## 1. Palette e Token Cromatici del Laboratorio (`src/app/render/palette.h`)

Per dare al **Rifugio di Elena — Loggia dell'Alba** (`StructureId::ElenaWorkshop`) un'identita' visiva calda, accogliente e antico-scientifica, sono stati introdotti in `eco::app::pal`:

1. **`kPalElenaWorkshop` (e alias `kPalStructureWorkshop`)**:
   - Quarta `StructurePalette` selezionata da `StructurePaletteByIndex(3)` / `GetStructurePalette(StructureId::ElenaWorkshop)`.
   - Combina il travertino dorato delle Terrazze dell'Alba (`wall_top_healthy = {178, 156, 120}`) con passerelle in legno di cedro e ulivo (`plat_top_healthy = {174, 138, 92}`, `plat_body_healthy = {108, 80, 52}`), filetti in ottone astronomico (`plat_rim_healthy = {244, 204, 114}`) e luce zenitale dorata (`liquid_healthy = {255, 226, 146, 135}`).
2. **Token Materici Condivisi per le Stazioni del Laboratorio e la Modalita' Fisica Pura**:
   - Legno e intarsi: `kWorkshopWoodDark`, `kWorkshopWoodWarm`, `kWorkshopBrassInlay`.
   - Lavagna delle Sei Leggi: `kChalkboardSlate`, `kChalkboardFrame`, `kChalkWhite`, `kChalkCyan`, `kChalkAmber`, `kChalkEmerald`.
   - Tavolo Geodetico e Fisica Pura: `kGeodesicTableStone`, `kGeodesicGridCyan`, `kPurePhysicsGold`.
   - Galleria delle 4 Ere: `pal::WorkshopEraColor(int era_index)` e `pal::EraAccentColor(int era_index)` (Era I Oro solare, Era II Zaffiro/Ciano idraulico, Era III Rame geotermico, Era IV Giada armonica).

---

## 2. Architettura del Rifugio di Elena nell'Overworld e in Side-Scrolling (`src/app/render/procedural_art.cpp`)

### A. Ingresso Monumentale nelle Terrazze dell'Alba (`ZoneId::DawnTerraces`)
- **`DrawStructurePortalTile` (`StructureId::ElenaWorkshop`)**:
  - Soglia in travertino dorato con stipiti in legno di cedro (`kWorkshopWoodWarm`) e guide d'ottone (`kWorkshopBrassInlay`), bagliore caldo di lanterna dall'interno e piccolo astrolabio in ottone e giada sull'architrave centrale.
- **Lastricato Astronomico d'Ingresso (`DrawOverworldProceduralMap`)**:
  - Davanti alla soglia del Rifugio (`{336.0f, 888.0f}`) viene disegnata una rosa meridiana circolare in travertino, bronzo e giada che segna l'ingresso della Loggia dell'Alba.
- **Stele Diegetica (`DrawOverworldProceduralProps`)**:
  - Targa scolpita `"RIFUGIO DI ELENA"` con accento `kPurePhysicsGold`, e stele interna `"TERRAZZE [USCITA]"` accanto all'`ExitPortal`.

### B. Fondale in Parallasse (`DrawElenaWorkshopBackdrop`)
- **Grandi Vetrate ad Arco Panoramiche**: 5 finestre ad arco affacciate sul cielo e sulle colline di ulivi della Conca di Meridia, attraversate da fasci obliqui di luce solare la cui intensita' cresce con il risanamento dell'ecosistema (`1.0f - poll`).
- **Pilastri, Volte e Scaffalature da Studio**: pilastri in travertino dorato con archi in legno di cedro, scaffalature a due ordini popolate deterministicamente (`Hash2`) con rotoli di pergamena, cilindri d'ottone/giada e vasi in terracotta con piante aromatiche e germogli d'ulivo bianco, oltre a lanterne sospese oscillanti.

### C. Cornici Architettoniche 2.5D delle 3 Stazioni (`DrawElenaWorkshopStationsArchitecture`)
In coordinamento con `@ingegnere-1` (layout `18x36`) e `@artista-2` (`world_entities.cpp`):
1. **Stazione Ovest (`col 7..11`, centro `x = 456 px`) — Nicchia della Lavagna delle Sei Leggi**:
   - Pedana in legno di cedro e ottone, lesene laterali, timpano superiore con goniometro astronomico inciso (`"LAVAGNA DELLE SEI LEGGI"`) e mensola portagessi con i 4 gessetti colorati.
2. **Stazione Centrale (`col 13..28`, `x = 624..1392 px`) — Galleria Vivente delle 4 Ere**:
   - 4 grandi arcate museali (larghe 4 tile ciascuna, allineate ai 16 piedistalli delle reliquie da `x = 648 px` a `x = 1368 px`) con cartigli in bronzo (`"ERA I - ALBA DELLE OMBRE"`, `"ERA II - ACQUE E SUONO"`, `"ERA III - INVERNO DI PECE"`, `"ERA IV - SIGILLO D'ARMONIA"`) e illuminazione zenitale proporzionale al numero di reliquie raccolte in ciascuna Era.
3. **Stazione Est (`col 30..34`, centro `x = 1560 px`) — Loggia Geodetica dei Viaggi Rapidi**:
   - Nicchia cartografica con grande quadrante stellare a parete i cui 6 nodi distrettuali si accendono dinamicamente in base a `world.IsZoneVisited(zone)`, cartiglio `"LOGGIA GEODETICA - VIAGGI RAPIDI"` e pedana geodetica a pavimento.

---

## 3. Stazioni Empiriche Differenzate per la Modalita' "Fisica Pura" (`DrawObservationNodeProp`)

Per supportare il rilevamento empirico su tutti i 6 distretti dell'Overworld e le 3 strutture dei monumenti:
1. **Terrazze dell'Alba (Lambert)**: meridiana ottagonale in travertino con stilo gnomonico graduato, arco a $45^\circ$ in oro e ombra proiettata ($H = 1.20\,\text{m}, S = 1.20\,\text{m}$).
2. **Quartiere dei Canali & Cisterne Ipogee (Stevino)**: colonna piezometrica in vetro zaffiro con tacche metriche in calce e manometro circolare laterale ($98.1\,\text{kPa}$).
3. **Altopiano dei Venti & Torre del Pendolo (Galileo)**: castelletto cronometrico ad A in ottone con filo e lente di pendolo oscillante in tempo reale ($T_0 = 2.840\,\text{s}$).
4. **Giardini Sospesi (Lorentz)**: banco esagonale con doppio diapason in giada e oro e fronti d'onda acustici concentrici ($114\,\text{Hz} + 6\,\text{Hz}$).
5. **Caldera delle Fumarole & Camera Geotermica (Carnot)**: manometro differenziale in basalto e rame con doppio cilindro termico per la sorgente fredda ($T_C = 300\,\text{K}$, ciano) e calda ($T_H$, ambra).
6. **Santuario dell'Armonia (Interferenza d'Astrolabio)**: sestante pentagonale in marmo avorio e bronzo con cerchio armillare suddiviso in 5 settori elementali ($360^\circ / 5 = 72^\circ$).
- Inoltre, in `DrawStructureProceduralBackdropAndMap`, il ciclo di rendering di `puzzle.observation_nodes` e' stato esteso a **tutte le strutture interne**, rendendo visibili in world-space anche i nuovi nodi empirici della Torre del Pendolo e della Camera Geotermica.
