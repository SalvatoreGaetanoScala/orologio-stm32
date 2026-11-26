# Orologio STM32 – Nucleo C031C6 + OLED + RTC

Orologio digitale con un display dall'aspetto moderno, basato su un microcontrollore **STM32C031C6** (scheda **ST Nucleo-64 C031C6**).
Il progetto si compila in locale con **PlatformIO** dentro **VS Code** e si simula con l'estensione **Wokwi for VS Code**. Lo stesso codice funziona anche sull'hardware reale.

![schema](https://img.shields.io/badge/MCU-STM32C031C6-03234B) ![framework](https://img.shields.io/badge/framework-Arduino%20(stm32duino)-00979D) ![sim](https://img.shields.io/badge/simulatore-Wokwi-6E44FF)

---

## Indice
1. [Funzionalità](#funzionalità)
2. [Componenti](#componenti)
3. [Collegamenti](#collegamenti)
4. [Struttura del progetto](#struttura-del-progetto)
5. [Requisiti](#requisiti)
6. [Istruzioni per macOS](#istruzioni-per-macos-macbook)
7. [Compilazione](#compilazione)
8. [Simulazione con Wokwi](#simulazione-con-wokwi)
9. [Utilizzo](#utilizzo)
10. [Come funziona il codice](#come-funziona-il-codice)
11. [Uso su hardware reale](#uso-su-hardware-reale)
12. [Risoluzione problemi](#risoluzione-problemi)

---

## Funzionalità
- Ora in formato **24h** con cifre grandi (font *Logisoso 32 px*)
- **Due punti lampeggianti** a ogni secondo
- **Data** e **giorno della settimana** in italiano (LUN, MAR, …)
- **Barra di avanzamento dei secondi** con il numero dei secondi
- **Regolazione** di ore e minuti con due pulsanti; il campo in modifica lampeggia
- L'ora è tenuta da un **RTC DS1307** esterno, quindi non dipende dal microcontrollore

## Componenti

| # | Componente | Ruolo | Parte Wokwi |
|---|---|---|---|
| 1 | **ST Nucleo-64 C031C6** (STM32C031C6: Cortex-M0+, 48 MHz, 32 KB flash, 12 KB RAM) | Microcontrollore | `board-st-nucleo-c031c6` |
| 2 | **Display OLED SSD1306 128×64**, I2C, indirizzo `0x3C` | Visualizzazione | `board-ssd1306` |
| 3 | **Modulo RTC DS1307**, I2C, indirizzo `0x68` | Orologio in tempo reale | `wokwi-ds1307` |
| 4 | **Pulsante** blu "MODE" | Cambia modalità | `wokwi-pushbutton` |
| 5 | **Pulsante** verde "+" | Incrementa il valore | `wokwi-pushbutton` |

> Perché un RTC esterno? Il simulatore Wokwi non emula la periferica RTC interna della C031C6. Inoltre il DS1307 su un modulo reale ha una batteria tampone, quindi l'ora resta giusta anche quando la scheda è spenta.

## Collegamenti

Display e RTC condividono lo **stesso bus I2C** (I2C1 della Nucleo).

| Da | Pin | A (Nucleo C031C6) | Note |
|---|---|---|---|
| OLED SSD1306 | VCC | **3V3** | |
| OLED SSD1306 | GND | **GND** | |
| OLED SSD1306 | SDA | **PB9** (D14 / SDA) | bus I2C |
| OLED SSD1306 | SCL | **PB8** (D15 / SCL) | bus I2C |
| RTC DS1307 | 5V | **5V** | |
| RTC DS1307 | GND | **GND** | |
| RTC DS1307 | SDA | **PB9** (D14 / SDA) | bus I2C |
| RTC DS1307 | SCL | **PB8** (D15 / SCL) | bus I2C |
| Pulsante MODE | lato 1 | **PA0** (A0) | `INPUT_PULLUP` |
| Pulsante MODE | lato 2 | **GND** | |
| Pulsante + | lato 1 | **PA1** (A1) | `INPUT_PULLUP` |
| Pulsante + | lato 2 | **GND** | |

Schema logico:

```
                 +---------------------------+
                 |   ST NUCLEO-64 C031C6     |
   OLED VCC -----| 3V3                       |
   RTC  5V  -----| 5V                        |
   GND (tutti) --| GND                       |
                 |                           |
 OLED SDA ---+---| PB9 (D14, SDA)            |
 RTC  SDA ---+   |                           |
 OLED SCL ---+---| PB8 (D15, SCL)            |
 RTC  SCL ---+   |                           |
                 |                           |
 [MODE] -- GND   | PA0 (A0) ---- [MODE]      |
 [ +  ] -- GND   | PA1 (A1) ---- [ +  ]      |
                 +---------------------------+
```

I pulsanti usano la resistenza di **pull-up interna**: a riposo il pin legge `HIGH`, quando premi legge `LOW`.

## Struttura del progetto

```
orologio stm32/
├── .vscode/
│   └── extensions.json   # estensioni consigliate (PlatformIO, Wokwi)
├── src/
│   └── main.cpp          # programma dell'orologio
├── diagram.json          # circuito per Wokwi (componenti e fili)
├── wokwi.toml            # dice a Wokwi quale firmware caricare
├── platformio.ini        # configurazione di build (scheda, framework, librerie)
├── .gitignore
└── README.md
```

## Requisiti
- **Visual Studio Code**
- Estensione **PlatformIO IDE** (`platformio.platformio-ide`)
- Estensione **Wokwi Simulator** (`wokwi.wokwi-vscode`)

Quando apri la cartella, VS Code ti propone di installare le estensioni consigliate in `.vscode/extensions.json`.

**Licenza Wokwi** (gratuita): la prima volta premi `F1`, scegli **Wokwi: Request a New License** e segui la procedura nel browser con il tuo account Wokwi.

Al primo build PlatformIO scarica da solo la piattaforma `ststm32`, il core Arduino per STM32 (stm32duino) e la libreria **U8g2**. Serve una connessione a internet solo questa volta.

## Istruzioni per macOS (MacBook)

**1. Strumenti di sviluppo Apple** (servono a PlatformIO). Apri il **Terminale** e lancia:
```bash
xcode-select --install
```
Se risponde che sono già installati, va bene così.

**2. VS Code.** Scaricalo da code.visualstudio.com e trascinalo in **Applicazioni**. Oppure, se usi Homebrew:
```bash
brew install --cask visual-studio-code
```
Per avere il comando `code` nel Terminale: in VS Code premi `⌘ Cmd + ⇧ Shift + P`, poi scegli **Shell Command: Install 'code' command in PATH**.

**3. Estensioni.** Apri la cartella del progetto (**File → Apri cartella…**) e accetta di installare le estensioni consigliate. In alternativa, da Terminale:
```bash
code --install-extension platformio.platformio-ide
code --install-extension wokwi.wokwi-vscode
```
Alla prima apertura PlatformIO installa il suo motore (PlatformIO Core). Aspetta che finisca e riavvia VS Code se te lo chiede.

**4. Su macOS usa `⌘ Cmd + ⇧ Shift + P` al posto di `F1`** (oppure `fn + F1`) per aprire la palette dei comandi:
- `Wokwi: Request a New License`, solo la prima volta
- `Wokwi: Start Simulator`

**5. Compila.** Clicca l'icona **✓** nella barra in basso. Se usi il terminale, apri quello di PlatformIO (icona del terminale nella barra in basso), perché il comando `pio` non è nel PATH del Terminale di macOS. Per averlo ovunque:
```bash
echo 'export PATH="$PATH:$HOME/.platformio/penv/bin"' >> ~/.zshrc
source ~/.zshrc
pio run
```

**6. Mac con chip Apple (M1/M2/M3/M4).** Di solito funziona tutto. Se la compilazione fallisce con "bad CPU type in executable", installa Rosetta:
```bash
softwareupdate --install-rosetta --agree-to-license
```

**7. Caricare su una Nucleo reale.** Collega la scheda via USB (con un Mac solo USB-C serve un adattatore). Su macOS non servono driver ST-LINK. Poi:
```bash
pio run -t upload
```
La scheda compare anche nel Finder come disco `NOD_C031C6`: è normale.

**Nota:** il nome della cartella contiene uno spazio (`orologio stm32`). Se un comando dà errori sui percorsi, rinominala in `orologio_stm32`.

## Compilazione
1. In VS Code, **File → Apri cartella…** e seleziona `orologio stm32`.
2. Aspetta che PlatformIO inizializzi il progetto (barra di stato in basso).
3. Compila in uno di questi modi:
   - clicca l'icona **✓ (Build)** nella barra di stato in basso;
   - oppure da terminale:
     ```bash
     pio run
     ```
4. Il firmware viene generato in:
   ```
   .pio/build/nucleo_c031c6/firmware.bin
   .pio/build/nucleo_c031c6/firmware.elf
   ```

Alla fine PlatformIO mostra quanta memoria usa il programma (Flash / RAM). Deve restare sotto i 32 KB di flash.

## Simulazione con Wokwi
1. Compila almeno una volta (vedi sopra).
2. Premi `F1` e scegli **Wokwi: Start Simulator**. In alternativa apri `diagram.json` e premi il pulsante ▶ nell'anteprima.
3. Si apre la finestra con il circuito e l'orologio parte. Il DS1307 simulato inizia dall'ora del tuo computer.

Ogni volta che modifichi il codice: **ricompila** (`pio run`) e riavvia la simulazione.

## Utilizzo

| Modalità | Cosa vedi | Pulsante **MODE** | Pulsante **+** |
|---|---|---|---|
| Normale | Ora, data, secondi | va a "regola ore" | nessun effetto |
| Regola ore (`HH` in alto a destra) | le ore lampeggiano | va a "regola minuti" | ore +1 (00–23) |
| Regola minuti (`MM` in alto a destra) | i minuti lampeggiano | torna a "normale" | minuti +1 (00–59) |

Se tieni premuto **+**, il valore aumenta da solo ogni 250 ms. Quando modifichi l'ora, i secondi ripartono da 00.

Layout del display (128×64):
```
+--------------------------------+
|GIO 26/11/2026              HH  |  <- data (font 6x10), modalità
|                                |
|          14:25                 |  <- ora (Logisoso 32 px)
|                                |
|[██████████░░░░░░░░░]       37  |  <- barra secondi + secondi
+--------------------------------+
```

## Come funziona il codice

**Display (`U8g2`)**
Usa `U8G2_SSD1306_128X64_NONAME_F_HW_I2C`, cioè I2C hardware con buffer completo. Ogni ciclo il codice svuota il buffer (`clearBuffer`), disegna tutto e lo invia al display (`sendBuffer`), così non ci sono sfarfallii.
Per risparmiare flash il codice usa solo due font: `u8g2_font_logisoso32_tn` (solo cifre e `:`) e `u8g2_font_6x10_tr`.

**RTC DS1307 (senza librerie esterne)**
Il DS1307 tiene l'ora in 7 registri in formato **BCD**, a partire dall'indirizzo `0x00`:

| Registro | Contenuto |
|---|---|
| 0x00 | secondi (bit 7 = CH, *clock halt*) |
| 0x01 | minuti |
| 0x02 | ore (bit 6 = 0 → formato 24h) |
| 0x03 | giorno della settimana (ignorato) |
| 0x04 | giorno del mese |
| 0x05 | mese |
| 0x06 | anno (00–99) |

- `leggiRTC()` legge i 7 registri e li converte da BCD a decimale.
- `scriviOra()` scrive secondi, minuti e ore. Mettendo a 0 il bit CH, l'orologio parte.
- In `setup()`, se il bit CH vale 1 (RTC fermo), il programma avvia l'orologio.
- Il giorno della settimana è calcolato dalla data con l'**algoritmo di Sakamoto**, quindi è sempre coerente.

**Pulsanti**
La funzione `premuto()` fa un antirimbalzo software di 250 ms basato su `millis()`.

**Animazioni**
- Il campo in regolazione lampeggia con `millis() / 400`.
- I due punti si accendono nei secondi pari.
- La barra dei secondi va da 8 a 100 pixel (`8 + secondi * 92 / 59`).

## Uso su hardware reale
1. Collega la Nucleo via USB (ha l'ST-LINK integrato).
2. Carica il firmware con:
   ```bash
   pio run -t upload
   ```
   oppure con l'icona **→ (Upload)** di PlatformIO.
3. Note per l'hardware:
   - Molti moduli **DS1307** vanno alimentati a **5V** e hanno già resistenze di pull-up sul bus I2C. Se il modulo tira le linee SDA/SCL a 5V, verifica sul datasheet della STM32C031C6 che PB8/PB9 siano 5V tolerant (*FT*). In alternativa usa un modulo con pull-up a 3,3V o un traslatore di livello.
   - Mettici la **batteria CR2032** per non perdere l'ora quando togli l'alimentazione.
   - Alla prima accensione l'RTC può avere un'ora casuale: regolala con i pulsanti.
   - In alternativa puoi usare un **DS3231**: ha gli stessi registri dell'ora ed è molto più preciso. Funziona con questo codice senza modifiche (stesso indirizzo `0x68`).

## Risoluzione problemi

| Problema | Soluzione |
|---|---|
| Wokwi dice che non trova il firmware | Compila prima con `pio run` e controlla i percorsi in `wokwi.toml` |
| Wokwi chiede una licenza | `F1` → **Wokwi: Request a New License** |
| Display nero | Controlla SDA→PB9, SCL→PB8 e che l'indirizzo dell'OLED sia `0x3c` |
| Ora ferma o 00:00 01/01/2000 | L'RTC non risponde: controlla i fili di SDA/SCL e l'alimentazione |
| I pulsanti non rispondono | Un lato del pulsante va su PA0/PA1, l'altro su GND |
| Errore "region FLASH overflowed" | Il programma supera 32 KB. Non usare `snprintf`/`sprintf`/`String` (aggiungono diversi KB); se serve altro spazio aggiungi `-D HAL_UART_MODULE_DISABLED` in `build_flags` o usa un font più piccolo (es. `u8g2_font_logisoso24_tn`) |
| PlatformIO non trova la scheda `nucleo_c031c6` | Aggiorna la piattaforma: `pio pkg update -g -p ststm32` |

---

**Tecnologie:** STM32C031C6 · Arduino Core STM32 (stm32duino) · PlatformIO · U8g2 · Wokwi
