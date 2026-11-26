/********************************************************
   Adapted from https://github.com/Dlloydev/QuickPID
   goal is to tune pid coefficients
   input is tachometer pin
   output is motor pwm drive
 ********************************************************/

#include <QuickPID.h>

#define PIN_INPUT 0
#define PIN_OUTPUT 3

// pins 
const int speed_pin = D9;
const int tach_pin = D10;

// timer init for pwm sampling
hw_timer_t *timer1 = NULL;

// Define Variables we'll be connecting to
float Setpoint, Input, Output;

int pulsecount;
double pump_speed;


// PID tuning constants
float Kp = 2, Ki = 5, Kd = 1;

// Specify PID links
QuickPID myPID(&Input, &Output, &Setpoint);

// pulse counter
void ARDUINO_ISR_ATTR pulse_counter_ISR(){
  pulsecount++;
}

// calculate speed based on sample frequency
void ARDUINO_ISR_ATTR TimerHandler0(){
  pulsecount = 0;
  pump_speed = pulsecount*2;
}

void setup()
{
  // initialize the timer at 1 MHz
  timer0 = timerBegin(1000000); // timer freq = 1 MHz
  timerAttachInterrupt(timer0, &TimerHandler0);
  timerAlarm(timer0, 500000, true, 0);
  
  // initialize interrupts
  pulsecount = 0;
  attachInterrupt(digitalPinToInterrupt(tach_pin), pulse_counter_ISR, RISING);
  
  //initialize the variables we're linked to
  Input = analogRead(PIN_INPUT);
  Setpoint = 100;

  //apply PID gains
  myPID.SetTunings(Kp, Ki, Kd);


  //turn the PID on
  myPID.SetMode(myPID.Control::automatic);
}

void loop()
{
  Input = analogRead(PIN_INPUT);
  myPID.Compute();
  analogWrite(PIN_OUTPUT, Output);
}
