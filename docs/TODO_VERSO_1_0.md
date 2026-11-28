# Piano di Sviluppo — Verso EQUILIBRIO v1.0

Questo documento raccoglie sia gli interventi tecnici/ludici prioritari sullo stato attuale della demo (*Primo Altopiano — La Conca di Meridia*), sia le espansioni pianificate per la versione **1.0** e oltre.

---

## 1. Sprint Corrente — Miglioramenti Immediati (Priorità Alta)
Interventi sequenziali e verificati con test automatici e versionamento Git dedicato (il multiplayer locale è volutamente congelato/rimandato a dopo la 1.0):

- [x] **Stabilità & Test Suite**:
  - Ripristinare la compilazione e l'esecuzione della suite E2E (`tests/e2e/e2e_live_adapter.cpp` e `tests/e2e/run_e2e.sh`), attualmente rotta dopo il refactor da `architect_npc` a `npcs` (300/300 PASS).
  - Proteggere `InitWindow()` in `src/app/main.cpp` con verifica `HasLinuxDisplayEnv()` + `IsWindowReady()` per evitare crash `SIGSEGV (139)` in ambienti senza display server.
- [x] **Motore Fisico, Game Feel & Prestazioni Core**:
  - Eliminare le allocazioni heap per-frame in `PlayerManager::ActivePlayers()` (~30+ chiamate/frame) introducendo `ActivePlayerList<T>` su stack + `ForEachActivePlayer`.
  - Implementare il **salto ad altezza variabile** (*variable jump height* / jump-cut al rilascio di `jump_held`) nel side-scrolling (`src/core/physics2d.cpp`).
  - Aggiungere **inerzia morbida** (accelerazione, decelerazione e attrito controllato) sia in top-down che in side-scrolling senza rompere la precisione dei puzzle.
- [x] **Architettura & Pulizia Codice**:
  - Separare il rendering world-space di protagonista, monumenti, NPC e reliquie da `src/app/calibration_ui.cpp` in un modulo dedicato (`src/app/render/world_entities.*`), riducendo `calibration_ui.cpp` da ~2.700 a ~1.350 righe.
  - Migliorare il motore audio procedurale (`src/app/audio/audio_engine.cpp`) con inviluppi anti-click (Hann raised-cosine, soft-limiter `tanh`, micro-fade 2.5 ms) e cooldown throttling su passi/slider.
- [x] **Modalità Hard ("Fisica Pura") — Prima Implementazione Giocabile**:
  - Aggiungere l'opzione selezionabile (`Modalita' Fisica Pura (Hard)`) nelle Impostazioni di Gioco (`saves/settings.cfg`) e nello stato del mondo (`save_data.*`).
  - In modalità Hard, il banco di calibrazione (e le tacche world-space) rimuove le tacche del target, gli indicatori verdi live, la guida automatica e l'anteprima di efficienza pre-prova, introducendo la regolazione fine con rotellina del mouse.

---

## 2. Roadmap verso la Versione 1.0 (Espansione Contenuti)

### 2.1 Base del Giocatore (Rifugio / Laboratorio di Elena)
- [x] Area hub persistente dedicata al giocatore (accessibile dall'Overworld tramite il portale alle *Terrazze dell'Alba* `{18, 6..7}` -> `StructureId::ElenaWorkshop`, mappa side-scrolling `18x36`).
- [x] Banco da lavoro / lavagna di fisica (`Lavagna delle Sei Leggi Fisiche`) dove consultare le leggi scoperte, rivedere le formule matematiche, le costanti fondamentali e i rilievi empirici raccolti sul campo.
- [x] Esposizione fisica delle reliquie raccolte (`Galleria Vivente delle Quattro Ere` con 16 piedistalli e teche di cristallo in world-space oltre al Codex `[J]`).
- [x] Punto di partenza per i viaggi rapidi (`Tavolo Geodetico / Condotti di Spedizione`) verso tutti i distretti esplorati.

### 2.2 Espansione del Mondo oltre il Primo Altopiano
La demo attuale rappresenta il **Primo Altopiano** (6 distretti + 4 strutture con il Rifugio). Per la v1.0 sono previste nuove macro-aree con accesso legato a requisiti fisici e strumenti sbloccati:
- [ ] **Zone Sotterranee Profonde**: reti di caverne geologiche, falde acquifere ad alta pressione e condotti termici accessibili solo dopo aver padroneggiato idrostatica/termodinamica o costruito equipaggiamento adeguato.
- [ ] **Zone Sopraelevate / Picchi**: osservatori in quota, ponti aerei e stazioni eoliche/ottiche raggiungibili completando determinate catene di puzzle o attivando meccanismi di sollevamento nell'altopiano.
- [ ] **Progressione meno lineare**: più percorsi opzionali, scorciatoie sbloccabili e aree secondarie ricompensate con strumenti ludici reali.

### 2.3 Evoluzione della Modalità Hard ("Fisica Pura")
- [x] Differenziare completamente la modalità **Standard** (accessibile, con feedback visivo e curve guidate) dalla modalità **Hard / Fisica Pura**:
  - Nessun indice di target sullo slider, nessuna barra verde live, nessun aiuto GPS/bussola automatica (`ComputeGuidanceDisplay()` senza frecce GPS permanenti in Fisica Pura).
  - Dati ambientali da rilevare sul campo (21 `ObservationNode` distribuiti in tutti i 6 distretti e 3 strutture dei monumenti: ombre gnomoniche, pressioni idrostatiche in kPa, oscillazioni del pendolo, frequenze di battimento in Hz, temperature in Kelvin, archi d'astrolabio) per calcolare a mano la soluzione con la legge fisica corrispondente nel **Taccuino di Campo** e sulla **Lavagna delle Sei Leggi**.
  - Impostazione manuale pura tramite rotellina del mouse / slider fine, con riscontro reale sul monumento solo all'avvio della prova.
  - Badge / tracciamento dedicato (`Sigillo del Calcolo Puro — Maestro della Fisica Pura`, `calibrated_in_hard_mode`, `pure_physics_mastery_earned`) nel salvataggio, nell'HUD, sulla schermata del Titolo, nel Diario e nell'Epilogo per chi completa la campagna in Fisica Pura.

### 2.4 Evoluzione Artistica & Gameplay
- [x] Introdurre animazioni 2D procedurali più espressive per Elena (sciarpa/mantello articolato reattivo alla velocità e alle raffiche di vento, postura di studio con Taccuino di Campo aperto e stilo d'ottone vicino ai nodi empirici e alle stazioni del Rifugio) e per i 4 NPC (cianografia di Clara, lanterna-pendolo e codice di Lorenzo, spore bio-luminescenti di Miriam, manometro oscillante di Matteo).
- [x] Arricchire le meccaniche fisiche in tempo reale nel mondo: riflessione speculare continua $\theta_i = \theta_r$ (`ComputeSpecularReflection`) con goniometro ottico live, vettore normale $\hat{n}$ e supporto a 8 orientamenti ($45^\circ$) sugli specchi solari (`SolarMirror`).

---

## 3. Post-1.0 (Dopo il Rilascio Stabile Desktop)
- [ ] **Porting Mobile (Android / iOS)**:
  - Interfaccia adattiva per schermi touch e aspect ratio variabili.
  - Controlli virtuali (joystick/tap-to-move, rotellina touch per calibrazione fine).
  - Ottimizzazione batteria e profilo grafico dedicato.
- [ ] **Multiplayer Cooperativo Locale (1-4 Giocatori)**:
  - Riprendere l'infrastruttura già predisposta (`PlayerManager`): separare WASD/Frecce su tastiera, camera con zoom dinamico/clamping e ruoli cooperativi nei puzzle.
