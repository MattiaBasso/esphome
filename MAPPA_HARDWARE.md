# Mappa hardware: circuiti integrati e collegamenti

Ricavata da `vimar-zombified.yaml`, `README.md`, dai driver in `components/`, dai datasheet dei componenti e dalle conferme sul campo.

Legenda delle fonti:

- **[Y]** scritto nello YAML o nel codice;
- **[C]** confermato sul campo;
- **[D]** dal datasheet (schema applicativo tipico o tabelle);
- **[I]** inferito, da verificare sulla scheda.

Datasheet consultati, tutti in `datasheest/`: MAX9860 (Maxim), PAM8304 (Diodes DS36611 Rev. 5-2, 2023), IS31FL3218 (Lumissil Rev. G, 2024) e TCA9554A (TI Rev. E, 2015).

---

## 1. Mappa concettuale: ESP32-S3 ↔ circuiti integrati

```mermaid
flowchart LR
  subgraph MCU["ESP32-S3FH4R2 · Super Mini · I/O 3.3 V"]
    direction TB
    CORE["Xtensa LX7 dual-core<br/>Wi-Fi + BLE"]
    FLASH["Flash 4 MB"]
    PSRAM["PSRAM 2 MB quad"]
    I2C["I²C master 400 kHz"]
    I2S["I²S master full-duplex<br/>16 kHz / 16 bit"]
    GPIO["GPIO"]
    CORE --- FLASH & PSRAM & I2C & I2S & GPIO
  end

  subgraph HAT["HAT audio/UI originale del Vimar"]
    CODEC["MAX9860<br/>codec mono 16 bit<br/>I²C 0x10 · slave I²S"]
    LEDDRV["IS31FL3218<br/>driver LED 18 canali<br/>I²C 0x54 (solo scrittura)"]
    IOX["TCA9554A<br/>I/O expander 8 bit<br/>I²C 0x38 (A2=A1=A0=L)"]
    AMP["PAM8304<br/>classe D mono 3 W"]
  end

  subgraph FIELD["Lato impianto"]
    RELDRV["Pin relè del blocco alimentatore Vimar<br/>(stadio interno da misurare)"]
    PBLK["Pin P del blocco alimentatore Vimar<br/>isolato dalla 230 V"]
  end

  I2C <-->|"SDA GPIO4 / SCL GPIO5"| CODEC
  I2C <-->|"stesso bus"| LEDDRV
  I2C <-->|"stesso bus"| IOX
  I2S -->|"MCLK GPIO8 · BCLK GPIO9 · LRCLK GPIO11"| CODEC
  I2S -->|"DOUT GPIO12 → SDIN"| CODEC
  CODEC -->|"SDOUT → DIN GPIO10"| I2S
  CODEC -.->|"IRQ → GPIO13"| GPIO
  IOX -.->|"INT → GPIO2"| GPIO
  GPIO -->|"GPIO3 → /SD"| AMP
  GPIO -->|"GPIO1"| RELDRV
  PBLK -->|"GPIO7"| GPIO

  classDef ic fill:#1f6feb,stroke:#0b3d91,color:#fff
  classDef mcu fill:#2da44e,stroke:#116329,color:#fff
  classDef ext fill:#bf8700,stroke:#7d4e00,color:#fff
  class CODEC,LEDDRV,IOX,AMP ic
  class CORE,FLASH,PSRAM,I2C,I2S,GPIO mcu
  class RELDRV,PBLK ext
```

## 2. Collegamenti tra i componenti (schemi applicativi tipici)

```mermaid
flowchart LR
  %% Catena audio
  MIC(["Microfono 1 analogico [C]"])
  MIC2(["Microfono 2 analogico [C]"])
  CODEC["MAX9860"]
  AMP["PAM8304"]
  SPK(["Altoparlante 4 Ω"])

  MIC -->|"MICBIAS (pin 1, 1.55 V) → R 470 Ω-2.2 kΩ [D]<br/>accoppiamento AC → MICLP (23) / MICLN (22): ADC sinistro"| CODEC
  MIC2 -->|"MICBIAS condiviso → propria R [I]<br/>accoppiamento AC → MICRP (21) / MICRN (20): ADC destro"| CODEC
  CODEC -->|"OUTP (7) / OUTN (8): uscita BTL differenziale, 1 Vrms fondo scala [D][C]"| CIN["2 × Ci ≈ 0.1 µF [D]"]
  CIN -->|"IN+ (pin 5) / IN− (pin 4)"| AMP
  AMP -->|"OUT+ (1) / OUT− (8) BTL, senza filtro [D]<br/>eventuale ferrite + 200 pF per EMI [D]"| SPK

  %% UI
  LEDDRV["IS31FL3218"]
  RING(["Anello 4 LED RGB"])
  KEYLED(["2 LED RGB tasti relè"])
  VLED["Alimentazione anodi LED"]
  VLED -->|"anodi"| RING & KEYLED
  RING -->|"catodi → OUT7-18 (sink a corrente costante)"| LEDDRV
  KEYLED -->|"catodi → OUT1-6"| LEDDRV
  REXT["R_EXT (pin 2) → GND<br/>3.3 kΩ ≈ 23 mA, min 2 kΩ = 38 mA [D]"] --- LEDDRV
  SDB["SDB (pin 24): pull-up sul HAT [I]<br/>non collegato all'ESP [Y]"] --- LEDDRV

  IOX["TCA9554A"]
  KEYS(["6 tasti verso GND"])
  KEYS -->|"P0-P5 (pin 4,5,6,7,9,10)<br/>pull-up interni 100 kΩ [D]"| IOX
  ADDR["A0/A1/A2 (pin 1-3) a GND → 0x38 [D]"] --- IOX
```

### MAX9860 → PAM8304 [C]

- L'uscita del MAX9860 è un amplificatore per cuffia **a ponte (BTL), differenziale**, su **OUTP** (pin 7) e **OUTN** (pin 8): 30 mW, 1 Vrms a fondo scala [D].
- Il PAM8304 ha un **ingresso differenziale** (IN+, IN−), quindi il collegamento naturale è OUTP → IN+ e OUTN → IN−. Nello schema tipico ci sono due condensatori di accoppiamento da 0.1 µF in serie [D].
- I condensatori sono **obbligatori**: le uscite del MAX9860 stanno a un livello continuo vicino a metà di AVDD (1.8 V), mentre il PAM8304 polarizza i suoi ingressi a metà della sua VDD.
- Con Ri ≈ 150 kΩ e Ci = 0.1 µF il taglio passa-alto è ≈ 10 Hz, ben sotto la banda vocale [D].
- Il guadagno del PAM8304 è fisso: 300 kΩ/Rin, 18 dB (×8) nelle condizioni di prova [D]. **1 Vrms × 8 = 8 Vrms**, molto oltre quanto un'uscita BTL a 5 V può dare (≈ 3.5 Vrms): a volume pieno il codec manda l'amplificatore in saturazione. Con `volume_max: 0.8` (−10 dB sul codec) si arriva a ≈ 2.5 Vrms, cioè ≈ 0.8 W su 8 Ω. Questo spiega perché a 1.0 era "troppo forte" [Y].
- **/SD** (pin 6) è attivo basso, con VIH min 1.4 V e VIL max 0.4 V [D]: si pilota direttamente dai 3.3 V di GPIO3. Il datasheet non indica una resistenza interna di pull-up o pull-down. Durante il boot dell'ESP lo stato dell'amplificatore dipende quindi dalla resistenza (se c'è) sul HAT.
- **Anti-pop** [D]: all'accensione il PAM8304 resta muto finché la tensione di riferimento non arriva a VDD/2. Per uno spegnimento senza "toc" va messo in shutdown prima di togliere il segnale o l'alimentazione. È proprio la sequenza di `audio_out_open` / `audio_out_close`: DAC in mute, poi /SD; i 150 ms coprono la rampa di accensione.
- Alimentazione: 2.8-6 V; UVLO a 2.5 V [D]. Probabilmente è collegato alla **5 V**, la stessa del relè [I]. Disaccoppiamento consigliato: 1 µF ceramico vicino a VDD più 10 µF [D].

### Microfono → MAX9860 [C]

- I microfoni sono **due** [C]. Verificato il 2026-12-04 grattando il microfono sinistro: il canale 0 (MICL) sale di 8-25 dB più del canale 1, quindi canale 0 = microfono **sinistro**, canale 1 = **destro** [C]. Il MAX9860 ha due ingressi differenziali con due ADC: sinistro su **MICLP/MICLN** (pin 23/22), destro su **MICRP/MICRN** (pin 21/20) [D].
- Fino alla versione precedente il firmware usava **solo il sinistro**: con `ST = 0` il codec non trasmette il canale destro nemmeno se l'ADC destro è acceso [D]. Ora li usa entrambi (vedi sotto).
- **MICBIAS** (pin 1) dà 1.55 V ed è **unico** per entrambi i microfoni. Ogni microfono ha una propria resistenza esterna fra 470 Ω e 2.2 kΩ; il condensatore da 1 µF va verso **MICGND** (pin 24) [D].
- Uso tipico secondo il datasheet: microfono sinistro per la voce, destro per il rumore di fondo [D].
- Collegamento [D]:
  - con un microfono **differenziale**, MICLP va al lato alto e MICLN al lato basso, entrambi accoppiati in alternata;
  - con un microfono **single-ended**, MICLP riceve il segnale tramite un condensatore e MICLN va a massa tramite un condensatore.
- Catena del segnale [D]: preamplificatore (0/20/30 dB), poi PGA (0-20 dB a passi di 1 dB, con passaggio per lo zero), poi AGC. Il preamplificatore a 30 dB satura [Y]: è coerente con un microfono a sensibilità alta, oppure con un preamplificatore già presente prima del codec.
- I guadagni del preamplificatore e della PGA (registro 0x0C) sono **comuni** ai due microfoni. Per bilanciarli c'è solo il livello digitale dell'ADC, separato per canale: ADCLL/ADCRL nel registro 0x0A, da −12 a +3 dB [D].

### Gestione dei due microfoni (implementata)

Il codec **non somma** i due microfoni in un unico canale di registrazione: `ST = 1` somma solo la riproduzione. Per questo il lavoro è diviso in due.

**Nel codec**, driver `max9860` con `microphone_inputs: both`:

| Registro | Prima (`left`) | Con `both` | Effetto [D] |
|---|---|---|---|
| 0x10 PWR | ADCLEN | ADCLEN + **ADCREN** | accende l'ADC destro |
| 0x07 IFACE_2 | ADLY | ADLY + **ST** | SDOUT trasmette sinistro e destro; in riproduzione il DAC riceve (L + R) / 2 |
| 0x0E AGC | AGCSRC = 0 | **AGCSRC = 1** | l'AGC regola la PGA comune sulla somma dei due ADC |
| 0x0A ADC level | 0 dB | `mic_left_level` / `mic_right_level` | bilanciamento digitale per canale, da +3 a −12 dB |

**Nell'ESP**:

- `i2s_mics` legge lo stereo.
- `mic_mixer` (componente nuovo) ne fa un canale mono: media, solo sinistro o solo destro, modificabile a runtime con `mic_mix_select`.
- Wake word, assistente e mute usano `mic`.

**Una sola cassa.** Lo speaker I²S resta `mono`. ESPHome lo configura come mono con entrambi gli slot, e sull'ESP32-S3 l'ESP-IDF trasmette lo stesso campione in tutti e due (`tx_chan_equal`; verificato nel sorgente di ESP-IDF 5.5.6, `i2s_hal_std_set_tx_slot`). Quindi (L + R) / 2 = L e il volume non cambia. Il full-duplex di ESPHome non chiede lo stesso `channel` a microfono e speaker: questo è verificato con la validazione di ESPHome 2026.11.0.

**Limite.** ESPHome non ha beamforming, cancellazione dell'eco o riduzione del rumore a più microfoni (esistono nell'AFE di ESP-SR, fuori da ESPHome). La media dà un fascio fisso verso chi sta davanti al Vimar: la voce resta allo stesso livello, il rumore non correlato scende fino a 3 dB.

### MAX9860: alimentazioni e interfacce [D]

- Contenitore TQFN-24 4×4 mm. Pin: 1 MICBIAS, 2 REG, 3 PREG, 4 REF, 5 AGND, 6 AVDD, 7 OUTP, 8 OUTN, 9 SDA, 10 SCL, 11 DVDDIO, 12 DGND, 13 DVDD, 14 MCLK, 15 SDOUT, 16 SDIN, 17 LRCLK, 18 BCLK, 19 IRQ, 20 MICRN, 21 MICRP, 22 MICLN, 23 MICLP, 24 MICGND, più il pad esposto da collegare ad AGND.
- **AVDD e DVDD: da 1.7 a 1.9 V** (massimo assoluto 2 V). Sul HAT serve quindi un regolatore a 1.8 V.
- **DVDDIO: da 1.7 a 3.6 V**. Fissa i livelli della porta I²S: ingressi con VIH = 0.7 × DVDDIO, SDOUT in uscita a DVDDIO − 0.4 V.
  - Con DVDDIO a 1.8 V, l'ESP32-S3 non leggerebbe SDOUT (gli serve circa 2.5 V) e i suoi clock a 3.3 V supererebbero il massimo assoluto di BCLK, LRCLK, MCLK e SDIN (DVDDIO + 0.3 V).
  - Visto che il microfono funziona, **sul HAT DVDDIO è a 3.3 V** [I, quasi certo].
- **SDA, SCL e IRQ: massimo assoluto 3.6 V** [D]. Il bus I²C è condiviso con IS31FL3218 e TCA9554A, quindi **tutte le resistenze di pull-up del bus devono andare a 3.3 V**: con 5 V il MAX9860 si danneggerebbe.
- SDA e SCL hanno soglie riferite a DVDD (VIH = 0.7 × 1.8 V ≈ 1.26 V): sono compatibili con il bus a 3.3 V.
- **IRQ** (pin 19) è open-drain, attivo basso. Lo schema tipico mette un pull-up da 10 kΩ verso DVDDIO; il pull-up interno dell'ESP (circa 45 kΩ) basta solo come rinforzo.
- **Indirizzo I²C**: 0x20 in scrittura e 0x21 in lettura in forma a 8 bit, cioè **0x10 a 7 bit**, fisso.
- **MCLK**: da 10 a 60 MHz, con soglia alta di 1.4 V. Per questo serve `mclk_multiple` 768: 12.288 MHz a 16 kHz.
- Disaccoppiamento tipico: REG 1 µF (0.8 V), PREG 1 µF (1.6 V), REF 2.2 µF (1.23 V), AVDD 10 µF + 0.1 µF, DVDD e DVDDIO 1 µF.

### IS31FL3218 [D]

- Le uscite **OUT1-18 assorbono corrente**: i LED hanno l'anodo sull'alimentazione e il catodo sul pin OUTx.
- Limite assoluto sulle OUT: VCC + 0.3 V. Gli anodi dei LED devono quindi stare a una tensione ≤ VCC del chip; per i LED blu (Vf ≈ 3 V) serve probabilmente VCC = 5 V [I].
- La corrente massima di ogni canale si imposta con R_EXT: 23 mA con 3.3 kΩ, 38 mA con 2 kΩ (minimo consigliato).
- **SDB** (pin 24) va basso per lo shutdown; nello schema tipico ha una resistenza da 100 kΩ. Lo YAML non lo usa: sul HAT è tenuto alto [I].
- **L'interfaccia I²C è solo in scrittura**: il chip non si può rileggere. L'unica verifica di presenza possibile è l'ACK.
- Indirizzo 8 bit `1010 1000`, cioè 0x54 a 7 bit. Ingressi logici con VIH 1.4 V: compatibili con 3.3 V anche se VCC = 5 V.

### TCA9554A [D]

- Contenitore a 16 pin: A0-A2 sui pin 1-3, P0-P3 sui pin 4-7, GND sul pin 8, P4-P7 sui pin 9-12, INT sul pin 13, SCL sul 14, SDA sul 15, VCC sul 16. VCC va da 1.65 a 5.5 V.
- Ogni porta P ha un **pull-up interno da 100 kΩ**. I tasti chiudono quindi verso GND, ed è per questo che nello YAML sono `inverted: true`.
- **INT** è open-drain e richiede una resistenza di pull-up. Si attiva su ogni fronte di un ingresso e si azzera **leggendo l'Input Port**, oppure quando il pin torna allo stato precedente.
- P6 e P7 sono liberi. Si possono usare anche come **uscite push-pull** (con stato mantenuto), per esempio per comandare qualcosa sul HAT senza consumare GPIO dell'ESP.

## 3. Alimentazione [C]

Tutto è alimentato dal **blocco alimentatore originale Vimar**: alimentatore da rete più relè più ingresso P. Il blocco fornisce **3.3 V** e **5 V**.

- **Linea unica a 3.3 V.** La Super Mini prende i 3.3 V del blocco sul pin 3V3, e il HAT i 3.3 V dallo stesso blocco. ESP e HAT stanno quindi sulla stessa linea e si accendono insieme: nessun chip viene alimentato attraverso i pin di I/O di un altro.
- **Masse in comune** (GND del blocco, ESP, HAT), dopo aver verificato che la bassa tensione del blocco sia isolata dalla rete: vedi `PIANO_MISURE.md`, sezione 1.
- **HAT**: entra solo la 3.3 V. Le alimentazioni interne (1.8 V del MAX9860, linea del PAM8304 e dell'IS31FL3218) sono generate sul HAT e non sono state ricostruite. Visto che con i jumper tutto funziona, si considerano corrette.
- **5 V**: disponibile ma per ora non usata. Conviene portarla a una piazzola del PCB.
- Il blocco alimentava il SoC originale con Wi-Fi: la corrente per l'ESP32-S3 non dovrebbe mancare.
- **Vincolo che resta in ogni caso** [D]: i pull-up di SDA, SCL, INT e IRQ devono andare a 3.3 V, al massimo 3.6 V per il MAX9860.


## 4. Relè [C]

- Il relè e il suo stadio di pilotaggio sono sul **blocco alimentatore Vimar** e commutano la 230 V.
- Il pin di comando è un **ingresso attivo alto** con **pull-down da 47 kΩ**: 0 V a riposo, nessun pull-up a 5 V, circa 5 mA a 3.3 V (misure del 2026-12-04).
- **Collegamento diretto a GPIO1**, nessun transistor. Il pull-down tiene il relè spento durante boot e OTA.


## 5. Ingresso P e riferimento di rete: misurati [C]

Misure con l'analizzatore logico, solo blocco e analizzatore (2026-12-04, `catture/`, dettagli in `PIANO_MISURE.md`).

- **P è un'uscita del blocco**, pilotata attivamente. A riposo è alta (≈ 3 V) anche senza pull-up.
- **Con il pulsante premuto** la linea fa impulsi bassi a **50 Hz**: basso 8.7 ms, alto 11.3 ms.
- Alla chiusura del contatto può comparire una raffica di impulsi da qualche µs per ≈ 0.7 ms (arco a 230 V). Per il resto i fronti sono puliti.
- È questo che mandava in aliasing la lettura periodica, e che con gli interrupt generava le raffiche viste il 2026-11-23.
- **Un altro pin del blocco** (D2 nelle catture) dà un'**onda quadra a 50 Hz continua**, in fase con P (fronti di discesa a +0.24 ms): è il **riferimento della fase di rete**, cioè il rilevatore di passaggio per lo zero.
- Le commutazioni del relè **non disturbano P**.
- **Il blocco non commuta il relè da solo quando si preme P** (provato senza ESP; il relè scatta solo con il comando su RELÈ). P è solo un segnale: la logica "ogni pressione di P inverte il relè" sta nell'ESP, come nello YAML.
- All'attacco e allo stacco della rete P e RELÈ non si muovono. Senza rete D2 resta alto: l'ESP potrebbe riconoscere la mancanza di rete dall'assenza di fronti per più di 20 ms.
- **Soluzione adottata per il PCB**: rilevatore di impulsi mancanti (1 kΩ + BAT54 + 100 kΩ + 470 nF, Schmitt trigger facoltativo). GPIO7 vede un livello pulito, basso per tutta la pressione. Poi nello YAML si torna agli interrupt, senza i filtri da 50 e 60 ms.

## 6. Pin dell'ESP32-S3

| GPIO | Segnale | Verso | Collegato a | Note |
|---|---|---|---|---|
| 1 | Relè | out | stadio relè a 5 V (attivo alto) | |
| 2 | INT TCA9554A | in, pull-up | TCA9554A pin 13 | open-drain |
| 3 | /SD PAM8304 | out | PAM8304 pin 6 | **pin di strapping** dell'ESP32-S3 (scelta della sorgente JTAG): innocuo con gli eFuse di default |
| 4 | SDA | bidir. | MAX9860, IS31FL3218 (pin 5), TCA9554A (pin 15) | pull-up a 3.3 V |
| 5 | SCL | out | MAX9860, IS31FL3218 (pin 6), TCA9554A (pin 14) | pull-up a 3.3 V |
| 7 | Ingresso P | in, pull-up | interfaccia isolata dal blocco | vedi sezione 5 |
| 8 | MCLK 12.288 MHz | out | MAX9860 | pilotaggio 5 mA |
| 9 | BCLK | out | MAX9860 | pilotaggio 5 mA |
| 10 | DIN | in | MAX9860 SDOUT | |
| 11 | LRCLK | out | MAX9860 | filo riparato; pilotaggio 5 mA |
| 12 | DOUT | out | MAX9860 SDIN | pilotaggio 5 mA |
| 13 | IRQ MAX9860 | in, pull-up | MAX9860 IRQ | open-drain |

## 7. Collegamento del connettore del HAT all'ESP32-S3

Pin del connettore del HAT: SCL-PCA, SDA-PCA, SCL-MAX, SDA-MAX, 3.3V, GND ×6, LED_ENABLE, MCLK, BCLK, SDIN, LRCLK, SDOUT, IRQ, INTERRUPT-PCA, SD-PAM.

Tutti i segnali sono nello stesso dominio a 3.3 V, quindi **non servono traslatori di livello né diodi**. Sul connettore non ci sono carichi induttivi: l'unico, la bobina del relè, ha il suo diodo di ricircolo sullo stadio del relè. Servono solo alcune resistenze, a seconda di cosa c'è già sul HAT, e il disaccoppiamento dell'alimentazione.

### 7.1 Prima misura: cosa c'è già sul HAT

Con il HAT **scollegato dall'ESP e non alimentato**, misurare con l'ohmetro la resistenza di ogni pin verso il pin **3.3V** e verso **GND**:

| Pin | Valore atteso se il HAT ha già la resistenza | Se manca |
|---|---|---|
| SDA-MAX, SCL-MAX, SDA-PCA, SCL-PCA | 2-10 kΩ verso 3.3V (pull-up) | aggiungere i pull-up (7.3) |
| IRQ | ≈ 10 kΩ verso 3.3V (schema MAX9860) | aggiungere 10 kΩ |
| INTERRUPT-PCA | ≈ 10 kΩ verso 3.3V (schema TCA9554A) | aggiungere 10 kΩ |
| LED_ENABLE | ≈ 100 kΩ verso GND (schema IS31FL3218) | non serve: va a 3.3 V tramite 10 kΩ (vedi 7.2) |
| SD-PAM | qualche decina o centinaio di kΩ verso GND o verso 3.3V | aggiungere 100 kΩ verso GND |

Una misura "aperta" (MΩ) significa che sul HAT non c'è nessuna resistenza. Le resistenze sotto vanno aggiunte **solo se mancano**: se il HAT le ha già, se ne mettono di nuove in parallelo e il valore effettivo scende.

### 7.2 Tabella dei collegamenti

| Pin del HAT | GPIO | Componenti da aggiungere | Motivo e fonte |
|---|---|---|---|
| **SDA-MAX + SDA-PCA** | 4 | unirli; **un** pull-up 2.2-4.7 kΩ verso 3.3 V se il HAT non li ha | Lo schema IS31FL3218 usa 4.7 kΩ. Calcolo per 400 kHz più sotto. |
| **SCL-MAX + SCL-PCA** | 5 | come sopra | |
| **3.3V** | 3V3 | 100 nF ceramico + 47-100 µF vicino al connettore | Picchi di corrente del PAM8304 e dei LED. Il PAM8304 vuole 1 µF + ≥ 10 µF vicino a VDD [D], probabilmente già sul HAT. Il condensatore grande copre la caduta lungo i fili. |
| **GND ×6** | GND | tutti e sei collegati | Un filo di massa accanto a ogni clock (vedi 7.4). |
| **MCLK** | 8 | resistenza in serie da 22-33 Ω, lato ESP | Clock a 12.288 MHz: è la linea che disturba di più il Wi-Fi. |
| **BCLK** | 9 | 22-33 Ω in serie, lato ESP | |
| **LRCLK** | 11 | 22-33 Ω in serie, lato ESP | |
| **SDIN** (ESP → codec) | 12 | 22-33 Ω in serie, lato ESP | |
| **SDOUT** (codec → ESP) | 10 | diretto (al massimo 33 Ω) | La sorgente è sul HAT: una resistenza lato ESP serve poco. |
| **IRQ** | 13 | 10 kΩ verso 3.3 V se manca | Open-drain; il datasheet MAX9860 chiede 10 kΩ verso DVDDIO [D]. |
| **INTERRUPT-PCA** | 2 | 10 kΩ verso 3.3 V se manca | Open-drain; lo schema TCA9554A usa 10 kΩ [D]. |
| **SD-PAM** | 3 | **100 kΩ verso GND** | /SD attivo basso, senza pull interno [D]: con la resistenza l'amplificatore resta spento durante boot, reset e OTA (niente rumore o "toc"). GPIO3 è un pin di strapping ma con gli eFuse di default viene ignorato: la resistenza verso GND è innocua. |
| **LED_ENABLE** (SDB dell'IS31FL3218) | — | **a 3.3 V tramite 10 kΩ** (scelta adottata) | SDB alto = chip attivo (VIH 1.4 V) [D]. All'accensione il chip è comunque in spegnimento software (SSD = 0) con PWM e LED control a zero [D], quindi i LED restano spenti finché il driver non scrive la configurazione: lo spegnimento hardware non serve. La resistenza da 10 kΩ invece del filo diretto prevale su un eventuale pull-down da 100 kΩ sul HAT (≈ 3.0 V) e limita la corrente se l'IS31FL3218 fosse alimentato da un'altra linea non ancora accesa (SDB max = VCC + 0.3 V). Nello YAML non serve `enable_pin`. |

### 7.3 Pull-up I²C: valore

- Un solo bus (MAX e PCA uniti) va bene: gli indirizzi 0x10, 0x38 e 0x54 non si sovrappongono.
- A 400 kHz il tempo di salita deve essere ≤ 300 ns. Con t_r ≈ 0.85 · R · C:
  - con **C ≈ 100 pF** (fili di 10-15 cm più tre chip) serve R ≤ 3.5 kΩ, quindi **2.2-3.3 kΩ**;
  - con fili molto corti (≈ 50 pF) va bene anche **4.7 kΩ**.
- Valore minimo: (3.3 − 0.4) V / 3 mA ≈ 1 kΩ.
- I pull-up interni dell'ESP32 (≈ 45 kΩ) darebbero t_r ≈ 4 µs, troppo lento per 400 kHz. Se adesso funziona con i soli jumper, è quasi certo che **il HAT ha già i suoi pull-up**: la misura 7.1 lo conferma.
- Se il HAT ha già pull-up su entrambi i bus, unendoli si ottengono due resistenze in parallelo (per esempio 4.7 ∥ 4.7 = 2.35 kΩ). Va bene così.
- Per sapere quali chip stanno su ciascun bus: collegare solo SDA-PCA e SCL-PCA, con `scan: true` in `i2c:`, e leggere nel log gli indirizzi trovati.

### 7.4 Cablaggio

- Fili il più corti possibile.
- Ogni clock I²S (MCLK, BCLK, LRCLK) deve correre accanto a un filo di **GND**, meglio se attorcigliato; a questo servono i 6 GND.
- Con le resistenze in serie si può probabilmente lasciare il pilotaggio a 5 mA (`i2s_drive_select`) o provare 10 mA se compaiono errori di bit.
- Le resistenze in serie sui clock non vengono da questi datasheet, che non le prescrivono: sono la pratica comune per smorzare le oscillazioni sui fronti e le emissioni. Qui servono contro il disturbo al Wi-Fi misurato nelle prove (fino al 48% di ping persi).

### 7.5 Schema riassuntivo

```
 HAT                                   ESP32-S3
 SDA-MAX ──┬────────────────────────── GPIO4
 SDA-PCA ──┘   [2.2-4.7k → 3V3 se mancano]
 SCL-MAX ──┬────────────────────────── GPIO5
 SCL-PCA ──┘   [2.2-4.7k → 3V3 se mancano]
 MCLK    ──────────────[33Ω]────────── GPIO8
 BCLK    ──────────────[33Ω]────────── GPIO9
 LRCLK   ──────────────[33Ω]────────── GPIO11
 SDIN    ──────────────[33Ω]────────── GPIO12
 SDOUT   ───────────────────────────── GPIO10
 IRQ     ───────────────────────────── GPIO13   [10k → 3V3 se manca]
 INT-PCA ───────────────────────────── GPIO2    [10k → 3V3 se manca]
 SD-PAM  ──┬────────────────────────── GPIO3
           └─[100k]─ GND
 LED_EN  ──[10k]─ 3V3   (nessun GPIO)
 3.3V    ──┬──────┬─────────────────── 3V3
          100nF  47-100µF
 GND ×6  ───────────────────────────── GND
```

## 8. Da verificare

Le procedure sono in `PIANO_MISURE.md`.

- [ ] **Isolamento** della bassa tensione del blocco dalla rete, prima di collegare analizzatore o USB (sezione 1).
- [ ] **Pin relè**: tensione a riposo e corrente con il relè acceso (sezioni 2 e 3).
- [ ] **Pin P**: forma d'onda e comportamento con l'analizzatore (sezioni 2 e 4).
- [x] **Microfoni**: canale 0 = sinistro, canale 1 = destro; rumore di fondo uguale (≈ −45 dB); sinistro +1.2 dB, nessun bilanciamento (PIANO_MISURE, sezione 5).
- [ ] **Modalità migliore** per la wake word (Media / Sinistro / Destro) e **P6/P7** del TCA9554A.
- [x] **Cassa**: 4 Ω nominali (misurati 4.5 Ω con i puntali).
- [ ] **TCA9554A P6 e P7**: liberi o usati (sezione 6, `diagnostica.yaml`).
- [ ] **Resistenze già sul HAT** (pull-up I²C, IRQ, INT, SD-PAM): servono solo per decidere quali piazzole del PCB popolare (sezione 7.1). Il HAT funziona con i jumper, quindi non è un problema di funzionamento.
- [ ] *Facoltativo*, se un giorno servisse: alimentazioni interne del HAT (PAM8304, IS31FL3218, 1.8 V del MAX9860) e microfoni differenziali o single-ended.
