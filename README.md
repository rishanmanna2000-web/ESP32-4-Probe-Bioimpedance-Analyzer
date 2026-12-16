# ESP32 4-Probe Bioimpedance Analyzer

A 4-electrode (tetrapolar) bioelectrical impedance (Bio-Z) analyzer built with an **ESP32**, an **AD9833** programmable waveform generator outputting a `50 kHz` sine wave excitation signal, a `1000 Ω` reference resistor, and an **SSD1306 128×64 OLED** display.

## Features

- **50 kHz Sine Wave Excitation:** Configures the AD9833 DDS module (`AD9833_SINE`) at `50000 Hz` via SPI.
- **4-Probe Measurement Architecture:** Separates current injection (`Force`) and voltage measurement (`Sense`) paths to reduce electrode contact impedance error.
- **12-Bit Peak-to-Peak Sampling:** Samples `Sense Hi`, `Sense Lo`, and `Force Lo` over `20 ms` windows (`SAMPLING_TIME = 20`) at 12-bit resolution (`0–4095`, `ADC_11db` attenuation up to ~3.3 V).
- **Moving-Average Filtering:** Smooths impedance readings across a 10-sample rolling buffer (`z_history[10]`).
- **Live OLED & Serial Output:** Displays the averaged impedance (`10 Ω – 5000 Ω` valid range, or `---` out of range) along with `Vb` and `Vr` debug voltages on the OLED, and logs `V_Body`, `V_Ref`, and `Z_Avg` at `115200` baud.

## Hardware Requirements

- **Microcontroller:** ESP32 Dev Board
- **Waveform Generator:** AD9833 DDS Signal Generator Module
- **Display:** 0.96" SSD1306 OLED (128×64, I2C address `0x3C`)
- **Reference Resistor:** `1000 Ω` (`REF_RESISTOR = 1000.0`)
- **Electrodes / Probes:** 4-probe bioimpedance setup (`Force Hi`, `Sense Hi`, `Sense Lo`, `Force Lo`)

## Pinout & Wiring

### AD9833 Waveform Generator (SPI)
| AD9833 Pin | ESP32 GPIO | Notes |
| :--- | :--- | :--- |
| `FSYNC` | `GPIO 5` | `PIN_FNC` |
| `SCK` / `CLK` | `GPIO 18` | Hardware SPI Clock |
| `DATA` / `SDATA` | `GPIO 23` | Hardware SPI MOSI |

### SSD1306 OLED Display (I2C — `0x3C`)
| OLED Pin | ESP32 GPIO | Notes |
| :--- | :--- | :--- |
| `SDA` | `GPIO 21` | I2C Data |
| `SCL` | `GPIO 22` | I2C Clock |

### 4-Probe Analog Front-End (ESP32 12-bit ADC)
| Probe | ESP32 GPIO | Code Constant | Role |
| :--- | :--- | :--- | :--- |
| Probe 1 (`Force Hi`) | — | — | Driven by AD9833 excitation output |
| Probe 2 (`Sense Hi`) | `GPIO 34` | `PIN_SENSE_HI` | High-side sense voltage |
| Probe 3 (`Sense Lo`) | `GPIO 35` | `PIN_SENSE_LO` | Low-side sense voltage |
| Probe 4 (`Force Lo`) | `GPIO 32` | `PIN_FORCE_LO` | Top of `1000 Ω` reference resistor |

## How Impedance Is Calculated

For each measurement cycle (`200 ms` delay between updates):
1. `getVPP(pin)` samples each ADC channel for `20 ms` and converts peak-to-peak counts to voltage (`((max - min) * 3.3) / 4095.0`).
2. Body voltage drop and reference resistor drop are computed:
   - `v_body_drop = abs(v_sense_high - v_sense_low)`
   - `v_resistor_drop = v_force_low`
3. When `v_resistor_drop > 0.05 V`:
   $$\text{Impedance} = R_{\text{ref}} \times \frac{V_{\text{body}}}{V_{\text{ref}}}$$
   where $R_{\text{ref}} = 1000.0\ \Omega$.
4. The last 10 readings are averaged into `avg_impedance`.

## Software Dependencies

- **Board Package:** ESP32 Arduino Core (required for `analogReadResolution(12)` and `analogSetAttenuation(ADC_11db)`)
- **Libraries:**
  - `SPI` & `Wire` (built-in)
  - [`AD9833`](https://github.com/RobTillaart/AD9833) by Rob Tillaart (tested with `v0.4.5`)
  - [`Adafruit GFX Library`](https://github.com/adafruit/Adafruit-GFX-Library) (tested with `v1.13.0`)
  - [`Adafruit SSD1306`](https://github.com/adafruit/Adafruit_SSD1306) (tested with `v2.5.17`)

## Getting Started

1. Open `ESP32_4Probe_Bioimpedance_Analyzer/ESP32_4Probe_Bioimpedance_Analyzer.ino` in the **Arduino IDE**.
2. Select your **ESP32** board under **Tools > Board**.
3. Install `AD9833` (Rob Tillaart), `Adafruit GFX Library`, and `Adafruit SSD1306` from the Library Manager.
4. Wire the AD9833, SSD1306 OLED, reference resistor, and probes according to the pinout table above.
5. Upload the sketch and monitor output on the OLED or Serial Monitor at `115200` baud.

> **Safety Note:** Always use proper electrical isolation and battery/low-voltage power supplies when experimenting with body-contact electrodes. Do not connect directly to mains-powered equipment without medical-grade isolation.
