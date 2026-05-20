# Cronometro Arduino con LCD I2C

Stopwatch (cronometro) con display LCD 16x2 I2C, pulsanti, buzzer e preset salvati in EEPROM. Compatibile con **Arduino** (Uno, Nano) e **STM32F103C8** (Blue Pill).

## Hardware necessario

| Componente | Dettaglio |
|------------|-----------|
| Arduino | Uno, Nano o compatibile |
| LCD | 16x2 con adattatore I2C (indirizzo 0x27 o 0x3F) |
| Buzzer | Piezo passivo o buzzer attivo |
| Pulsanti | 4x |
| Resistenze | 4x 10kΩ pull-down (o INPUT_PULLUP senza resistenze esterne) |
| Breadboard + jumper | Cablaggio |

## Collegamenti

| Arduino | Componente |
|---------|------------|
| A4 (SDA) | LCD SDA |
| A5 (SCL) | LCD SCL |
| 5V | LCD VCC |
| GND | LCD GND |
| D2 | Pulsante Start/Stop |
| D3 | Pulsante + |
| D4 | Pulsante - |
| D5 | Pulsante Reset |
| D6 | Buzzer (+) |
| GND | Buzzer (-) |

I pulsanti usano `INPUT_PULLUP`: un capo al pin, l'altro a GND.

## Librerie

Installa da **Sketch → Includi libreria → Gestione librerie**:

- **LiquidCrystal I2C** (Frank de Brabander o simile)

Se l'indirizzo LCD è 0x3F invece di 0x27, modifica in `Timer-arduino.ino`:

```cpp
LiquidCrystal_I2C lcd(0x3F, 16, 2);
```

## Uso

- **Start/Stop**: avvia o mette in pausa il cronometro
- **Reset**: torna a 00:00 e stato Idle
- **+ / -** (in Idle o Pausa): entra in Setup per modificare i preset; **Start** conferma e salva in EEPROM; **Reset** cambia preset (P1, P2, P3)

## Preset e allarmi

- 3 preset di default: 1:00, 5:00, 10:00
- Quando il cronometro raggiunge un preset, suona un pattern diverso per ciascuno
- 5 secondi prima di ogni preset: breve beep di pre-avviso
- I preset vengono salvati in EEPROM e restano dopo lo spegnimento

## Caricamento

1. Apri `Timer-arduino.ino` con Arduino IDE
2. Seleziona la scheda corretta (Tools → Scheda)
3. Carica lo sketch

---

## Versione STM32F103C8 (Blue Pill)

Lo sketch è compatibile con **STM32F103C8** (Blue Pill) tramite compilazione condizionale.

### Requisiti

- **STM32duino**: aggiungi l'URL in File → Preferenze → URL aggiuntive scheda:
  - `https://github.com/stm32duino/BoardManagerFiles/raw/main/package_stmicroelectronics_index.json`
- Poi in Gestione schede: cerca "STM32" e installa **STM32 Cores**
- Seleziona **Generic F103C8** prima di compilare
- **Programmatore**: ST-Link o USB serial (in base al bootloader della scheda)

### Collegamenti Blue Pill

| Blue Pill | Componente |
|-----------|------------|
| PA0 | Pulsante Start/Stop |
| PA1 | Pulsante + |
| PA2 | Pulsante - |
| PA3 | Pulsante Reset |
| PA4 | Buzzer (+) |
| PB6 (SCL) | LCD SCL |
| PB7 (SDA) | LCD SDA |
| 3.3V | LCD VCC, pulsanti |
| GND | LCD GND, Buzzer (-) |

I pulsanti usano `INPUT_PULLUP`: un capo al pin, l'altro a GND.

### Note importanti

- **Tensione 3.3V**: la Blue Pill lavora a 3.3V; LCD e buzzer devono essere compatibili (la maggior parte lo è).
- **EEPROM emulata**: lo STM32F103 non ha EEPROM fisica; la core STM32 la emula in Flash. Cicli di scrittura limitati (~10.000–100.000): evita salvataggi troppo frequenti.
