/*********************************/
/*
 * Includes
 */
/*********************************/
#include <Wire.h>
#include "Adafruit_MCP9808.h"
#include <Adafruit_LPS2X.h>
#include <Adafruit_Sensor.h>
#include <QuickPID.h>
#include <WiFi.h>
#include <HTTPClient.h>
/*********************************/
/*
 * Pin Definitions
 */
/*********************************/
const int lps_inlet_int_pin = D0;
const int lps_outlet_int_pin = D1;
const int mcp_inlet_int_pin = D2;
const int mcp_outlet_int_pin = D3;
const int sda = D4; // i2c pins
const int scl = D5;
const int status_led_pin = D6;
const int wifi_led_pin = D7;
const int speed_pin = D9;
const int tach_pin = D10;
const int enable_pin = D7;
/*********************************/
/*
 * Hardware and Sensor Objects
 */
/*********************************/
// Create the MCP9808 temperature sensor object, front and back
Adafruit_MCP9808 mcpTempSensorInlet = Adafruit_MCP9808();
Adafruit_MCP9808 mcpTempSensorOutlet = Adafruit_MCP9808();

// create the lps22 pressure sensor object, front and back
Adafruit_LPS22 lpsPressureSensorInlet;
Adafruit_LPS22 lpsPressureSensorOutlet;

// esp32 timers
hw_timer_t *timer0 = NULL;
hw_timer_t *timer1 = NULL;


/*********************************/
/*
 * Global Constants
 */
/*********************************/
const long int baudrateComputer = 115200;
const long int sensorPeriodMicros = 100000; // 100000 us period (10 Hz freq)

const long timer0Freq = 1000000; // 1 MHz
const long timer0ISRPeriod = 500000; // in micros
const long timer1Freq = 1000000;
const long timer1ISRPeriod = 500000; // in micros

const uint16_t criticalTemperature = 50; // celsius
const uint16_t criticalPressure = 4000; // hPa

/*********************************/
/*
 * Global Variables and Objects
 */
/*********************************/
// interestingly enough, to access the actual temperature data, you would need to make a call like
// temperatureInlet.temperature or pressureOutlet.pressure
sensors_event_t temperatureInlet, temperatureOutlet, pressureInlet, pressureOutlet;

// global flags
volatile bool readSensor, alarmTriggered;


// PID variables
float Kp = 2, Ki = 5, Kd = 1; // PID tuning constants
float PIDSetpoint, PIDInput, PIDOutput;
int pulseCount; // tachometer input
double pump_speed; // ideal pwm 

QuickPID myPID(&PIDInput, &PIDOutput, &PIDSetpoint);

// Wifi info
const char* ssid     = "placeholder_ssid";
const char* wifi_password = "placeholder_password";

// server info
// assume windows: run ipconfig in the terminal of the server to get the IPv4 address 
// the port of the server should be 5000 
// (e.g. http://192.168.1.100:5000/api/data)
const char* serverUrl = "http://192.168.200.116:5000/api/data";

/*********************************/
/*
 * Interrupt Service Routines
 */
/*********************************/

// reads sensor every period
void ARDUINO_ISR_ATTR Timer0ISRHandler(){
  readSensor = true;
}

void ARDUINO_ISR_ATTR calculateMotorSpeed(){
  PIDInput = pulseCount;
  pulseCount = 0; // reset the pulse count
}

void ARDUINO_ISR_ATTR pulse_counter_ISR(){
  pulseCount++;
}

void ARDUINO_ISR_ATTR emergency_shutoff_ISR(){
  alarmTriggered = true;
}

/*********************************/
/*
 * Functions
 */
/*********************************/

// initialize sensors and resolution, datarate
void setup_sensors(){
  // initialize mcp temp sensors
  // inlet will have address 0x19 (pin A0 driven to Vdd)
  if (!mcpTempSensorInlet.begin(0x19, &Wire)) {
    while (1) { delay(10); } // cannot find mcp sensor
  } 
  mcpTempSensorInlet.setResolution(1); // 0.25 C resolution, 65 ms sampling time
  
  
  if (!mcpTempSensorOutlet.begin(0x18, &Wire)) {
    while (1) { delay(10); } // cannot find mcp sensor #2
  } 
  mcpTempSensorOutlet.setResolution(1); // 0.25 C resolution, 65 ms sampling time
  
  // initialize lps sensor
  // Use 0x5C if the "Addr" jumper on the back of the sensor board has been soldered. Otherwise use the default address 0x5D
  if (!lpsPressureSensorInlet.begin_I2C(0x5D, &Wire)) {
    while (1) { delay(10); }
  }
  lpsPressureSensorInlet.setDataRate(LPS22_RATE_10_HZ);
  
  if (!lpsPressureSensorOutlet.begin_I2C(0x5C, &Wire)) {
    while (1) { delay(10); }
  }
  lpsPressureSensorOutlet.setDataRate(LPS22_RATE_10_HZ);
}

void setup_timers(){
  // interrupt for periodic sensor reading
  timer0 = timerBegin(timer0Freq); // timer freq = 1 MHz
  timerAttachInterrupt(timer0, &Timer0ISRHandler);
  timerAlarm(timer0, timer0ISRPeriod, true, 0);

  // summarizing tachometer input at a regular frequency
  timer1 = timerBegin(timer1Freq); // timer freq = 1 MHz
  timerAttachInterrupt(timer1, &calculateMotorSpeed);
  timerAlarm(timer0, timer1ISRPeriod, true, 0);
}

void setHighPressureThreshold(uint8_t address){
  Wire.beginTransmission(address);
  Wire.write(0x0B);
  Wire.write(0b00001001); // enable interrupts on pressure high
  Wire.endTransmission();

  // write the fields for the pressure threshold as the register is split into two
  // 8-bit registers
  uint8_t lowPressure = 0 | (criticalPressure << 4);
  uint8_t highPressure = criticalPressure >> 4;
  Wire.beginTransmission(address);
  Wire.write(0x0C);
  Wire.write(lowPressure);
  Wire.endTransmission();

  Wire.beginTransmission(address);
  Wire.write(0x0D);
  Wire.write(highPressure);
  Wire.endTransmission();
}

void setup_sensor_interrupts(){
  // 16 bits
  // active low, interrupt on, alert pin set as interrupt output
  uint16_t config_mcp_reg = 0b111101; // pull up resistor on alert pin required
  uint16_t Tcrit_reg_value = criticalTemperature << 4; // first 4 bits of Tcrit are lower precision 
  // temp inlet
  mcpTempSensorInlet.write16(MCP9808_REG_CRIT_TEMP, Tcrit_reg_value);
  uint16_t mcpInletConfig = mcpTempSensorOutlet.read16(MCP9808_REG_CONFIG);
  mcpTempSensorInlet.write16(MCP9808_REG_CONFIG, mcpInletConfig | config_mcp_reg);
  attachInterrupt(digitalPinToInterrupt(mcp_inlet_int_pin), emergency_shutoff_ISR, FALLING);
  // temp outlet
  mcpTempSensorOutlet.write16(MCP9808_REG_CRIT_TEMP, Tcrit_reg_value);
  uint16_t mcpOutletConfig = mcpTempSensorOutlet.read16(MCP9808_REG_CONFIG);
  mcpTempSensorOutlet.write16(MCP9808_REG_CONFIG, mcpOutletConfig | config_mcp_reg);
  attachInterrupt(digitalPinToInterrupt(mcp_outlet_int_pin), emergency_shutoff_ISR, FALLING);
  
  // pressure inlet
  setHighPressureThreshold(0x19);
  attachInterrupt(digitalPinToInterrupt(lps_inlet_int_pin), emergency_shutoff_ISR, RISING);
  // pressure outlet
  setHighPressureThreshold(0x18);
  attachInterrupt(digitalPinToInterrupt(lps_inlet_int_pin), emergency_shutoff_ISR, RISING);
}

/*
* Send JSON data of the format: 
* {
*   "inlet": {"temp": 23.5, "pressure": 990},
*   "outlet": {"temp": 23.5, "pressure": 990}
* }
*/
void sendSensorData() {
  // JSON payload of sensor info
  String jsonPayload = "{\"inlet\": {\"temp\":" 
                             + String(temperatureInlet.temperature, 2) + 
                             ",\"pressure\":" + String(pressureInlet.pressure, 2) + 
                          "}, \"outlet\": {\"temp\":" + 
                            String(temperatureOutlet.temperature, 2) + 
                            ",\"pressure\":" + String(pressureOutlet.pressure, 2) + 
                          "}}"; 
  // HTTP POST request
  HTTPClient http;
  
  http.begin(serverUrl);
  http.addHeader("Content-Type", "application/json");
  int httpResponseCode = http.POST(jsonPayload);
  http.end();
}

/*********************************/
/*
 * Main Code
 */
/*********************************/
void setup() {
  //  Serial.begin(baudrateComputer);
  // initialize i2c
  Wire.begin(sda, scl);
  
  setup_sensors();
  
  // turn off flags
  readSensor = false;
  alarmTriggered = false;

  // initialize global variables
  pulseCount = 0;

  // initialize PID
  myPID.SetTunings(Kp, Ki, Kd);
  myPID.SetMode(myPID.Control::automatic);

  // setup leds
  pinMode(status_led_pin, OUTPUT);
  digitalWrite(status_led_pin, LOW);
  pinMode(wifi_led_pin, OUTPUT);
  digitalWrite(wifi_led_pin, LOW);

  // connect to wifi
  WiFi.begin(ssid, wifi_password);
  // attempt to connect for 20 seconds, otherwise give up
  for (int i = 0; i < 40; i++){
    if(WiFi.status() == WL_CONNECTED){
      digitalWrite(wifi_led_pin, HIGH);
      break;
    }
    delay(500);
  }
  
  // setup interrupt handlers
  setup_timers();
  // tachometer detection
  attachInterrupt(digitalPinToInterrupt(tach_pin), pulse_counter_ISR, RISING);
  
  // interrupt for emergency overtemp/overpressure

  // turn on the enable pin that keeps everything on
  pinMode(enable_pin, OUTPUT);
  digitalWrite(enable_pin, HIGH);
}

void loop() {
  if (alarmTriggered){ // cut power switch
    digitalWrite(status_led_pin, LOW);
    digitalWrite(enable_pin, LOW);
  }
  else{
    if (readSensor){
      readSensor = false;
      
      lpsPressureSensorInlet.getEvent(&pressureInlet, &temperatureInlet); // read lps22 sensor
      lpsPressureSensorOutlet.getEvent(&pressureOutlet, &temperatureOutlet); // read lps22 sensor

      // send data over wifi if connected
      if (WiFi.status() == WL_CONNECTED) {
        sendSensorData();
        digitalWrite(wifi_led_pin, HIGH);
      } else {
        digitalWrite(wifi_led_pin, LOW);
        WiFi.reconnect();
      }
    }
    
    // pid controller 
    myPID.Compute();
    pump_speed = PIDOutput;
    analogWrite(speed_pin, pump_speed);
  }
  
  
}
