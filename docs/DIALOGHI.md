# DIALOGHI, LANDMARK E RELIQUIE -- EQUILIBRIO: Le Cronache di Meridia (v1.0)

> **Copione Reattivo In-Game (`src/core/story_content.cpp`) e Catalogo Strumenti Codex (`src/core/collectible_content.cpp`)**
> Tutti i testi destinati al rendering usano **esclusivamente caratteri ASCII stampabili (codici 32..126)** con apostrofi (`e'`, `piu'`, `civilta'`, `perche'`, `cosi'`) e doppi trattini (`--`).
> Ogni battuta viene trascritta nella **Cronologia Dialoghi (`[H]`)** e ogni manufatto sblocca storia + istruzioni d'uso sul campo nel **Codex (`[J]`)** e nella **Galleria Vivente delle Quattro Ere** dentro il **Rifugio di Elena (`StructureId::ElenaWorkshop`)**.

---

## 1. Cast e Voci Reattive

| Parlante | Ruolo | Registro e Reattivita' alle Scelte |
|---|---|---|
| **Elena Valli** | Naturalista e Cartografa | Taccuino empirico: non anticipa numeri a memoria, ma deduce le leggi da ombre, condotti, schiuma, battimenti, manometri e prove `[T]`. |
| **Clara Sereni** | Ingegnera dei Canali | Calorosa e fiduciosa in `CleanSlow` (apre Ponte + Passaggio Artigiani); vigile sui manometri in `RiskyEfficient`; amara dietro un panno filtrante in `DirtyImmediate`. |
| **Lorenzo Altieri** | Archivista delle Cisterne | Scende commosso al bacino aprendo la Nicchia in `CleanSlow`; ammira con cautela lo Sfioratore Alto in `RiskyEfficient`; ripara tossendo sulle volte alte in `DirtyImmediate`. |
| **Miriam Ferro** | Botanica dei Giardini Sospesi | Sensoriale, attenta a germogli, polveri sottili, semi fossili e risonanze di vetro-giada ($f_{\text{rif}} = 114\,\text{Hz}$, battimento $+6\,\text{Hz}$). |
| **Matteo Verrini** | Sovrintendente della Pece | Pragmatico e umano: rivendica la rapidita' delle fornaci, resta colpito dalla potenza del Regime Critico e depone le chiavi davanti al percorso pulito completo. |
| **Eco di Meridia** | Cristalli Armonici dell'Era IV | Voce epigrafica incisa nella pietra: celebra l'equilibrio paziente, accoglie Elena nella Loggia dell'Alba e consacra il **Sigillo del Calcolo Puro**. |

---

## 2. Guida Ridotta, Obiettivi del Rifugio e Appunti Empirici (`ObjectiveFor`)

Nelle fasi della campagna e nel **Rifugio di Elena (`LocationId::ElenaWorkshop`)**, gli obiettivi non forniscono coordinate GPS ne' valori numerici precompilati, ma **note di lettura diegetica**:

- **Nel Rifugio di Elena (`s.location == LocationId::ElenaWorkshop`)**:
  - *"Rifugio dell'Alba - Studio e Spedizione"* -- `"Consulta Lavagna delle Leggi [E], Teche Reliquie [E] o Tavolo Geodetico [E]."`
- **`Prologo`**:
  - Prima delle osservazioni: *"Taccuino: Leggi le Ombre dell'Alba"* -- `"Osserva meridiane e condotti spenti nel travertino [E], poi usa [Q]."`
  - Dopo il primo rilievo: *"Taccuino: Segui i Condotti d'Ottone"* -- `"Segui le tracce metalliche fino al riflettore e sonda la luce [Q]."`
- **`Atto1_Luce`**:
  - Prima dell'esperimento: *"Ipotesi sulle Terrazze dell'Alba"* -- `"Orienta gli specchi [E], formula un'ipotesi sul banco e prova [T]."`
  - Dopo l'Impulso di Prova: *"Conseguenza e Scelta Solare"* -- `"Valuta l'esito sul banco [E]: Armonia, Regime Critico o Pece."`
  - Post-attivazione differenziato per `CleanSlow` (condotti dorati), `RiskyEfficient` (Cresta Arsa / cavi tesi) e `DirtyImmediate` (veto di Clara per il fumo).
- **`Atto2_Acqua`**:
  - Nei Canali: invita a leggere schiuma, sponde e idrometri `[E]` (o ad applicare il *Diario dell'Idraulico* per aprire le chiuse laminari) seguendo la caduta d'acqua verso i pozzi occidentali.
  - Nelle Cisterne: *"Indagine nei Pozzi di Calma"* (`"Osserva le tacche sommerse [E], formula un'ipotesi e prova con [T]."`) -> *"Il Peso dell'Acqua nella Cisterna"*.
- **Sintesi Vertical Slice (`Atto3_Pendolo` iniziale)** e **Atti III-V**:
  - Invita a incontrare Lorenzo sotto le volte orientali, risalire al **Ponte degli Archi** per il bilancio complessivo con Clara Sereni (`VerticalSliceSynthesis`), e proseguire con i rilievi empirici di Torre del Pendolo, Giardini Sospesi, Camera Geotermica e Santuario dell'Armonia.

---

## 3. Copione Completo dei 45 Eventi (`DialogueForEvent`)

### 3.1 Ciclo Solare, Osservazione e Terrazze dell'Alba
- **`GameStarted`**: Elena nota l'assenza di una bussola automatica e osserva i condotti d'ottone spenti e l'ombra sulla meridiana di travertino; Matteo Verrini offre il bypass immediato a pece `[B]` per scaldare i borghi a valle; Elena sceglie di osservare `[E]`, sondare `[Q]` e mettere alla prova la propria ipotesi.
- **`FirstScan`**: attraverso la Lente `[Q]` Elena rileva che l'ombra dello gnomone ($S = 1.20\,\text{m}$) eguaglia l'altezza dello stilo verticale ($H = 1.20\,\text{m}$), deducendo per la legge di Lambert che la normale dello specchio deve bisecare il quadrante solare prima di verificare con un Impulso di Prova `[T]`.
- **`ObservationClueRead`**: primo appunto dalle stazioni diegetiche (`ObservationNode`) che esplicita il metodo dei Meridiani: *osservare i limiti incisi nella pietra -> scegliere l'ipotesi -> verificare la conseguenza con `[T]`*.
- **`SolarTrialRun`**: l'Impulso di Prova `[T]` scuote la polvere dalle incisioni con un lampo nei condotti d'ottone e misura lo scarto ottico; Matteo commenta il tremito dei morsetti mentre Elena prepara la scelta fra `[INVIO]`, `[R]` e `[B]`.
- **`SolarClean`** *(con guardia reattiva su `solar_approach`)*: in `CleanSlow` i condotti pulsano d'oro caldo, i rovi di pece si sgretolano, tornano le rondini sugli ulivi, si sblocca il Rilievo Metrico `[V]` e Clara chiama entusiasta dai Canali.
- **`SolarRisky`** (`RiskyEfficient`): il raggio concentrato in sovraccarico fonde i rovi aprendo la **Scorciatoia della Cresta Arsa** tra rocce vetrificate; Matteo resta colpito dai 32 watt puliti ma tesi, mentre Clara chiama dai Canali avvertendo che i manometri vibrano al limite termico.
- **`SolarBypassed`** (`DirtyImmediate`): fumo acre di catrame sulle Terrazze, rondini scomparse e rovi neri che serrano i passaggi bassi; Clara parla tossendo dietro un panno bagnato e tiene chiuso il Ponte finche' non si ricalibra l'impianto `[E]` o si bonificano le vasche.

### 3.2 Quartiere dei Canali, Strumenti Vivi e Cisterne Ipogee
- **`EnteredCanalQuarter`** *(variante inquinato vs normale)*: lettura diegetica delle colonnine idrometriche, della schiuma bruna o chiara nei salti d'acqua e del Guado sommerso.
- **`ClaraRecruited`** *(variante `CleanSlow` vs `RiskyEfficient`)*: apertura del **Ponte degli Archi** (e del **Passaggio degli Artigiani** in `CleanSlow`) e dono della **Trama Geodetica (`[V]`)** accompagnata dall'Eco di Meridia.
- **`BioPlanterSeeded`**: il **Seme d'Ulivo Bianco** germoglia nella conca di pietra, spacca la crosta di catrame, dissolve i **Rovi di Pece** e rinfresca il sentiero.
- **`LaminarFordOpened`**: applicando il **Diario dell'Idraulico** sulle leve delle chiuse, la piena diventa un velo laminare silenzioso e fa affiorare asciutto il **Guado degli Idraulici**.
- **`EnteredCisterns`**: Elena ascolta il rimbombo delle cascate e individua le tacche metriche e il manometro piezometrico ($P_0 = 98.1\,\text{kPa}$) sulle colonne sommerse di Stevino.
- **`HydroTrialRun`**: colpo d'ariete controllato `[T]` lungo la condotta forzata; Lorenzo riconosce dall'alto l'antico "colpo d'assaggio" dei fontanieri.
- **`HydroClean` / `HydroRisky` / `HydroBypassed`**: i tre esiti idraulici (acqua limpida + Nicchia dei Cilindri, regime supercritico + Sfioratore Alto + corrente nei Canali al `+45%`, oppure fumo oleoso + ritiro di Lorenzo).
- **`LorenzoRecruited`** *(4 varianti reattive)* e **`VerticalSliceSynthesis`** *(5 combinazioni reattive sul Ponte degli Archi)*.

### 3.3 Atti III-V: Deduzione Empirica per la Modalita' "Fisica Pura"
Nei dialoghi degli Atti III-V, Elena e gli NPC presentano le **grandezze fisiche misurate** sul campo anziche' spoilerare la soluzione come istruzione da menu, premiando chi ragiona con la legge fisica in Modalita' **Fisica Pura**:
- **`EnteredWindPlateau` / `EnteredPendulumTower`**: nella Torre del Pendolo la clessidra della Campana Madre scandisce **10 oscillazioni complete in $28.40\,\text{s}$** ($T_0 = 2.84\,\text{s}$ con $g = 9.81\,\text{m/s}^2$), da cui l'isocronismo di Galileo $T = 2\pi\sqrt{L/g}$ permette di ricavare la lunghezza esatta del braccio d'ottone.
- **`EnteredHangingGardens` / `MiriamMet`**: Miriam spiega come il diapason campione da **$114\,\text{Hz}$** produca un battimento acustico di **$+6\,\text{Hz}$** con le piastre di vetro-giada ($Q = 3.0$), permettendo di ricavare la frequenza fondamentale di risonanza ($f_0 = 114 + 6 = 120\,\text{Hz}$).
- **`EnteredFumaroleCaldera` / `MatteoConfronted` / `EnteredGeothermalChamber`**: nella Camera Geotermica l'acqua delle Cisterne mantiene il condensatore freddo a **$T_C = 300\,\text{K}$**, mentre le incisioni richiedono un **rendimento di Carnot $\eta_C = 50\%$** ($\eta_C = 1 - T_C / T_H \Rightarrow T_H = 600\,\text{K}$).
- **`EnteredHarmonySanctuary` / `AstrolabeUnlocked` / `AstrolabeActivated`**: i cinque sigilli elementali dividono l'angolo giro di **$360^\circ$ in $N = 5$ archi uguali** ($\phi_0 = 360^\circ / 5 = 72^\circ$). Se `s.hard_physics_mode || s.pure_physics_mastery` e' attivo nel percorso pulito, l'Eco di Meridia celebra anche la deduzione empirica pura di Elena.

### 3.4 Rifugio / Laboratorio di Elena (`ElenaWorkshop`) e Traguardo "Maestro della Fisica Pura"
Cinque nuovi eventi narrativi dedicati al Punto 2.1 (Rifugio di Elena) e al Punto 2.3 (Modalita' Fisica Pura):
1. **`StoryEvent::EnteredWorkshop`**:
   - Elena varca la soglia della **Loggia dell'Alba -- Rifugio del Portatore**, scoprendo l'antico osservatorio da campo dell'Era I dove convergono la **Lavagna d'Ardesia delle Sei Leggi `[E]`**, la **Galleria Vivente delle Quattro Ere `[E]`** (16 piedistalli fisici per le reliquie) e il **Tavolo Geodetico dei Viaggi Rapidi `[E]`**; l'Eco di Meridia saluta il ritorno di una mano che unisce misura e memoria.
2. **`StoryEvent::WorkshopChalkboardRead`**:
   - Attivato consultando la **Lavagna delle Sei Leggi Fisiche** nel Rifugio. Reattivo a `s.hard_physics_mode`: in **Fisica Pura** Elena sottolinea come dai dati grezzi trascritti sul taccuino ($H, S, P_0, T_0, \Delta f, T_C, \eta_C, N$) si ricavi a mano ogni parametro senza alcun indicatore precompilato.
3. **`StoryEvent::WorkshopRelicInspect`**:
   - Attivato ispezionando dal vivo un piedistallo nella **Galleria Vivente delle Quattro Ere**: Elena ed Eco di Meridia riflettono su come le reliquie esposte fuori dal solo menu `[J]` compongano la cronaca materiale dell'Altopiano e restino strumenti operativi.
4. **`StoryEvent::WorkshopFastTravelUsed`**:
   - Attivato usando il **Tavolo Geodetico / Console di Spedizione**: l'astrolabio orizzontale risveglia i condotti geodetici anulari dell'Era I, aprendo il passaggio rapido verso i distretti gia' rilevati (`visited_zones`).
5. **`StoryEvent::PurePhysicsMasteryUnlocked`**:
   - Attivato quando tutti e 6 i monumenti della Conca vengono calibrati con successo in **Modalita' Fisica Pura (`hard_physics_mode`)** senza mai ricorrere al bypass a pece. L'Eco di Meridia, Lorenzo Altieri ed Elena consacrano il **Sigillo del Calcolo Puro -- Maestro della Fisica Pura**.

---

## 4. Rilievi Strumentali Sul Campo (`ObservationNode`) & Landmark Diegetici

Per supportare la Modalita' **Fisica Pura (Hard)** su tutta la campagna v1.0, ogni distretto e struttura dispone di stazioni di osservazione empirica con **grandezze fisiche misurate** da cui derivare il valore di calibrazione:

| Area | Stazioni `ObservationNode` | Grandezze Empiriche Misurate | Legge Fisica per il Calcolo |
|---|---|---|---|
| **Terrazze dell'Alba** (`DawnTerraces`) | Meridiana Madre, Condotto d'Ottone, Vasca d'Ulivo | Stilo $H = 1.20\,\text{m}$, ombra $S = 1.20\,\text{m}$ ($H/S = 1.00$); sovraccarico $+3^\circ..+23^\circ$ con stab $<0.40$ | **Lambert**: $\tan\theta_{\text{sole}} = H/S \Rightarrow \theta = 45.0^\circ$ |
| **Quartiere dei Canali & Cisterne** (`CanalQuarter` / `HypogeanCisterns`) | Idrometro, Chiusa, Colonna Piezometrica, Griglia Supercritica | $\rho = 1000\,\text{kg/m}^3$, $g = 9.81\,\text{m/s}^2$, pressione richiesta $P_0 = 98.1\,\text{kPa}$; colpo d'ariete $122.6..147.2\,\text{kPa}$ | **Stevino**: $h = P_0 / (\rho g) \Rightarrow h = 10.0\,\text{m}$ |
| **Altopiano dei Venti & Torre del Pendolo** (`WindPlateau` / `PendulumTower`) | Anemometro di Basalto, Mire di Sincronia, Scappamento Campana Madre, Tirante Volano | 10 oscillazioni in $28.40\,\text{s}$ ($T_0 = 2.840\,\text{s}$), $g = 9.81\,\text{m/s}^2$; overdrive $T = 3.11..3.62\,\text{s}$ | **Galileo**: $L = g (T_0 / 2\pi)^2 \Rightarrow L = 2.00\,\text{m}$ |
| **Giardini Sospesi** (`HangingGardens`) | Diapason Campione di Giada, Camera d'Onda Orientale | Diapason $f_{\text{rif}} = 114.0\,\text{Hz}$ con battimento $\Delta f = +6.0\,\text{Hz}$ ($Q = 3.0$); 3a sub-armonica di $360\,\text{Hz}$ | **Lorentz**: $f_0 = f_{\text{rif}} + \Delta f \Rightarrow f_0 = 120.0\,\text{Hz}$ |
| **Caldera & Camera Geotermica** (`FumaroleCaldera` / `GeothermalChamber`) | Pozzo Condensatore, Collettore di Faglia, Manometro di Carnot, Valvola Vapore | Sorgente fredda $T_C = 300.0\,\text{K}$, rendimento nominale $\eta_C = 50.0\%$ ($0.50$); overdrive $\eta_C = 55.9\%..62.5\%$ | **Carnot**: $T_H = T_C / (1 - \eta_C) \Rightarrow T_H = 600.0\,\text{K}$ |
| **Santuario dell'Armonia** (`HarmonySanctuary`) | Goniometro dei Cinque Sigilli, Anello Armillare di Quadratura | Cerchio completo $360.0^\circ$ diviso in $N = 5$ archi elementali identici; quadratura critica $90^\circ..120^\circ$ | **Interferenza**: $\phi_0 = 360.0^\circ / N \Rightarrow \phi_0 = 72.0^\circ$ |

Inoltre, in `ZoneLandmarks(ZoneId::DawnTerraces)` e' documentata anche la **Loggia dell'Alba -- Rifugio di Elena** (`dawn_workshop`), indicando il portale sud-ovest verso la Lavagna delle Leggi, la Galleria delle Reliquie e il Tavolo Geodetico.

---

## 5. Epilogo Reattivo e Riconoscimento "Maestro della Fisica Pura" (`EndingText`)

La funzione `EndingText(bool clean_path, int relics_found, int total_relics, bool hard_physics_mode = false)` valorizza il completamento in **Modalita' Fisica Pura (Hard)** aggiungendo il riconoscimento dedicato:
- **`SIGILLO DEL CALCOLO PURO - MAESTRO DELLA FISICA PURA`**: *"Hai governato le sei leggi di Meridia tramite pura deduzione empirica e calcolo manuale, senza alcun ausilio strumentale precompilato."*
