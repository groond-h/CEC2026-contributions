// quick test of some features on the esp32 that will be used on the cube:
// i2c, timer interrupt, digitalwrite (so far)
// need to incorporate pwm, wifi, sensor interrupt test but might make it a separate one 

#include <Wire.h>
#include <Adafruit_LPS2X.h>
#include <Adafruit_Sensor.h>

// create the lps22 pressure sensor object
Adafruit_LPS22 lpsPressureSensor;

sensors_event_t temperature;
sensors_event_t pressure;

// esp32 timers
hw_timer_t *timer0 = NULL;
hw_timer_t *timer1 = NULL;

const int led = D10;
const int sda = D4;
const int scl = D5;
bool ledState;

bool readSensorFlag;

// interrupt handlers
void ARDUINO_ISR_ATTR TimerHandler0(){
  ledState = !ledState;
  digitalWrite(led, ledState);
}

void ARDUINO_ISR_ATTR TimerHandler1(){
  readSensorFlag = true;
}

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  
  pinMode(led, OUTPUT);
  digitalWrite(led, LOW);
  ledState = false;
  Wire.begin(sda, scl);
  readSensorFlag = false;

  // Use 0x5C if the "Addr" jumper on the back of the sensor board has been soldered. Otherwise use the default address 0x5D
  if (!lpsPressureSensor.begin_I2C(0x5D, &Wire)) {
    Serial.println("Failed to find LPS22 chip with address 0x5C");
    while (1) { delay(10); }
  }
  lpsPressureSensor.setDataRate(LPS22_RATE_10_HZ);
  
  // setup timers
  timer0 = timerBegin(1000000); // timer freq = 1 MHz
  timer1 = timerBegin(1000000);

  timerAttachInterrupt(timer0, &TimerHandler0);
  timerAttachInterrupt(timer1, &TimerHandler1);
  
  timerAlarm(timer0, 1000000, true, 0);
  timerAlarm(timer1, 1000000, true, 0);
} 

void loop() {
  // put your main code here, to run repeatedly:
  if (readSensorFlag){
    readSensorFlag = false;
    lpsPressureSensor.getEvent(&pressure, &temperature); // read lps22 sensor
    Serial.print(pressure.pressure); Serial.print(", "); Serial.println(temperature.temperature);
  }
}
