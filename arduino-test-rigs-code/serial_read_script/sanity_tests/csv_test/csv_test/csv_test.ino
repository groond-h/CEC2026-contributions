// just a test to see if the python serial monitor script is running
// all this does is send numbers delimited by a comma, line by line periodically

long int baudRate = 115200; // int doesn't go that high
int counter = 0;

void setup() {
  Serial.begin(baudRate);
}

void loop() {
  int num = counter*10; // dummy var
  Serial.println(String(counter) + "," + String(num) + "," + String(num) + "," + String(num)); // 4 items
  counter += 1;
  delay(500);
} 
