# Piano di misure al banco

Obiettivo: chiudere i punti aperti del setup prima di disegnare il PCB di collegamento tra ESP32-S3 e HAT.

| Punto aperto | Misura | Strumento |
|---|---|---|
| Pin relè del blocco alimentatore | sezioni 2 e 3 | multimetro |
| Pin P del blocco alimentatore | sezioni 2 e 4 | multimetro + analizzatore logico |
| Microfoni (quale è il sinistro, bilanciamento) | sezione 5 | `diagnostica.yaml` |
| Impedenza della cassa | sezione 5 | multimetro |
| P6 e P7 del TCA9554A | sezione 6 | `diagnostica.yaml` |

Da questi risultati dipendono i componenti del PCB (sezione 7).

## Scheda risultati (da compilare)

Tutte le misure in un'unica tabella, **nell'ordine in cui conviene farle al banco**: prima quelle a rete staccata, poi quelle in rete. Scrivi il valore nella colonna "Valore" e mandami la tabella (o incolla qui solo i numeri, con il numero di riga). Le sezioni indicate spiegano come fare ogni misura.

**A rete STACCATA (multimetro)**

| # | Misura | Tra | Valore | Atteso / note | Sez. |
|---|---|---|---|---|---|
| 1 | Resistenza | GND bassa tensione ↔ L | OL | aperto (OL, > 10 MΩ). **Se no, fermati** | 1 |
| 2 | Resistenza | GND bassa tensione ↔ N | OL | aperto | 1 |
| 3 | Resistenza | 3.3 V ↔ L e 3.3 V ↔ N | OL | aperto | 1 |
| 4 | Resistenza | 5 V ↔ L e 5 V ↔ N | OL | aperto | 1 |
| 5 | Resistenza | RELÈ ↔ GND | 48k | qualche kΩ = ingresso con pull-down o base | 2 |
| 6 | Resistenza | RELÈ ↔ 3.3 V | parte a 50k e si alza fino a 80k | | 2 |
| 7 | Resistenza | RELÈ ↔ 5 V | 15k e continua a scendere | qualche kΩ = pull-up a 5 V (attenzione) | 2 |
| 8 | Prova diodo | + RELÈ, − GND | 1 (OL?)| ≈ 0.6-0.7 V = giunzione di un transistor | 2 |
| 9 | Prova diodo | + GND, − RELÈ | 1 (OL?)| | 2 |
| 10 | Resistenza | P ↔ GND | OL| | 2 |
| 11 | Resistenza | P ↔ 3.3 V | OL| | 2 |
| 12 | Resistenza | P ↔ 5 V | OL| | 2 |
| 13 | Prova diodo | + P, − GND | OL| | 2 |
| 14 | Prova diodo | + GND, − P | OL| | 2 |
| 15 | Resistenza | ai capi della cassa (scollegata) | 4.5 Ω con i puntali → **4 Ω nominali** | 3-3.6 Ω = 4 Ω; 6-7.5 Ω = 8 Ω | 5 |

**In rete (multimetro)**

| # | Misura | Condizione | Valore | Atteso / note | Sez. |
|---|---|---|---|---|---|
| 16 | Tensione RELÈ ↔ GND | pin scollegato dall'ESP | 0| ≈ 0 V va bene; ≈ 5 V = non collegarlo diretto | 3a |
| 17 | Tensione 3.3 V ↔ GND | blocco acceso | 3.3| 3.2-3.4 V | — |
| 18 | Tensione 5 V ↔ GND | blocco acceso | 5| 4.8-5.2 V | — |
| 19 | Corrente nel pin RELÈ (tester in serie al jumper) | relè acceso da HA | CIRCA 5 | < 5 mA diretto; > 12 mA serve un transistor | 3b |
| 20 | Tensione RELÈ ↔ GND | relè acceso, ESP collegato | 3.1 V acceso, 0 V spento | vicina a 3.3 V; se molto più bassa, pin molto carico | 3b |
| 21 | Tensione P ↔ GND | P scollegato dall'ESP, P non premuto | 3V| | 4 |
| 22 | Tensione P ↔ GND | P scollegato dall'ESP, P premuto | 1.7V| un multimetro mostra un valore medio: va bene lo stesso | 4 |

**Analizzatore logico** (prima: righe 1-4 tutte "aperto")

Catture del 2026-12-04 in `catture/`, fatte **senza ESP** (solo blocco e analizzatore), quindi le righe 23-28 valgono per la condizione B. Canali: D0 = P, D1 = ?, D2 = riferimento di rete 50 Hz, D3 = ?, D5 = ?, D4 = 5 V, D6 = 3.3 V, D7 = RELÈ.

A blocco spento D1, D2 e D3 risultano OL verso GND, 3.3 V e 5 V, come P. A blocco acceso D1 è alto, D3 e D5 sono bassi e nessuno dei tre si muove in nessuna delle catture. Tipico dei pin di un microcontrollore: uscite, oppure ingressi con pull-up o pull-down interni che esistono solo da alimentato.

| # | Cattura | Valore | Atteso / note | Sez. |
|---|---|---|---|---|
| 23 | A, ESP collegato: livello a riposo di P | alto (≈ 3 V), fisso | alto o basso | 4 |
| 24 | A: P premuto, livello fisso o impulsi? | impulsi bassi a 50 Hz per tutta la pressione | | 4 |
| 25 | A: periodo degli impulsi | 20.0 ms (50 Hz) | 20 ms = 50 Hz; 10 ms = 100 Hz | 4 |
| 26 | A: durata dell'impulso attivo | basso 8.68 ms, alto tra due impulsi 11.31 ms (max 11.36) | | 4 |
| 27 | A: rimbalzi a inizio e fine pressione (durata) | di solito nessuno; in 1 pressione su 5 una raffica di impulsi da 5-460 µs per ≈ 0.7 ms alla chiusura del contatto (arco a 230 V). Picchi di 1 µs anche su D1, D3 e D6 (3.3 V) alla chiusura e all'apertura del contatto | | 4 |
| 28 | B, senza pull-up: il livello resta definito? | sì: a riposo alto senza pull-up dell'ESP, il blocco pilota la linea | sì = il blocco pilota la linea; no = open-collector | 4 |
| 29 | C, pull-up 10 kΩ: tempo di salita dei fronti | | µs o decine di µs | 4 |
| 30 | D: disturbi su P quando il relè commuta? | nessuno: 0 fronti su P entro ±20 ms dalle commutazioni del comando relè | | 4 |
| 31 | E: la linea si muove all'accensione del blocco? | no: P, RELÈ, D1, D3 e D5 fermi a ogni attacco e stacco della spina. Senza rete D2 si ferma alto e riparte alla prima semionda (pochi impulsi spuri < 1 ms all'innesto della spina). Senza carico, 3.3 V e 5 V restano sopra 1.4 V per tutti i 4.7 s senza rete | | 4 |

**Con `diagnostica.yaml`** (HA, entità "Diag …"; il file è stato tolto a misure finite, resta nella storia del repo, commit 98e657a)

| # | Misura | Valore | Atteso / note | Sez. |
|---|---|---|---|---|
| 32 | Grattando vicino a un microfono, quale canale sale? (indica quale microfono fisico) | sale il **sinistro** (canale 0): +8…+25 dB sul destro per 9 s (15:33:57-34:06). Era il microfono **sinistro**: canale 0 = microfono sinistro (MICL), canale 1 = destro (MICR) | | 5 |
| 33 | Rumore di fondo in silenzio, RMS sinistro (dB) | | | 5 |
| 34 | Rumore di fondo in silenzio, RMS destro (dB) | | differenza > 3 dB = un microfono è più rumoroso | 5 |
| 35 | Voce costante da 1 m, RMS sinistro (dB) | | | 5 |
| 36 | Voce costante da 1 m, RMS destro (dB) | | differenza ≥ 2 dB = da bilanciare | 5 |
| 37 | Modalità migliore per la wake word (Media / Sinistro / Destro) | | | 5 |
| 38 | Diag TCA9554A P6: sempre ON, sempre OFF o cambia (quando?) | sempre basso: collegato a GND sul HAT | | 6 |
| 39 | Diag TCA9554A P7: sempre ON, sempre OFF o cambia (quando?) | sempre basso: collegato a GND sul HAT | | 6 |

Primo log con il firmware a due microfoni (`vimar-logs.txt`, 2026-12-04 15:19-15:26, condizioni non controllate): codec con entrambi gli ingressi, mixer in media, PLL agganciato, nessun errore. Su 918 finestre da 500 ms: RMS sinistro mediana −31.1 dB (minimo −45.0), destro −32.2 dB (minimo −45.1). Il sinistro è più alto di +1.2 dB in mediana (+0.2 / +1.5 dB al 10° / 90° percentile): sotto la soglia di 2 dB, per ora nessun bilanciamento. Cinque clip del codec (15:25:11, 15:26:21, 15:26:29), con picchi a 0 dBFS su entrambi i canali insieme: suoni forti, non attribuibili a un microfono solo.

Secondo log (15:33-15:36): la prova della riga 32, poi due conversazioni. "Alexa" riconosciuta due volte (probabilità 0.95 media, 0.99 massima), trascrizione corretta ("Accendi la luce dello studio."). Sulla voce il sinistro è più alto di +0.4…+1.5 dB, come nel primo log. **Le risposte non si sentono per un problema di HA**: il TTS proxy di HA risponde HTTP 500 all'URL della risposta (`micro_decoder.http_client: HTTP error: 500`) dopo 20 s, e l'assistente chiude allo scadere dei 30 s di `tts_playback_start_timeout`. Il PLL del codec si sgancia mentre microfono e speaker sono fermi (atteso, vedi i commenti di `i2s_audio`) e si riaggancia alla ripartenza.

---

## 1. Sicurezza: prima di tutto

Il blocco alimentatore Vimar ha la **230 V sulla stessa scheda** dei pin a bassa tensione (3.3 V, 5 V, relè, P). La massa dell'analizzatore logico è collegata alla massa del PC tramite USB. Se la bassa tensione del blocco non fosse isolata dalla rete, collegare l'analizzatore (o la porta USB della Super Mini) metterebbe il PC, e chi lo tocca, a potenziale di rete.

1. **Verifica dell'isolamento, a rete STACCATA.** Misura con l'ohmetro la resistenza tra il GND della bassa tensione e il morsetto L, poi tra GND e il morsetto N.
   - Deve risultare **aperto** (OL, o comunque > 10 MΩ).
   - Ripeti tra 3.3 V e L/N, e tra 5 V e L/N.
   - **Se una misura non è aperta: niente analizzatore, niente USB, niente PC collegato mentre il blocco è in rete.** In quel caso ci si ferma e si ragiona sul da farsi.
2. Anche con l'isolamento verificato, per le prime catture usa un **portatile a batteria, scollegato dal caricatore**.
3. Collega le sonde (con i minigrabber) **a rete staccata**, poi dai tensione. Non toccare la scheda mentre è alimentata e non sondare mai il lato 230 V.
4. Programma la Super Mini **via OTA** quando è montata sul blocco. Usa la USB solo con il blocco staccato dalla rete, oppure prima di montarla.

---

## 2. Mappa del connettore del blocco (rete staccata, multimetro)

Identifica i pin che vanno all'ESP: GND, 3.3 V, 5 V, RELÈ, P. Per ogni pin di segnale:

| Misura | RELÈ | P |
|---|---|---|
| Resistenza verso GND | | |
| Resistenza verso 3.3 V | | |
| Resistenza verso 5 V | | |
| Prova diodo (+ sul pin, − su GND) | | |
| Prova diodo (+ su GND, − sul pin) | | |

Come leggerle:

- Qualche kΩ verso GND, e in prova diodo ≈ 0.6-0.7 V in un verso: probabile **base di un transistor** con la sua resistenza, cioè un ingresso attivo alto.
- Qualche kΩ verso 3.3 V o 5 V: c'è un **pull-up** sul blocco.
- Aperto ovunque: pin flottante, per esempio un open-collector di un optoisolatore senza pull-up.

---

## 3. Pin del relè (blocco in rete)

**3a. Tensione a riposo**, con il pin **scollegato dall'ESP**: misura la tensione tra RELÈ e GND.

| Lettura | Significato | Cosa fare |
|---|---|---|
| ≈ 0 V | ingresso con pull-down, attivo alto (come lo usa oggi lo YAML) | diretto, o con una resistenza in serie (vedi 3b) |
| ≈ 3.3 V | pull-up a 3.3 V | verificare la polarità: forse attivo basso |
| ≈ 5 V | pull-up a 5 V | **non collegarlo direttamente all'ESP** (GPIO non tolleranti ai 5 V): serve un transistor sul PCB |

**3b. Corrente assorbita.** Il relè oggi funziona con GPIO1, quindi basta inserire il multimetro in serie al jumper attuale, in modalità mA, e accendere la luce da HA.

| Corrente con relè acceso | Cosa fare |
|---|---|
| < 5 mA | collegamento diretto, con 100-220 Ω in serie come protezione |
| 5-12 mA | accettabile, ma meglio un transistor sul PCB |
| > 12 mA | **transistor obbligatorio**: un GPIO dell'ESP32-S3 non va caricato oltre qualche decina di mA |

Annota anche la tensione sul pin con il relè acceso. Se scende molto sotto 3.3 V, il pin è molto carico.

**3c. Verifica con l'analizzatore (facoltativa).** CH1 sul pin relè: la luce accesa da HA deve corrispondere a un livello alto stabile.

---

## 4. Pin P con l'analizzatore logico

**Impostazioni.** PulseView (sigrok) con il driver `fx2lafw`, 1 MHz di campionamento (abbondante per i 50 Hz), 10-20 s per cattura. GND dell'analizzatore sul GND della bassa tensione. CH0 = P, CH1 = RELÈ.

Le soglie dell'analizzatore sono circa 1.4 V: vanno bene per segnali a 3.3 V. Gli ingressi di questi analizzatori di solito tollerano 5 V, ma verifica il modello.

| Cattura | Condizione | Cosa fare durante la cattura |
|---|---|---|
| A | ESP collegato come oggi (pull-up interno ≈ 45 kΩ) | pressione breve di P, pressione lunga (2-3 s), 5 pressioni rapide |
| B | ESP **scollegato** da P, nessun pull-up | come A: se il livello resta definito, il blocco **pilota attivamente** la linea; se "balla", è open-collector |
| C | ESP scollegato, pull-up esterno 10 kΩ verso 3.3 V | come A: forma d'onda "pulita" con il carico tipico |
| D | come C | accendi e spegni il relè da HA: si vedono disturbi su P quando il relè commuta? |
| E | come C, cattura avviata **prima** di dare tensione al blocco | cosa fa la linea all'accensione: il blocco la usa anche come uscita? |

**Cosa leggere:**

- livello a riposo (alto o basso);
- con P premuto, un livello fisso o degli impulsi:
  - impulsi ogni **20 ms**: raddrizzamento a semionda (50 Hz);
  - impulsi ogni **10 ms**: onda intera (100 Hz);
- durata dell'impulso attivo e dell'intervallo tra due impulsi;
- fronti lenti (decine di µs o più): tipici di un optoisolatore con pull-up debole;
- rimbalzi all'inizio e alla fine della pressione.

**Decisione:**

- **Livello fisso:** basta un ingresso normale, con 1 kΩ in serie per protezione. La lettura periodica attuale e i filtri si possono semplificare.
- **Impulsi:** filtro RC sul PCB. Con pull-up R e condensatore C: τ = R·C ≥ 2-3 volte l'intervallo più lungo tra due impulsi. Per esempio, con intervalli di 20 ms: 47 kΩ × 1 µF = 47 ms. Il valore esatto si sceglie dalla cattura. Facoltativo uno Schmitt trigger (74LVC1G17) se i fronti risultano troppo lenti.
- **La linea si muove anche da sola** (catture D ed E): va capito prima di decidere. Mandami le catture.

Le catture si salvano in formato `.sr`; mandamele, o anche solo screenshot con i tempi misurati.

---

## 5. Microfoni e cassa

**Cassa.** Scollegala dal HAT e misura la resistenza ai suoi capi. Spesso il valore è anche stampato sul magnete.

| Lettura | Impedenza |
|---|---|
| ≈ 3-3.6 Ω | 4 Ω |
| ≈ 6-7.5 Ω | 8 Ω |

**Microfoni**, con `diagnostica.yaml`:

1. In `vimar-zombified.yaml` aggiungi:
   ```yaml
   packages:
     diagnostica: !include diagnostica.yaml
   ```
   e aggiorna via OTA. In HA compaiono le entità "Diag …" nella sezione diagnostica.
2. **Quale è il sinistro:** in silenzio, gratta leggermente vicino al foro di **un** microfono. Sale "Diag mic sinistro" o "Diag mic destro"?
3. **Rumore di fondo:** in silenzio, annota l'RMS dei due canali. Se uno è molto più alto (più di 3 dB), quel microfono è più rumoroso o ha un problema.
4. **Bilanciamento:** parla da circa 1 m, davanti al Vimar, con voce costante (oppure fai suonare un rumore costante dal telefono). Se un canale è più alto dell'altro di 2 dB o più, abbassalo con "Diag livello mic …" fino a pareggiarli.
5. **Prova d'ascolto:** con "Diag modalità microfoni" su Sinistro, Destro e Media, prova la wake word da varie distanze e posizioni. Media dovrebbe essere la migliore, o almeno pari.
6. Riporta i livelli trovati in `mic_left_level` / `mic_right_level` dello YAML e togli il pacchetto.

Preamplificatore, PGA e AGC sono in comune, quindi il confronto tra i due canali resta valido anche con l'AGC attivo.

---

## 6. P6 e P7 del TCA9554A

Con `diagnostica.yaml` attivo, guarda "Diag TCA9554A P6" e "P7". I pin sono letti come ingressi, con il pull-up interno da 100 kΩ.

- **Sempre ON** (alto): libero, oppure tirato alto sul HAT. Probabilmente non usato.
- **Sempre OFF** (basso): qualcosa lo tiene basso. È collegato: va capito a cosa.
- **Cambia** (premendo qualcosa, inserendo qualcosa, accendendo l'audio…): è un segnale. Annota quando cambia.

---

## 7. Cosa prevedere comunque sul PCB

Il PCB si può disegnare già ora, con piazzole che lasciano aperte le opzioni non ancora decise.

**Alimentazione**
- 3.3 V del blocco → 3V3 della Super Mini e 3.3 V del HAT: una sola linea a 3.3 V per tutti, così nessun chip è alimentato attraverso i pin di I/O di un altro.
- Solo condensatori ceramici (MLCC X5R/X7R), niente elettrolitici:
  - vicino al connettore del HAT (picchi fino a ≈ 0.8 A del PAM8304 su 4 Ω): 3 × 22 µF 10 V in 1206 + 100 nF;
  - vicino all'ESP: 22 µF 10 V + 100 nF (la Super Mini ha già i suoi);
  - tensione nominale 10 V e case 1206: a 3.3 V un 22 µF 6.3 V in 0805 può perdere metà della capacità per l'effetto DC bias.
- 5 V portato a una piazzola, anche se per ora non serve.
- Il blocco alimentava il SoC originale con Wi-Fi, molto più esigente dell'ESP32-S3: la corrente non dovrebbe mancare.

**I²C**
- Piazzole per pull-up 2.2-4.7 kΩ verso 3.3 V, da montare solo se la misura dice che mancano.

**I²S**
- 33 Ω in serie su MCLK, BCLK, LRCLK e SDIN, vicino all'ESP.
- Piste corte con piano di massa continuo sotto.

**IRQ e INT**
- Piazzole per 10 kΩ verso 3.3 V.

**SD-PAM**
- 100 kΩ verso GND.

**LED_ENABLE**
- 10 kΩ verso 3.3 V.

**P** (deciso dalle misure del 2026-12-04: impulsi bassi di 8.7 ms ogni 20 ms, linea pilotata dal blocco)
- Rilevatore di impulsi mancanti: P ─[1 kΩ]─|◄─ nodo (diodo Schottky BAT54, catodo verso P); nodo ─[100 kΩ]─ 3.3 V; nodo ─[470 nF]─ GND; nodo → GPIO7.
- Il nodo resta basso per tutta la pressione (nei 11.3 ms alti tra due impulsi sale solo a ≈ 0.7 V), torna alto ≈ 65 ms dopo il rilascio, e ignora i picchi di pochi µs dell'arco del contatto.
- Piazzola facoltativa per uno Schmitt trigger 74LVC1G17 tra nodo e GPIO7 (ponticello per escluderlo).

**Riferimento di rete (D2 del blocco)** (facoltativo)
- Onda quadra a 50 Hz in fase con P: 1 kΩ in serie verso un GPIO libero (per esempio GPIO6), per commutare il relè in sincronia con la rete se un giorno servisse.

**Relè** (deciso: ingresso con pull-down da 47 kΩ, ≈ 5 mA a 3.3 V, nessun pull-up a 5 V)
- Collegamento diretto a GPIO1 con piazzola per 0-100 Ω in serie. Nessun transistor.

**Strip per l'analizzatore**
- GND, P, RELÈ, SDA, SCL, LRCLK, IRQ, INT: le prossime misure diventano banali.

**Antenna**
- Nessun rame (né piste né piano di massa) sotto e davanti all'antenna ceramica della Super Mini: il segnale è già debole (circa −72 dBm).
- Tenere I²S e relè lontani dall'antenna.
