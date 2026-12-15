// Blink: turns the built-in LED (labeled "L", pin 13) on and off once per second.
// Board: Elegoo Uno R3 (select "Arduino Uno" in the Arduino IDE).

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);   // set the LED pin as an output
  Serial.begin(9600);             // open serial connection for messages
  Serial.println("Blink started");
}

void loop() {
  digitalWrite(LED_BUILTIN, HIGH);  // LED on
  Serial.println("ON");
  delay(1000);                      // wait 1 second
  digitalWrite(LED_BUILTIN, LOW);   // LED off
  Serial.println("OFF");
  delay(1000);
}
