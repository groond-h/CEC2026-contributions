// just a test to see if the python serial monitor script is running
long int baudRate = 115200; // int doesn't go that high
int counter = 0;

void setup() {
  Serial.begin(baudRate);
}

void loop() {
  Serial.println(counter);
  counter += 1;
  delay(500);
} 
