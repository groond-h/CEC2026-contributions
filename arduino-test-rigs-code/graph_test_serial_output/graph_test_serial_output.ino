// output to serial a function
#include "math.h"
double x;

double func(double t){
  return pow(x*0.5, 2);
//  return 500*exp(-1*x); // exp decay function
}

void setup() {
  // put your setup code here, to run once:
  x = 0;
  Serial.begin(115200);
}

void loop() {
  // put your main code here, to run repeatedly:
  double val = func(x);
  Serial.print(x); Serial.print(","); Serial.println(val);
  x += 1;
  delay(500);
}
