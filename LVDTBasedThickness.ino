/*
  LVDT Thickness Reader - Standalone Ratio Calibration
  - Terminal-prompted metadata entry on overwrite
  - Two hardcoded reference blocks: 1.8mm and 9.0mm
  - Button long press (>1s): confirm/record blocks
  - 16x oversampling + EMA filter
  - 115200 baud, rate limited print
*/
#include <EEPROM.h>

#define MAX_CHARS   50
#define ADDR_LENGTH  0   // Address 0 stores the string length
#define ADDR_DATA    1   // Addresses 1–50 store the characters

// 1. Keep labels permanent and safe in read-only flash memory (saves RAM!)
const char* labels[4] = {
  "ROLL NO: ",
  "STD. THICK: ",
  "TOLERANCE: ",
  "CAL.RATIO: "
};

// 2. Keep info empty to safely hold just the EEPROM values (max 29 chars + null)
char info[4][30] = {"", "", "", ""};

// Runtime dynamic entry variables
String inputRollNo = "";
String inputStdThick = "";
String inputTolerance = "";

const int analogInPin = A0;
#define BUTTON_PIN      3
#define PRINT_INTERVAL  100

const int   OVERSAMPLES = 16;
const float EMA_ALPHA   = 0.3;

// Hardcoded reference block values
#define THIN_MM  1.8
#define THICK_MM 9.0

// Calibration state
int   thin_adc      = 0;
int   thick_adc     = 0;
float counts_per_mm = 0.0;
bool  thin_set      = false;
bool  thick_set     = false;
bool  calibrated    = false;

// Metadata entry state
enum SetupState { METADATA_ROLL, METADATA_THICK, METADATA_TOLERANCE, CALIBRATION_BLOCKS, RUNNING };
SetupState currentSetupState = RUNNING;

// Button
unsigned long buttonPressStart = 0;
bool          buttonWasDown    = false;
bool          longPressFired   = false;
#define SHORT_PRESS_MS  50    // minimum ms to count as press
#define LONG_PRESS_MS   1000  // ms to count as long press

// ADC
float         filteredADC  = 512.0;
unsigned long lastPrintTime = 0;

// Helper function to read the raw payload string from EEPROM
String readFromEEPROM() {
  int len = EEPROM.read(ADDR_LENGTH);
  if (len == 0 || len > MAX_CHARS) {
    return "";  // Nothing stored or corrupted
  }

  String result = "";
  for (int i = 0; i < len; i++) {
    result += (char)EEPROM.read(ADDR_DATA + i);
  }
  return result;
}

// Helper function to write a raw payload string to EEPROM
void writeToEEPROM(String data) {
  if (data.length() > MAX_CHARS) return;
  EEPROM.write(ADDR_LENGTH, data.length());
  for (int i = 0; i < data.length(); i++) {
    EEPROM.write(ADDR_DATA + i, data[i]);
  }
}

// Corrected eepromLoader function
void eepromLoader(){
  // Initialize destination buffers cleanly to avoid strcat crashes
  for (int idx = 0; idx < 4; idx++) {
    info[idx][0] = '\0'; 
  }

  String storedData = readFromEEPROM();
  if (storedData.length() == 0) {
    Serial.println("--- NO SAVED EEPROM DATA FOUND ---");
    return;
  }

  String result = "";
  int i = 0;

  for (int j = 0; j < storedData.length(); j++) {
    char temp = storedData[j];

    if (temp == '%') {
      if (i < 4) {
        strcat(info[i], result.c_str());
        result = "";
        i++;
      }
    } else {
      result += temp;
    }
  }
  
  // Handle the last element if it doesn't end with a trailing '%'
  if (result.length() > 0 && i < 4) {
    strcat(info[i], result.c_str());
  }

  Serial.println("-----CURRENTLY SAVED DATA-----");
  for (int idx = 0; idx < 4; idx++) {
    Serial.print(labels[idx]);
    Serial.println(info[idx]);
  }
  Serial.println("------------------------------");
}

// -------- Recalculate counts_per_mm --------
void recalculate() {
  counts_per_mm = (float)(thin_adc - thick_adc) / (THICK_MM - THIN_MM);
  calibrated    = true;
  currentSetupState = RUNNING;
  
  Serial.println("\n>>> CALIBRATED <<<");
  Serial.print("thin_adc: ");      Serial.println(thin_adc);
  Serial.print("thick_adc: ");     Serial.println(thick_adc);
  Serial.print("counts_per_mm: "); Serial.println(counts_per_mm, 4);

  // Pack the collected user strings + calibration into the 4th slot 
  String payload = inputRollNo + "%" + inputStdThick + "%" + inputTolerance + "%" + String(counts_per_mm, 2);
  writeToEEPROM(payload);
  Serial.println("Saved all info & calibration to EEPROM!");
  
  // Reload and print the newly updated array
  eepromLoader();
}

// -------- Convert ADC to thickness --------
float adc_to_mm(int adc) {
  return (float)(thin_adc - adc) / counts_per_mm + THIN_MM;
}

// -------- Read ADC with oversampling + EMA --------
int readADC() {
  long sum = 0;
  for (int i = 0; i < OVERSAMPLES; i++) sum += analogRead(analogInPin);
  float rawADC = sum / (float)OVERSAMPLES;
  filteredADC  = (1.0 - EMA_ALPHA) * filteredADC + EMA_ALPHA * rawADC;
  return (int)(filteredADC + 0.5);
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  Serial.println("==============================");
  Serial.println("LVDT THICKNESS MEASUREMENT");
  Serial.println("Ref blocks: " + String(THIN_MM) + "mm / " + String(THICK_MM) + "mm");
  Serial.println("==============================");

  // Check if anything is stored
  String checkData = readFromEEPROM();
  
  if (checkData.length() > 0) {
    eepromLoader();
    Serial.println("Stored data found. Do you want to overwrite it? (Y/N):");
    
    // Wait for terminal response
    while (!Serial.available()) {
      delay(10); 
    }
    
    char response = Serial.read();
    if (response == 'Y' || response == 'y') {
      Serial.println("\nOverwriting data. Beginning new sequence...");
      EEPROM.write(ADDR_LENGTH, 0); // Clear data index indicator
      currentSetupState = METADATA_ROLL;
      Serial.println("Enter ROLL NO: ");
    } else {
      Serial.println("\nKeeping existing data. Booting measurement array...");
      counts_per_mm = atof(info[3]);
      if (counts_per_mm != 0.0) {
        calibrated = true;
        thin_set = true;
        thick_set = true;
        currentSetupState = RUNNING;
      }
    }
  } else {
    Serial.println("No saved calibration found. Entering interactive setup...");
    currentSetupState = METADATA_ROLL;
    Serial.println("Enter ROLL NO: ");
  }
}

void loop() {
  // -------- 1. Handle Serial Metadata Inputs if Overwriting --------
  if (Serial.available() && currentSetupState != RUNNING) {
    String serialInput = Serial.readStringUntil('\n');
    serialInput.trim();
    
    if (serialInput.length() > 0) {
      if (currentSetupState == METADATA_ROLL) {
        inputRollNo = serialInput;
        Serial.println("Recorded Roll No: " + inputRollNo);
        currentSetupState = METADATA_THICK;
        Serial.println("Enter STD. THICK: ");
      } 
      else if (currentSetupState == METADATA_THICK) {
        inputStdThick = serialInput;
        Serial.println("Recorded Std. Thick: " + inputStdThick);
        currentSetupState = METADATA_TOLERANCE;
        Serial.println("Enter TOLERANCE: ");
      } 
      else if (currentSetupState == METADATA_TOLERANCE) {
        inputTolerance = serialInput;
        Serial.println("Recorded Tolerance: " + inputTolerance);
        
        // 4th phase trigger: Launch physical sensor block calibration routines
        currentSetupState = CALIBRATION_BLOCKS;
        thin_set   = false;
        thick_set  = false;
        calibrated = false;
        Serial.println("\n--- STARTING HARDWARE CALIBRATION ---");
        Serial.println("Mount LVDT on THIN block (" + String(THIN_MM) + "mm) and LONG PRESS the button.");
      }
    }
  }

  // -------- 2. Read ADC --------
  int sensorValue = readADC();

  // -------- 3. Button logic --------
  bool buttonDown = (digitalRead(BUTTON_PIN) == LOW);

  if (buttonDown && !buttonWasDown)
  {
    buttonPressStart = millis();
    buttonWasDown    = true;
    longPressFired   = false;
  }

  if (buttonDown && buttonWasDown && !longPressFired)
  {
    if (millis() - buttonPressStart >= LONG_PRESS_MS)
    {
      longPressFired = true;

      // Hardware calibration only processes if metadata collection is done
      if (currentSetupState == CALIBRATION_BLOCKS) {
        if (!thin_set)
        {
          thin_adc = sensorValue;
          thin_set = true;
          Serial.print("THIN recorded: "); Serial.println(thin_adc);
          Serial.println("Now mount LVDT on THICK block (" + String(THICK_MM) + "mm) and LONG PRESS.");
        }
        else if (!thick_set)
        {
          thick_adc = sensorValue;
          thick_set = true;
          Serial.print("THICK recorded: "); Serial.println(thick_adc);
          recalculate(); // Calculates ratio, packs payload strings, saves to EEPROM, sets state to RUNNING
        }
      }
      else if (currentSetupState == RUNNING)
      {
        // Already running/calibrated — long press resets everything and restarts the wizard
        Serial.println("\nRECALIBRATING PROCESS TRIGGERED...");
        currentSetupState = METADATA_ROLL;
        Serial.println("Enter ROLL NO: ");
      }
    }
  }

  if (!buttonDown && buttonWasDown)
  {
    buttonWasDown = false;
  }

  // -------- 4. Print at fixed interval --------
  if (millis() - lastPrintTime >= PRINT_INTERVAL)
  {
    lastPrintTime = millis();

    if (currentSetupState == CALIBRATION_BLOCKS)
    {
      Serial.print("RAW ADC:"); Serial.print(sensorValue);
      if (!thin_set)
        Serial.println(" | Waiting for long press on THIN block...");
      else
        Serial.println(" | Waiting for long press on THICK block...");
    }
    else if (currentSetupState == RUNNING && calibrated)
    {
      float thickness_mm = adc_to_mm(sensorValue);
      float thickness_um = thickness_mm * 1000.0;

      Serial.print("RAW:"); Serial.print(sensorValue);
      Serial.print(" | MM:"); Serial.print(thickness_mm, 3);
      Serial.print(" | UM:"); Serial.println(thickness_um, 1);
    }
  }
}
