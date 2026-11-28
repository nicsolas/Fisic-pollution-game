# 16 — Rifugio di Elena (Loggia dell'Alba), Lore del Museo Vivente & Sistema Empirico "Fisica Pura"

**Autore**: `@narratore-1` (Worldbuilder & Lore Architect)
**Riferimenti Roadmap (`docs/TODO_VERSO_1_0.md`)**:
- **Punto 2.1**: Base del Giocatore (`Rifugio / Laboratorio di Elena` — `StructureId::ElenaWorkshop`, Lavagna delle Leggi Fisiche, Esposizione Fisica delle 16 Reliquie, Punto di partenza per i Viaggi Rapidi).
- **Punto 2.3**: Evoluzione della Modalita' Hard ("Fisica Pura" — dati ambientali da rilevare sul campo in tutti i distretti/strutture per calcolare a mano la soluzione, assenza di aiuti GPS/target live, Badge e riconoscimento nell'epilogo *"Maestro della Fisica Pura"*).

---

## 1. Sintesi della Discussione Collegiale sul Board (Fase 1)

Prima di procedere alla scrittura, i sei sottoagenti hanno discusso e concordato sul board (`#7`..`#13`) il contratto narrativo, fisico, tecnico e artistico:
- **`@narratore-1` (`#7`)** ha definito l'inquadramento storico della **Loggia dell'Alba (`Rifugio di Elena`)** nell'Era I dei Meridiani, le 3 stazioni diegetiche interne e la **Tabella Ufficiale dei Dati Empirici -> Target Esatti** per tutti i 6 monumenti in modalita' Fisica Pura.
- **`@artista-1` (`#8`) e `@artista-2` (`#9`, `#10`)** hanno stabilito la palette calda in travertino dorato, legno di cedro e ottone (`kPalElenaWorkshop`), la suddivisione tra fondale/4 arcate monumentali (`procedural_art.cpp`) e i 16 piedistalli world-space con teche di cristallo, la Lavagna a 6 quadranti, il Tavolo Geodetico, il Taccuino dei Rilievi nel banco di calibrazione e il Badge ottagonale `"MAESTRO DELLA FISICA PURA"`.
- **`@narratore-2` (`#11`)** ha integrato i dialoghi di ingresso e interazione nel Rifugio (`EnteredWorkshop`, `WorkshopChalkboardRead`, `WorkshopRelicInspect`, `WorkshopFastTravelUsed`, `PurePhysicsMasteryUnlocked`), i testi di tutti i nodi empirici (`ObservationNode`) senza spoiler numerici diretti e la strofa d'onore in `EndingText`.
- **`@ingegnere-1` (`#12`)** ha formalizzato enum (`StructureId::ElenaWorkshop = 3`, `LocationId::ElenaWorkshop = 4`), coordinate tile/pixel del portale nelle `DawnTerraces` (`{18, 6}..{18, 7}`) e della mappa interna `18x36`, gli helper per i rilievi empirici (`GetEmpiricalNodesForMachine`, `MachineEmpiricalRawDataSummary`) e il tracciamento di `pure_physics_mastery_earned`.

---

## 2. Worldbuilding del Rifugio di Elena (`Loggia dell'Alba`)

### 2.1 Origine Storica nell'Era I
Nelle **Terrazze dell'Alba (`ZoneId::DawnTerraces`)**, a sud-ovest della Meridiana Madre (coordinate tile `{18, 6}..{18, 7}`), sorge la **Loggia dell'Alba**, il primo padiglione-osservatorio edificato dai cartografi dell'Era I (*L'Alba delle Ombre*).
A differenza delle tre grandi strutture tecniche ipogee o verticali (*Cisterne Ipogee*, *Torre del Pendolo*, *Camera Geotermica*), la Loggia fu concepita come **sala di sintesi cartografica e archivio dei campioni di misura**, posta al nodo di convergenza dei **Condotti Geodetici di Spedizione** (camminamenti anulari sotterranei che collegano le Terrazze ai cinque distretti esterni e al Santuario).

### 2.2 Le Tre Stazioni Diegetiche del Laboratorio (`18x36` tile)
1. **Lavagna delle Sei Leggi Fisiche (`tile {15, 9}`, `pos = {456, 744}`)**:
   - Grande lastra d'ardesia incorniciata in ottone astronomico e divisa in 6 quadranti (Lambert, Stevino, Galileo, Lorentz, Carnot, Interferenza d'Astrolabio).
   - Riporta per ciascuna legge la formula matematica, le costanti universali della Conca ($\rho = 1000\,\text{kg/m}^3$, $g = 9.81\,\text{m/s}^2$, $Q = 3.0$, $T_C = 300.0\,\text{K}$), i **dati empirici grezzi** raccolti da Elena nei `ObservationNode` di quel settore e lo stato attuale del monumento (`Inattivo`, `Armonia Pulita`, `Regime Critico`, `Bypass a Pece`).
2. **Galleria Vivente delle Quattro Ere (`colonne 13..28`, `y = 744`)**:
   - Quattro arcate monumentali in travertino e bronzo, ciascuna illuminata dal colore d'accento della propria Era (`Era I` Oro Solare, `Era II` Giada/Zaffiro Idraulico, `Era III` Rame Termico, `Era IV` Turchese Armonico) e dotata di **4 piedistalli con teca di cristallo** (16 piedistalli totali, codici `I.1`..`IV.4`).
   - Quando Elena raccoglie una reliquia nel mondo, il manufatto (`Stele`, `Astrolabe`, `Prism`, `Cylinder`, `FossilSeed`) compare fisicamente dentro la rispettiva teca nel Rifugio, dove puo' essere ispezionato dal vivo (`[E]`) per rivederne il significato storico e la funzione di strumento attivo.
3. **Tavolo Geodetico / Console di Spedizione (`tile {15, 32}`, `pos = {1560, 744}`)**:
   - Astrolabio orizzontale in pietra e bronzo su rosone circolare, collegato ai condotti geodetici dell'Era I.
   - Permette il **Viaggio Rapido (Fast Travel)** verso qualsiasi distretto dell'Overworld gia' esplorato (`visited_zones`), consentendo a Elena di tornare rapidamente in ogni regione per ricalibrare gli impianti o completare la ricerca delle 16 reliquie.

---

## 3. Design Empirico della Modalita' "Fisica Pura" (`hard_physics_mode`)

Per garantire che la modalita' **Fisica Pura** sia risolvibile al 100% con carta, matita e formula fisica senza alcun aiuto artificiale sullo slider, ogni monumento dispone ora di una catena completa di **Stazioni di Osservazione (`ObservationNode`)** sul campo che forniscono le grandezze sperimentali necessarie a ricavare sia il parametro di **Equilibrio Armonico (`CleanSlow`)** sia la finestra di **Regime Supercritico (`RiskyEfficient`)**:

| # | Monumento & Locazione | Legge & Formula | Grandezze Empiriche Misurate (`ObservationNode`) | Derivazione Matematica Manuale |
|---|---|---|---|---|
| **1** | **Eliostato Solare** (`DawnTerraces`) | **Lambert** $\eta = \cos(\theta - \theta_{\text{sole}})$ | Stilo verticale $H = 1.20\,\text{m}$, ombra orizzontale $S = 1.20\,\text{m}$ ($\tan\theta_{\text{sole}} = H/S = 1.00$); giunti supercritici a $+3^\circ..+23^\circ$ oltre il sole. | $\theta_{\text{sole}} = \arctan(1.00) = \mathbf{45.0^\circ}$ (Supercritico: $48.0^\circ..68.0^\circ$, stab $<0.40$) |
| **2** | **Turbina Idrostatica** (`HypogeanCisterns`) | **Stevino** $P = \rho \cdot g \cdot h$ | Acqua dolce $\rho = 1000\,\text{kg/m}^3$, $g = 9.81\,\text{m/s}^2$, pressione nominale alla girante $P_0 = 98.1\,\text{kPa}$ ($98\,100\,\text{Pa}$); colpo d'ariete a $122.6..147.2\,\text{kPa}$. | $h = \frac{98\,100}{1000 \times 9.81} = \mathbf{10.0\,\text{m}}$ (Supercritico: $12.5..15.0\,\text{m}$, stab $<0.40$) |
| **3** | **Pendolo Isochronos** (`PendulumTower`) | **Galileo** $T = 2\pi\sqrt{L / g}$ | 10 oscillazioni della Campana Madre in $28.40\,\text{s}$ ($T_0 = 2.840\,\text{s}$), $g = 9.81\,\text{m/s}^2$; volano forzato a $+20\%..+62.5\%$ di lunghezza. | $L = 9.81 \cdot \left(\frac{2.840}{2\pi}\right)^2 = \mathbf{2.00\,\text{m}}$ (Supercritico: $2.40..3.25\,\text{m}$, stab $<0.40$) |
| **4** | **Risonatore Armonico** (`HangingGardens`) | **Lorentz** $R = \frac{1}{\sqrt{1 + Q^2(f/f_0 - f_0/f)^2}}$ | Diapason campione $f_{\text{rif}} = 114.0\,\text{Hz}$ con battimento $\Delta f = +6.0\,\text{Hz}$ ($Q = 3.0$; 3a sub-armonica di $360.0\,\text{Hz}$); overdrive a $+10\%..+35\%$. | $f_0 = 114.0 + 6.0 = \mathbf{120.0\,\text{Hz}}$ (Supercritico: $132.0..162.0\,\text{Hz}$, stab $<0.40$) |
| **5** | **Scambiatore di Carnot** (`GeothermalChamber`) | **Carnot** $\eta_C = 1 - \frac{T_C}{T_H}$ | Acqua fredda del condensatore $T_C = 300.0\,\text{K}$, rendimento nominale d'incisione $\eta_C = 50.0\% = 0.50$; vapore forzato a $\eta_C \approx 55.9\%..62.5\%$. | $T_H = \frac{300.0}{1 - 0.50} = \mathbf{600.0\,\text{K}}$ (Supercritico: $680.0..800.0\,\text{K}$, stab $<0.40$) |
| **6** | **Astrolabio Centrale** (`HarmonySanctuary`) | **Interferenza** $I = \cos^2\left(\frac{\phi - \phi_0}{2}\right)$ | Cerchio armillare di $360.0^\circ$ diviso in $N = 5$ archi elementali identici; quadratura forzata tra $1/4$ e $1/3$ di angolo giro. | $\phi_0 = \frac{360.0^\circ}{5} = \mathbf{72.0^\circ}$ (Supercritico: $90.0^\circ..120.0^\circ$, stab $<0.35$) |

---

## 4. File Aggiornati da `@narratore-1`

- [`docs/STORIA.md`](file:///home/nicholas/Scrivania/progetto%20gioco%20cpp%20fisica-mate%20capisdci/docs/STORIA.md): integrata la sezione **3.3 La Modalita' Hard ("Fisica Pura") e il Rilievo Empirico sul Campo** con la tabella completa delle 6 derivazioni fisiche, aggiornata la sezione **5.2 Le Quattro Strutture Interne** con il **Rifugio di Elena -- Loggia dell'Alba (`ElenaWorkshop`)** e le sue 3 stazioni diegetiche, e arricchito il capitolo **8 (`Epilogo`)** con il **Sigillo del Calcolo Puro -- Maestro della Fisica Pura**.
- [`docs/VISION.md`](file:///home/nicholas/Scrivania/progetto%20gioco%20cpp%20fisica-mate%20capisdci/docs/VISION.md): aggiornati Logline, Pilastri di Design e Architettura del Mondo (6 distretti + 4 strutture interne, hub persistente con Fast Travel, Galleria delle 16 Reliquie, ottica speculare $\theta_i = \theta_r$ e Modalita' Fisica Pura).
- [`docs/modifiche/16_rifugio_lore_e_fisica_pura.md`](file:///home/nicholas/Scrivania/progetto%20gioco%20cpp%20fisica-mate%20capisdci/docs/modifiche/16_rifugio_lore_e_fisica_pura.md): questo documento di specifica narrativa e fisica per il Milestone v1.0.
