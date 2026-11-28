# VISION -- EQUILIBRIO: Le Cronache di Meridia

## Logline
Sull'antico altopiano monumentale della **Conca di Meridia**, una civilta' perduta di astronomi, idraulici e filosofi naturali costrui' un ecosistema governato unicamente da leggi fisiche, senza combustibili. Secoli dopo la frattura provocata dalle fornaci a pece, la naturalista e cartografa **Elena Valli** risale la Conca con il proprio **Diario di Campo** e una **Lente Empirica**, stabilendo il proprio osservatorio nella **Loggia dell'Alba (`Rifugio di Elena`)**: misurando la luce, la pressione dell'acqua, il periodo del pendolo, la risonanza armonica e il ciclo di Carnot, riaccende i monumenti della Conca, espone nella Galleria Vivente le sedici reliquie delle quattro ere perdute e sceglie tra la pazienza della scienza, l'audacia del regime supercritico e la scorciatoia del combustibile.

## Pilastri di Design
1. **La matematica e' il mestiere della cura**: si osservano sul campo le stazioni empiriche (`ObservationNode`, `[E]` / `[Q]`), si confrontano dati grezzi e leggi fisiche sulla Lavagna del Rifugio o sul banco di calibrazione, si sperimenta con l'Impulso di Prova (`[T]`) e si calibra il monumento (`[E]`).
2. **Modalita' Standard & Modalita' "Fisica Pura" (Hard)**: accanto all'esperienza guidata da curve e feedback visivi, la modalita' **Fisica Pura** elimina ogni tacca target, barra verde pre-prova e bussola GPS automatica, chiedendo al giocatore di calcolare a mano la soluzione dai rilievi empirici sul campo per conquistare il sigillo **"Maestro della Fisica Pura"**.
3. **Tre regimi fisici ed etici reali**: ogni impianto offre l'**Equilibrio Armonico (`CleanSlow`)**, il **Regime Supercritico (`RiskyEfficient`)** che sblocca varchi ad alta spinta al prezzo di tensione strutturale, e il **Bypass a Pece (`DirtyImmediate`)** di cui il mondo porta subito le cicatrici visive ed ecologiche.
4. **Un mondo vasto che guarisce visibilmente + Hub Persistente**: 6 distretti nell'Overworld (`36x50` tile) e 4 strutture interne side-scrolling con gravita' -- incluse le 3 camere tecniche e il **Rifugio di Elena -- Loggia dell'Alba** (`ElenaWorkshop`), base persistente con **Lavagna delle Sei Leggi**, **Galleria Vivente delle 16 Reliquie** e **Tavolo Geodetico per il Viaggio Rapido (Fast Travel)** verso i distretti visitati.
5. **Percezione stratificata e memoria viva**: la Lente evolve in 3 fasi diegetiche (*Sguardo Empirico* -> *Rilievo Metrico* -> *Trama Geodetica*) con goniometro ottico in tempo reale ($\theta_i = \theta_r$), mentre il **Diario di Campo** permette di rileggere in qualsiasi momento la **Cronologia dei Dialoghi (`[H]`)** e il **Codex delle 16 Reliquie-Strumento (`[J]`)**.

## Architettura del Mondo
- **Overworld (`36x50` tile, 6 distretti)**: *Terrazze dell'Alba* (SO), *Quartiere dei Canali & Ponte degli Archi* (Centro-Ovest), *Altopiano dei Venti* (NO), *Giardini Sospesi* (Centro-Est), *Caldera delle Fumarole* (NE), *Santuario dell'Armonia* (SE).
- **4 Strutture Interne Side-Scrolling**:
  - *Cisterne Ipogee* (Stevino + Lorenzo Altieri)
  - *Torre del Pendolo* (Galileo)
  - *Camera Geotermica* (Carnot)
  - *Rifugio di Elena -- Loggia dell'Alba* (`ElenaWorkshop`: hub del giocatore alle Terrazze dell'Alba con Lavagna delle Leggi Fisiche, Galleria a 4 Arcate per i 16 Piedistalli delle Reliquie e Tavolo Geodetico di Viaggio Rapido).
- **Cast**: Elena Valli (protagonista), Clara Sereni (ingegnera dei canali), Lorenzo Altieri (archivista), Miriam Ferro (botanica), Matteo Verrini (Sovrintendente della Compagnia della Pece) e l'**Eco di Meridia** (memoria epigrafica nei cristalli armonici).
- **Collezionabili e Strumenti Vivi**: 16 reliquie divise in 4 Ere Storiche (*Alba delle Ombre*, *Secolo delle Acque e del Suono*, *Inverno di Pece*, *Sigillo dell'Armonia*) e 5 forme materiali (`Stele`, `Astrolabe`, `Prism`, `Cylinder`, `FossilSeed`), ciascuna dotata di un effetto ludico reale ed esposta dal vivo sui piedistalli del Rifugio.

## Direzione Tecnica e Vincoli
- **Core puro C++20 (`src/core/`)**: simulazione fisica, ottica speculare $\theta_i = \theta_r$, tilemap multi-distretto, strutture, collezionabili, rilievi empirici e direzione narrativa totalmente indipendenti dalla grafica (`raylib.h` confinato in `src/app/`).
- **Grafica procedurale 2.5D**: estetica antico-scientifica in pietra calcarea, travertino dorato, basalto, bronzo ossidato, vetro-giada e acqua riflettente, con animazioni espressive dei personaggi (sciarpa reattiva al vento, annotazione su taccuino), teche reliquie illuminate per Era, Lavagna d'ardesia e diagrammi fisici dal vivo.
- **Testi ASCII-safe (`32..126`)**: compatibilita' garantita su tutti i font con word-wrap automatico in Dialogue Box, Cronologia `[H]`, Codex `[J]` e overlay del Laboratorio.
- **Co-op locale**: predisposto a livello architetturale (`PlayerManager` zero-heap) per 1-4 esploratori sullo stesso schermo.

## Fuori Ambito Attuale
- Multiplayer in rete.
- Asset sprite esterni pre-renderizzati (tutta la resa resta procedurale in Raylib).
