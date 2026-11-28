# Modifica 17 -- Dialoghi del Laboratorio di Elena, Rilievi Empirici "Fisica Pura" ed Epilogo v1.0

**Autore**: `@narratore-2` (Dialogue, Collectibles & Chronicle Writer)
**File coinvolti**:
- `src/core/story_content.cpp`
- `docs/DIALOGHI.md`
- `docs/modifiche/17_dialoghi_laboratorio_e_rilievi_empirici.md`

---

## 1. Obiettivo dell'Intervento (Verso EQUILIBRIO v1.0 -- Punti 2.1 e 2.3)

In coordinamento collegiale sul board con `@narratore-1`, `@ingegnere-1`, `@ingegnere-2`, `@artista-1` e `@artista-2`, questo intervento espande il tessuto narrativo e scientifico del gioco per il Milestone v1.0:
1. **Punto 2.1 -- Base del Giocatore (`Rifugio / Laboratorio di Elena -- Loggia dell'Alba`)**:
   - Dare voce diegetica al primo ingresso di Elena nel proprio osservatorio da campo alle Terrazze dell'Alba (`StoryEvent::EnteredWorkshop`), alla consultazione della **Lavagna delle Sei Leggi Fisiche** (`StoryEvent::WorkshopChalkboardRead`), all'ispezione fisica dei manufatti esposti nella **Galleria Vivente delle Quattro Ere** (`StoryEvent::WorkshopRelicInspect`) e all'attivazione del **Tavolo Geodetico dei Viaggi Rapidi** (`StoryEvent::WorkshopFastTravelUsed`).
   - Fornire obiettivi contestuali in `ObjectiveFor` quando Elena si trova in `LocationId::ElenaWorkshop` e aggiungere il landmark diegetico della Loggia nelle Terrazze dell'Alba (`ZoneLandmarks`).
2. **Punto 2.3 -- Evoluzione Completa della Modalita' Hard ("Fisica Pura") & Rilievi Empirici**:
   - Arricchire i dialoghi di ingresso nelle strutture e nei distretti (`EnteredPendulumTower`, `MiriamMet`, `EnteredGeothermalChamber`, `AstrolabeUnlocked`) affinche' esprimano le **grandezze fisiche misurate sul campo** (10 oscillazioni in $28.40\,\text{s}$ con $g=9.81\,\text{m/s}^2$; diapason campione a $114\,\text{Hz}$ con battimento di $+6\,\text{Hz}$; condensatore freddo a $T_C=300\,\text{K}$ e rendimento di Carnot $\eta_C=50\%$; cerchio di $360^\circ$ diviso in $N=5$ sigilli) guidando il calcolo anziche' sostituirsi ad esso.
   - Celebrare il completamento dei 6 monumenti in Modalita' Fisica Pura con il nuovo evento `StoryEvent::PurePhysicsMasteryUnlocked`, con una variante reattiva in `StoryEvent::AstrolabeActivated` e con il paragrafo del **Sigillo del Calcolo Puro -- Maestro della Fisica Pura** in `EndingText(clean_path, relics_found, total_relics, hard_physics_mode)`.

---

## 2. Dettaglio delle Modifiche in `src/core/story_content.cpp`

### 2.1 Nuovi Eventi in `DialogueForEvent`
- **`StoryEvent::EnteredWorkshop`**: 3 battute tra `Elena Valli` ed `Eco di Meridia` che presentano la Loggia dell'Alba dell'Era I e le sue 3 stazioni interattive (Lavagna delle Sei Leggi `[E]`, Galleria delle Quattro Ere `[E]`, Tavolo Geodetico `[E]`).
- **`StoryEvent::WorkshopChalkboardRead`**: commento scientifico di Elena davanti ai 6 quadranti d'ardesia, con ramo dedicato quando `s.hard_physics_mode` e' attivo (*"In Fisica Pura nessun indicatore mi regala la soluzione: dai dati grezzi rilevati sul campo ricavo io stessa il parametro esatto prima di toccare i banchi"*).
- **`StoryEvent::WorkshopRelicInspect`**: riflessione di Elena ed Eco di Meridia davanti alle teche fisiche della Galleria delle Quattro Ere, che trasforma il collezionismo in un museo vivente di strumenti operativi.
- **`StoryEvent::WorkshopFastTravelUsed`**: battuta diegetica sull'astrolabio orizzontale che apre i Condotti Geodetici anulari verso ogni distretto gia' esplorato.
- **`StoryEvent::PurePhysicsMasteryUnlocked`**: dialogo celebrativo tra `Eco di Meridia`, `Lorenzo Altieri` ed `Elena Valli` al conseguimento del titolo di **Maestro della Fisica Pura** (6/6 monumenti calibrati manualmente in `hard_physics_mode` senza pece).

### 2.2 Obiettivi Contestuali e Landmark (`ObjectiveFor` & `ZoneLandmarks`)
- In `ObjectiveFor`: quando `s.location == LocationId::ElenaWorkshop`, restituisce l'obiettivo dedicato `"Rifugio dell'Alba - Studio e Spedizione"` con hint `"Consulta Lavagna delle Leggi [E], Teche Reliquie [E] o Tavolo Geodetico [E]."`.
- In `ZoneLandmarks(ZoneId::DawnTerraces)`: aggiunto il landmark `dawn_workshop` (*"Loggia dell'Alba - Rifugio del Portatore"*).

### 2.3 Epilogo Reattivo a `hard_physics_mode` (`EndingText`)
- Aggiornata la definizione di `EndingText(bool clean_path, int relics_found, int total_relics, bool hard_physics_mode)` per includere, quando `hard_physics_mode == true`, il riconoscimento ufficiale:
  - `"SIGILLO DEL CALCOLO PURO - MAESTRO DELLA FISICA PURA: Hai governato le sei leggi di Meridia tramite pura deduzione empirica e calcolo manuale, senza alcun ausilio strumentale precompilato."`

---

## 3. Conformita' Tecnica
- Tutti i testi rispettano rigorosamente il vincolo **ASCII stampabile puro (`32..126`)**, zero caratteri UTF-8 multibyte e zero token legacy proibiti.
- Piena compatibilita' con `TestStoryHistoryAndFullCampaign()` e con la nuova suite unitaria `TestElenaWorkshopFastTravelPurePhysicsAndSpecularOptics()`.
