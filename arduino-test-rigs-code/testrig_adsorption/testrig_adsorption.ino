/*********************************/
/*
 * Includes
 */
/*********************************/
#include <DueTimer.h>
#include <Wire.h>
#include <cozir.h>
#include "Adafruit_MCP9808.h"
#include <Adafruit_LPS2X.h>
#include <Adafruit_Sensor.h>

/*********************************/
/*
 * Sensor Objects
 */
/*********************************/
// Create the MCP9808 temperature sensor object
Adafruit_MCP9808 mcpTempSensor = Adafruit_MCP9808();

// create the lps22 pressure sensor object
Adafruit_LPS22 lpsPressureSensor;

// instantiate cozir sensors
COZIR cozirInlet(&Serial1);
// COZIR cozirOutlet(&Serial2);

/*********************************/
/*
 * Global Constants
 */
/*********************************/
// serial setup
const long int baudrateComputer = 115200;
const int baudrateCozir = 9600;
const long int sensorPeriodMicros = 100000; // 100000 us period (10 Hz freq)

const String startSensor = "START";
const String stopSensor = "STOP";

/*********************************/
/*
 * Global Variables
 */
/*********************************/
// global sensor read data
float concentrationInletCO2;
sensors_event_t temperature;
sensors_event_t pressure;
// global flags
bool readSensor, sendData;
// global states
enum states_t{ACTIVE, INACTIVE};
states_t state;
/*********************************/
/*
 * User-defined functions
 */
/*********************************/
// read sensors at a certain frequency
void readSensorISR(){
  readSensor = true;
}
// send updates every 1 s? or at same rate

// handler for incoming serial information

/*********************************/
/*
 * setup and loop
 */
/*********************************/

void setup() {
  Serial.begin(baudrateComputer);
  while (!Serial); //waits for serial terminal to be open
  
  // initialize mcp temp sensor
  if (!mcpTempSensor.begin(0x18, &Wire1)) {
    Serial.println("Couldn't find MCP9808! Check your connections and verify the address is correct.");
    while (1) { delay(10); }
  } 
  mcpTempSensor.setResolution(1); // 0.25 C resolution, 65 ms sampling time
  
  // initialize lps sensor
  // Use 0x5C if the "Addr" jumper on the back of the sensor board has been soldered. Otherwise use the default address 0x5D
  if (!lpsPressureSensor.begin_I2C(0x5C, &Wire1)) {
    Serial.println("Failed to find LPS22 chip with address 0x5C");
    while (1) { delay(10); }
  }
  lpsPressureSensor.setDataRate(LPS22_RATE_10_HZ);
  
  // initialize cozir serial ports
  Serial1.begin(baudrateCozir);
  Serial2.begin(baudrateCozir);

  // turn off flags
  readSensor = false;
  sendData = false;

  // set default state 
  state = INACTIVE;
  
  // setup interrupt handlers
  Timer0.attachInterrupt(readSensorISR).start(sensorPeriodMicros);
}

void loop() {
  String terminalInput = "";
  if(Serial.available()){
    // check if the serial buffer is ready and extract 
    terminalInput = Serial.readString();
  }
  switch (state){
    case ACTIVE:
        if (readSensor){// for now, receive and send on the same flag
          readSensor = false; // set flag off
          
          concentrationInletCO2 = cozirInlet.CO2(); // read co2 sensor
          float ppmFactor = cozirInlet.getPPMFactor(); 
          
          lpsPressureSensor.getEvent(&pressure, &temperature); // read lps22 sensor
          
          // temporary print to serial
          Serial.println(String(concentrationInletCO2) + ", " + String(ppmFactor));
        }
        // change state command
        if (terminalInput == stopSensor){
          state = INACTIVE;
          // detach the interrupt as well, maybe put sensors on low power mode?? probably not necessary
        }
      break;
    case INACTIVE:
        // change state command
        if (terminalInput == stopSensor){
          state = INACTIVE;
          // if interrupts are detached, then reattach
        }
      break;
    default: 
        // clearly something is wrong if we are here
      break;
  }
  
}
