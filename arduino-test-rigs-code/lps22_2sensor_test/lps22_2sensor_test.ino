/****************************************/
/*
 * demo adapted from adafruit for the lps22 breakout board
 * 
 * just to ensure that two sensors can be read correctly 
 * 
 * github library here: https://github.com/adafruit/Adafruit_LPS2X
 * 
 */
/****************************************/

// Basic demo for pressure readings from Adafruit LPS2X
#include <Wire.h>
#include <Adafruit_LPS2X.h>
#include <Adafruit_Sensor.h>

Adafruit_LPS22 lps0; // sensor with I2C address 0x5D
Adafruit_LPS22 lps1; // sensor w address 0x5C (jumper on back soldered)

void setup(void) {
  Serial.begin(115200);
  while (!Serial) delay(10);     // will pause Zero, Leonardo, etc until serial console opens

  Serial.println("Adafruit LPS22 test!");

  // Try to initialize!
  // Use 0x5C if the "Addr" jumper on the back of the sensor board has been soldered. Otherwise use the default address 0x5D
  if (!lps0.begin_I2C(0x5D, &Wire1)) {
    Serial.println("Failed to find LPS22 chip with address 0x5D");
    while (1) { delay(10); }
  }
  Serial.println("LPS22 with address 0x5D Found!");

  if (!lps1.begin_I2C(0x5C, &Wire1)) {
    Serial.println("Failed to find LPS22 chip with address 0x5C");
    while (1) { delay(10); }
  }
  Serial.println("LPS22 with address 0x5C Found!");

  lps0.setDataRate(LPS22_RATE_10_HZ);
  lps1.setDataRate(LPS22_RATE_10_HZ);
  
  Serial.print("Data rate set to: ");
  switch (lps0.getDataRate()) {
    case LPS22_RATE_ONE_SHOT: Serial.println("One Shot / Power Down"); break;
    case LPS22_RATE_1_HZ: Serial.println("1 Hz"); break;
    case LPS22_RATE_10_HZ: Serial.println("10 Hz"); break;
    case LPS22_RATE_25_HZ: Serial.println("25 Hz"); break;
    case LPS22_RATE_50_HZ: Serial.println("50 Hz"); break;
    case LPS22_RATE_75_HZ: Serial.println("75 Hz"); break;
  }
}

void loop() {
  sensors_event_t temp0, pressure0, temp1, pressure1;
  lps0.getEvent(&pressure0, &temp0);// get pressure from sensor 0
  lps1.getEvent(&pressure1, &temp1);// get pressure from sensor 1
  {
    Serial.print("0x5D: T=");
    Serial.print(temp0.temperature);
    Serial.print(" C, P=");
    Serial.print(pressure0.pressure);
    Serial.println(" hPa");
  }
  {
    Serial.print("0x5C: T=");
    Serial.print(temp1.temperature);
    Serial.print(" C, P=");
    Serial.print(pressure1.pressure);
    Serial.println(" hPa");
  }
  Serial.println("");
  delay(100);
}
