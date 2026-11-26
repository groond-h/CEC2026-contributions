#include <cozir.h>

// instantiate cozir sensors
COZIR cozirInlet(&Serial1);

// baudrate
const long int baudrateComputer = 115200;
const int baudrateCozir = 9600;

const uint8_t digiFilter = 32;
//  value   meaning
//  0       Special, see datasheet
//  1       fast, shows every single sample, raw, can be noisy
//  32      default, good average
//  255     very slow, max smoothed

float concentrationInletCO2;
String calibration;

void setup() {
  // put your setup code here, to run once:
  Serial.begin(baudrateComputer);
  while (!Serial); //waits for serial terminal to be open
  Serial1.begin(baudrateCozir);
  while(!Serial1);

  
  Serial.println("============== Start ===============");
  // calibrate based on fresh air
  calibration = cozirInlet.calibrateFreshAir();
  cozirInlet.setDigiFilter(digiFilter);
  uint8_t filter = cozirInlet.getDigiFilter();
  Serial.println(String(calibration) + ", " + String(filter));
  Serial.print("\n\n");
  
}

void loop() {
  // put your main code here, to run repeatedly:
  concentrationInletCO2 = cozirInlet.CO2(); // read co2 sensor
  float ppmFactor = cozirInlet.getPPMFactor();
  
  Serial.println(String(concentrationInletCO2) + ", " + String(ppmFactor));
  delay(1000);
}
