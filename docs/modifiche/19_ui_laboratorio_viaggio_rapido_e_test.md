# Modifica 19 — Integrazione App, UI Diario/Titolo/Epilogo, Automazione CLI & Suite di Test (Milestone v1.0)

**Autore**: `@ingegnere-2` (App Integration, History/Codex UI, Controls & QA Architect)  
**Data**: 2026-11-28  
**Riferimenti Roadmap**: `docs/TODO_VERSO_1_0.md` — Punti **2.1** (*Base del Giocatore: Rifugio / Laboratorio di Elena*), **2.3** (*Evoluzione della Modalità Hard "Fisica Pura"*) e **2.4** (*Evoluzione Artistica & Meccaniche Fisiche Continue*).

---

## 1. Obiettivo dell'Intervento

Integrare a livello di applicazione (`src/app/*`), controlli/menu (`pause_settings_menu.*`, `title_state.*`, `story_ui.*`), automazione CLI (`src/app/main.cpp`) e verifica automatica (`tests/test_main.cpp`, `tests/e2e/*`) le nuove funzionalità del Milestone v1.0:
1. **Rifugio di Elena — Loggia dell'Alba (`StructureId::ElenaWorkshop`)**:
   - Integrazione nel flusso di stato tra `OverworldState` e `StructureState`, incluso il **Viaggio Rapido (Fast Travel)** dal Tavolo Geodetico verso qualsiasi distretto dell'Overworld già visitato (sia da tastiera/controller sia da click mouse sull'overlay).
   - Priorità del tasto `[ESC]` in `PauseSettingsMenu::UpdateAndHandleInput` e blocco dell'apertura del Diario `[H]/[J]` mentre sono aperti gli overlay full-screen della **Lavagna delle Sei Leggi Fisiche** (`workshop_blackboard_open`) o del **Tavolo Geodetico dei Viaggi Rapidi** (`workshop_fast_travel_open`).
   - Panorama procedurale dedicato in `TitleState` (`DrawSavedZoneBackdrop`) quando l'ultima partita salvata si trova all'interno di `StructureId::ElenaWorkshop`.
2. **Modalità Hard ("Fisica Pura") & Certificazione Maestria Empirica**:
   - Badge e stato **`MAESTRO FISICA PURA (6/6)`** / **`FISICA PURA (X/6)`** nella scheda *"ULTIMA PARTITA SALVATA | RIPRENDI DA DOVE HAI LASCIATO"* della schermata del Titolo (`src/app/title_state.cpp`).
   - Badge **`MAESTRO FISICA PURA (6/6)`** / **`FISICA PURA (X/6)`** nell'intestazione del **Diario di Campo (`[H]` Cronologia / `[J]` Codex)** in `src/app/story_ui.cpp`.
   - Badge **`FISICA PURA CERTIFICATA (6/6)`** e paragrafo dedicato di `EndingText(..., pure_physics)` nella schermata di **Epilogo** (`src/app/story_ui.cpp`).
3. **Automazione CLI & Preset `--capture-scene` (`src/app/main.cpp`)**:
   - Supporto a `--structure workshop|rifugio|laboratorio|3` in `ParseStructureArg`.
   - Nuovi flag CLI `--open-blackboard`, `--open-fast-travel`, `--hard-physics`, `--inspect-nodes` e `--capture-scene <preset>` (`workshop`, `blackboard`, `fast-travel`, `pure-physics`, `epilogue-pure`) per catturare e ispezionare in modo deterministico tutte le nuove schermate 1280x720.
   - Estensione di `--headless-e2e` (`RunHeadlessE2E()`) per testare anche l'ingresso nel Rifugio di Elena tramite il portale delle Terrazze dell'Alba e l'esecuzione del Viaggio Rapido verso il Quartiere dei Canali.

---

## 2. File Modificati

### 2.1 `src/app/title_state.cpp`
- **`DrawSavedZoneBackdrop`**:
  - Aggiunto il ramo `save.structure == eco::StructureId::ElenaWorkshop` che disegna le grandi finestre ad arco della Loggia dell'Alba con fasci di luce solare, la Lavagna d'Ardesia a 6 quadranti sulla sinistra, le teche delle reliquie al centro e il Tavolo Geodetico circolare sulla destra.
- **Scheda Riepilogo Salvataggio (`TitleState::Draw`)**:
  - Visualizzazione del contatore `FISICA PURA (X/6)` o `MAESTRO FISICA PURA (6/6)` e del badge rettangolare dorato/giada `SIGILLO FISICA PURA` / `MOD. FISICA PURA` in alto a destra nella card del salvataggio.

### 2.2 `src/app/story_ui.cpp`
- **`FallbackObjective`**:
  - Aggiunto l'obiettivo contestuale `"Rifugio di Elena - Studio e Spedizione"` con suggerimento `"Consulta Lavagna delle Leggi [E], Teche Reliquie [E] o Tavolo Geodetico [E]"` quando il giocatore si trova in `StructureId::ElenaWorkshop`.
- **`DrawStoryLayer`**:
  - Sospensione del pannello obiettivo/dialoghi in sovrimpressione quando `world.workshop_blackboard_open` o `world.workshop_fast_travel_open` è aperto, evitando qualsiasi sovrapposizione con gli overlay modali del Laboratorio.
  - Nella schermata di **Epilogo** (`world.simulation_completed`): passaggio del flag `pure_physics` a `eco::EndingText(clean_ending, relics_found, total_relics, pure_physics)`, intestazione aggiornata con `MAESTRO FISICA PURA` e badge dorato `FISICA PURA CERTIFICATA (6/6)`.
- **`JournalOverlay::DrawOverlay`**:
  - Aggiunto nell'header del Diario di Campo (`[H]` / `[J]`) il badge `MAESTRO FISICA PURA (6/6)` (in oro `pal::kAmberGlow`) o `FISICA PURA (X/6)` (in giada `pal::kJadeGlow`) accanto alla barra di avanzamento dell'Archivio Meridiani.

### 2.3 `src/app/pause_settings_menu.cpp`
- **`PauseSettingsMenu::UpdateAndHandleInput`**:
  - Aggiornata la catena di priorità di `[ESC]` / `START(+)`:
    1. Salto dell'intramezzo tra zone (`interlude.active`);
    2. Chiusura del Banco di Calibrazione (`calibration_modal.is_open`);
    3. Chiusura degli overlay del Laboratorio (`workshop_blackboard_open` / `workshop_fast_travel_open`);
    4. Chiusura del Diario di Campo (`journal->IsOpen()`);
    5. Apertura del Menu di Pausa / Impostazioni.
  - Prevenuto l'avanzamento involontario dei dialoghi in coda con `[INVIO]`/`[E]`/`[SPAZIO]` mentre è aperto un overlay del Laboratorio.

### 2.4 `src/app/main.cpp`
- **`ParseStructureArg`**: aggiunto il riconoscimento di `3`, `workshop`, `rifugio`, `laboratorio`, `elena` per `eco::StructureId::ElenaWorkshop`.
- **`RunHeadlessE2E()`**: aggiunto il test end-to-end headless del portale di `ElenaWorkshop` in `DawnTerraces` e del Viaggio Rapido `ExecuteWorkshopFastTravel(ZoneId::CanalQuarter)`.
- **Sincronizzazione Fast Travel in `RunWindowed()`**: se un click mouse nell'overlay del Tavolo Geodetico esegue `ExecuteWorkshopFastTravel` durante la fase di rendering (`world.current_mode == GameMode::Overworld` mentre `CurrentState()` è `StructureState`), `main.cpp` richiede immediatamente la transizione a `OverworldState` con `returning_from_structure = false` così da preservare la zona di destinazione scelta.
- **Nuovi argomenti CLI**: `--open-blackboard`, `--open-fast-travel`, `--hard-physics`, `--inspect-nodes` e `--capture-scene <preset>`.

### 2.5 `tests/test_main.cpp`
- Aggiunta la suite unitaria e d'integrazione **`TestElenaWorkshopFastTravelPurePhysicsAndSpecularOptics()`**, che verifica:
  1. Contratto degli enum `StructureId::ElenaWorkshop` (`3`, `Count = 4`) e `LocationId::ElenaWorkshop` (`4`), dimensioni mappa `18x36`, presenza di `ExitPortal` e validità geometrica di Lavagna, Tavolo Geodetico e 16 Piedistalli delle Reliquie.
  2. Ingresso nel Rifugio di Elena dalle Terrazze dell'Alba (`StoryEvent::EnteredWorkshop`), apertura/chiusura della Lavagna delle Sei Leggi (`StoryEvent::WorkshopChalkboardRead`), ispezione di una reliquia esposta (`StoryEvent::WorkshopRelicInspect`) ed esecuzione del Viaggio Rapido verso l'Altopiano dei Venti (`ExecuteWorkshopFastTravel`, `StoryEvent::WorkshopFastTravelUsed`).
  3. Copertura e purezza ASCII (`32..126`) di tutti i nodi empirici `ObservationNode` per tutti e 6 i `MachineType` (`GetEmpiricalNodesForMachine`, `MachineEmpiricalRawDataSummary`, `MachineEmpiricalDerivationHint`).
  4. Progressione completa in Modalità **Fisica Pura** (`hard_physics_mode = true`) su tutti i 6 monumenti (`calibrated_in_hard_mode`, `HardModeMonumentsCount() == 6`, `IsPurePhysicsMasteryEarned()`, `StoryEvent::PurePhysicsMasteryUnlocked`), testo aggiuntivo in `EndingText(true, 16, 16, true)` e persistenza completa in `SaveWorldToFile` / `ReadSaveSummary` / `LoadWorldFromFile`.
  5. Legge fisica della riflessione speculare continua `ComputeSpecularReflection` ($\theta_i = \theta_r$) sia a $90^\circ$ sia su angoli diagonali a $45^\circ$.
