/*
 * ESP32 4-Probe Bioimpedance Analyzer
 * Compatible with: "AD9833" library by Rob Tillaart
 * * --- WIRING ---
 * AD9833 FSYNC -> GPIO 5
 * AD9833 SCK   -> GPIO 18
 * AD9833 DATA  -> GPIO 23
 * OLED SDA     -> GPIO 21
 * OLED SCL     -> GPIO 22
 * * --- PROBES ---
 * Probe 2 (Sense Hi) -> GPIO 34
 * Probe 3 (Sense Lo) -> GPIO 35
 * Probe 4 (Force Lo) -> GPIO 32 (Top of Resistor)
 */

#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "AD9833.h" // Uses Rob Tillaart's library

// --- CONFIGURATION ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define REF_RESISTOR  1000.0  
#define TEST_FREQ     50000   
#define SAMPLING_TIME 20      

// --- PINS ---
#define PIN_FNC       5       
#define PIN_SENSE_HI  34      
#define PIN_SENSE_LO  35      
#define PIN_FORCE_LO  32      

// --- OBJECTS ---
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
AD9833 AD(PIN_FNC); // Create AD9833 object

// --- VARIABLES ---
float z_history[10]; 
int history_idx = 0;

void setup() {
  Serial.begin(115200);
  
  // 1. Initialize OLED
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { 
    Serial.println(F("SSD1306 failed"));
    for(;;);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0,0);
  display.println("Bio-Z Init...");
  display.display();

  // 2. Initialize AD9833 (Rob Tillaart Method)
  SPI.begin();
  AD.begin();
  AD.setPowerMode(0); // Turn ON
  AD.setWave(AD9833_SINE);
  AD.setFrequency(TEST_FREQ);
  
  Serial.println("AD9833 Started at 50kHz");

  // 3. Configure ESP32 ADC
  // These functions ONLY work if "ESP32" board is selected in Tools
  analogReadResolution(12);       // 0-4095
  analogSetAttenuation(ADC_11db); // Read up to ~3.3V

  delay(1000);
}

void loop() {
  // --- Measure Voltages ---
  float v_sense_high = getVPP(PIN_SENSE_HI);
  float v_sense_low  = getVPP(PIN_SENSE_LO);
  float v_force_low  = getVPP(PIN_FORCE_LO);

  // --- Calculate Impedance ---
  float v_body_drop = abs(v_sense_high - v_sense_low);
  float v_resistor_drop = v_force_low; 

  float impedance = 0.0;
  
  // Avoid division by zero
  if (v_resistor_drop > 0.05) { 
    impedance = REF_RESISTOR * (v_body_drop / v_resistor_drop);
  }

  // --- Average Filter ---
  z_history[history_idx] = impedance;
  history_idx = (history_idx + 1) % 10;
  
  float avg_impedance = 0;
  for (int i = 0; i < 10; i++) avg_impedance += z_history[i];
  avg_impedance /= 10.0;

  // --- Serial Output ---
  Serial.print("V_Body:"); Serial.print(v_body_drop);
  Serial.print(" V_Ref:"); Serial.print(v_resistor_drop);
  Serial.print(" Z_Avg:"); Serial.println(avg_impedance);

  // --- OLED Output ---
  display.clearDisplay();
  display.setCursor(0,0);
  display.print("Bio-Z (50kHz)");
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE); 

  display.setTextSize(2);
  display.setCursor(10, 25);
  
  if (avg_impedance > 10.0 && avg_impedance < 5000.0) {
    display.print((int)avg_impedance); 
    display.setTextSize(1);
    display.print(" Ohm");
  } else {
    display.print("---"); 
  }

  // Show voltages for debugging
  display.setTextSize(1);
  display.setCursor(0, 55);
  display.print("Vb:"); display.print(v_body_drop, 2);
  display.print(" Vr:"); display.print(v_resistor_drop, 2);

  display.display();
  delay(200); 
}

// --- Helper Function ---
float getVPP(int pin) {
  int min_reading = 4095;
  int max_reading = 0;
  unsigned long start_time = millis();
  
  // Sample for 20ms
  while (millis() - start_time < SAMPLING_TIME) {
    int val = analogRead(pin);
    if (val > max_reading) max_reading = val;
    if (val < min_reading) min_reading = val;
  }
  
  // Convert 12-bit ADC to Voltage (3.3V ref)
  return ((max_reading - min_reading) * 3.3) / 4095.0;
} 
