# Componenti ESPHome per il Vimar 03975 / 30815

Componenti esterni per [ESPHome](https://esphome.io) usati per trasformare il comando vocale
Vimar 03975/30815 (nato per Alexa) in un satellite vocale di Home Assistant, con un ESP32-S3
collegato alla scheda audio/UI originale (codec MAX9860, driver LED IS31FL3218).

Versione di ESPHome di riferimento: **2026.11.0**.

## Firmware completo

`vimar-zombified.yaml` è la configurazione completa del Vimar (satellite vocale con wake word, media
player, anello LED, tasti, relè, ingresso filare P) e usa `partitions.csv`.

### Da Home Assistant, senza copiare la configurazione (consigliato)

Nell'app ESPHome di HA si mette solo lo stub `ha-stub/vimar-zombified.yaml`: scarica la configurazione
completa da questo repo come package remoto. Nella stessa cartella servono `secrets.yaml` (vedi
`secrets.example.yaml`) e `partitions.csv`, una volta sola.

La versione si sceglie con `firmware_ref` nello stub: un ramo (`master`, o un ramo di prova), un tag o
l'hash di un commit. Vale per tutto: configurazione, componenti esterni e diagnostica. Con un ramo, ogni
"Install" compila l'ultimo commit (`refresh: 0s`); con un tag, sempre la stessa versione. Per tornare a
una versione precedente basta indicarne il tag o il commit. In HA la versione compilata compare come
versione del firmware (`project.version`).

Nel file del repo `firmware_ref` vale il ramo in cui si trova: serve solo compilandolo da solo.

### Copiando la configurazione

1. copiare `vimar-zombified.yaml` e `partitions.csv` nella cartella di configurazione di ESPHome;
2. creare `secrets.yaml` a partire da `secrets.example.yaml`;
3. adattare `manual_ip` e i pin nelle `substitutions` al proprio cablaggio.

## Uso

```yaml
external_components:
  - source: github://MattiaBasso/esphome@<tag>
    components: [is31fl3218, max9860, mic_mixer, vimar_leds]
```

`i2s_audio` e `voice_assistant` non servono più: da ESPHome 2026.11.0 il Vimar usa quelli ufficiali.
Le copie locali sono nei tag fino a `v2026.11.20.1`.

- `voice_assistant`: `tts_playback_start_timeout` al posto di `response_start_timeout`.
- `i2s_audio`: `full_duplex: true` ufficiale. Il MAX9860 vuole MCLK ≥ 10 MHz, quindi a 16 kHz serve
  `mclk_multiple` 768, che lo schema non accetta (arriva a 512). Si mette 512 su microfono e speaker e si
  imposta il 768 da un `on_boot` che gira prima del setup del bus (priorità 600):

  ```yaml
  esphome:
    on_boot:
      - priority: 700
        then:
          - lambda: |-
              id(i2s_mics)->set_mclk_multiple(I2S_MCLK_MULTIPLE_768);
              id(i2s_spk)->set_mclk_multiple(I2S_MCLK_MULTIPLE_768);
  ```

  L'ufficiale ferma i clock quando microfono e speaker sono fermi tutti e due: il MAX9860 si sgancia e si
  riaggancia alla ripartenza (provato 31 volte su 31).

Conviene indicare sempre un tag (o un commit) e non il branch, così una compilazione usa
esattamente la versione provata.

## Componenti

### `max9860`: codec audio MAX9860 (piattaforma `audio_dac`)

Codec a 16 bit (I²C, indirizzo 0x10): un DAC mono per l'altoparlante e due ADC per due microfoni
(ingresso sinistro MICLP/MICLN, destro MICRP/MICRN), con preamplificatore, PGA e AGC in comune.

```yaml
audio_dac:
  - platform: max9860
    id: codec
    mclk_frequency: 12.288MHz   # 10-60 MHz
    sample_rate: 16000
    microphone_inputs: left     # none, left, right, both
    mic_preamp_gain: 20DB       # 0DB, 20DB, 30DB (in comune ai due ingressi)
    mic_pga_gain: 0dB           # 0-20 dB (ignorato se c'è agc_target)
    agc_target: -12dB           # facoltativo: attiva l'AGC del microfono (-18..-3 dB)
    mic_left_level: 0dB         # livello digitale di ogni ADC, +3..-12 dB (bilanciamento)
    mic_right_level: 0dB
    min_volume: -50dB           # volume 0% (il 100% è 0 dB)
    irq_pin: GPIOxx             # facoltativo: uscita IRQ (open drain, attiva bassa)
    on_clip:                    # clipping di ADC/DAC (al massimo una volta al secondo)
      - logger.log: "clip"
    on_pll_unlock:              # PLL digitale sganciato dopo il primo aggancio
      - logger.log: "PLL sganciato"
```

`on_clip` e `on_pll_unlock` richiedono `irq_pin`. Senza `irq_pin` il componente non usa il loop.

`microphone_inputs` sostituisce `use_microphone` (`true` → `left`, `false` → `none`).

- **`left`**: solo l'ingresso sinistro, interfaccia I²S mono.
- **`right`** e **`both`**: accendono anche l'ADC destro e mettono l'interfaccia I²S in stereo (bit ST).
  - SDOUT porta sinistro e destro, quindi il microfono `i2s_audio` deve leggere `stereo` (o `right`).
  - In riproduzione il DAC, che è uno solo, suona la media dei due slot. Lo speaker `i2s_audio` con
    `channel: mono` manda lo stesso campione su entrambi, quindi il volume non cambia.
  - L'AGC misura la somma dei due ADC, perché la PGA che regola è in comune.

Da lambda: `set_mic_preamp_gain_db()`, `set_mic_pga_gain()`, `set_agc_target()`, `set_mic_left_level()` e
`set_mic_right_level()`.

### `mic_mixer`: due microfoni in uno (piattaforma `microphone`)

Wake word e assistente vocale accettano un solo canale. `mic_mixer` prende i due canali di un microfono
stereo a 16 bit e ne fa uno mono, che si usa come un microfono qualsiasi (mute compreso). Modalità:

- `average`, cioè (sinistro + destro) / 2. Per chi parla davanti ai due microfoni la voce arriva in fase e
  mantiene il livello di un microfono solo, mentre il rumore non correlato (rumore proprio dei microfoni,
  rumore diffuso della stanza) scende fino a 3 dB;
- `left` o `right`, utili per confrontare i due microfoni.

Il mixaggio gira nella callback del microfono sorgente, quindi non usa task né buffer propri (stessa
struttura del `resampler` ufficiale).

```yaml
microphone:
  - platform: i2s_audio
    id: i2s_mics
    channel: stereo
    # ...
  - platform: mic_mixer
    id: mic
    microphone:
      microphone: i2s_mics
      channels: [0, 1]          # 0 = sinistro, 1 = destro
    mode: average               # average, left, right
    sample_rate: 16000          # uguale alla sorgente (lo verifica la validazione)

micro_wake_word:
  microphone: mic

# da lambda, anche durante l'ascolto: id(mic)->set_mode(mic_mixer::MIX_MODE_LEFT);
```

### `is31fl3218`: driver LED IS31FL3218

Driver PWM a 18 canali (I²C, indirizzo fisso 0x54). Le modifiche vengono scritte in un solo
burst I²C per ciclo, seguito dal registro di aggiornamento.

```yaml
is31fl3218:
  - id: led_driver
    i2c_id: i2c_ui
    enable_pin: GPIOxx          # facoltativo: SDB (spegnimento hardware, attivo basso)

# LED RGB indirizzabili (tre canali ciascuno, 0-17), compatibili con effetti e partition
light:
  - platform: is31fl3218
    id: ring
    leds:
      - { red: 7, green: 8, blue: 6 }
      - { red: 10, green: 11, blue: 9 }
```

### `vimar_leds`: gamma con tinta costante (solo header)

Funzioni per le lambda degli effetti LED (da usare su una light con `gamma_correct: 1.0`): la gamma
si applica al colore intero invece che a ogni canale, così a bassa luminosità la tinta non cambia.
Basta la chiave vuota nello YAML, senza `esphome: includes:`.

```yaml
vimar_leds:

# nelle lambda: vimar_leds::dim(colore, k, luminosità), vimar_leds::dim_visible(...),
# vimar_leds::base_color(id(una_light))
```
