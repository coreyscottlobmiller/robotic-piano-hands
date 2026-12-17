// rs485 pins
const int rxPin = 26;
const int rePin = 27;
const int dePin = 32;
const int txPin = 33;
// finger pins
int fingerPins[6] = {17, 25, 14, 16, 12, 13};
HardwareSerial RS485(2);
// globals
String incomingText = "";
bool busy = false;
uint16_t eventNumber = 0;
uint16_t lastEvent = 0;
uint8_t fingersOn = 0;
unsigned long stopTime = 0;
bool timerDone(unsigned long currentTime, unsigned long wantedTime) {
    return (long)(currentTime - wantedTime) >= 0;
}
void sendMode() {
    digitalWrite(rePin, HIGH);
    digitalWrite(dePin, HIGH);
}
void listenMode() {
    digitalWrite(dePin, LOW);
    digitalWrite(rePin, LOW);
}
void sendStuk(String text) {
    delay(5);
    sendMode();
    delayMicroseconds(200);
    RS485.println(text);
    RS485.flush();
    delayMicroseconds(500);
    listenMode();
    Serial.println("Sent: " + text);
}
bool readStuk(String &text) {
    while (RS485.available()) {
        char nextLetter = RS485.read();
        if (nextLetter == '\n') {
            text = incomingText;
            text.trim();
            incomingText = "";
            if (text.length() > 0) {
                return true;
            }
            return false;
        }
        if (nextLetter != '\r') {
            incomingText += nextLetter;
            if (incomingText.length() > 96) {
                incomingText = "";
            }
        }
    }
    return false;
}
void turnFingersOk() {
    // fingers ok
    digitalWrite(fingerPins[0], LOW);
    digitalWrite(fingerPins[1], LOW);
    digitalWrite(fingerPins[2], LOW);
    digitalWrite(fingerPins[3], LOW);
    digitalWrite(fingerPins[4], LOW);
    digitalWrite(fingerPins[5], LOW);
    fingersOn = 0;
}
void pressFingers(uint8_t fingers) {
    turnFingersOk();
    // finger mask
    if (fingers & 1) {
        digitalWrite(fingerPins[0], HIGH);
    }
    if (fingers & 2) {
        digitalWrite(fingerPins[1], HIGH);
    }
    if (fingers & 4) {
        digitalWrite(fingerPins[2], HIGH);
    }
    if (fingers & 8) {
        digitalWrite(fingerPins[3], HIGH);
    }
    if (fingers & 16) {
        digitalWrite(fingerPins[4], HIGH);
    }
    if (fingers & 32) {
        digitalWrite(fingerPins[5], HIGH);
    }
    fingersOn = fingers;
}
void stopEverything() {
    turnFingersOk();
    busy = false;
    eventNumber = 0;
}
void playEvent(uint16_t number, uint8_t fingers, uint16_t holdTime) {
    if (busy) {
        String reply = "BUSY,";
        reply += number;
        sendStuk(reply);
        return;
    }
    if (number == lastEvent) {
        String reply = "ALREADY_DONE,";
        reply += number;
        sendStuk(reply);
        return;
    }
    // min press 100ms
    if (holdTime < 100) {
        holdTime = 100;
    }
    eventNumber = number;
    busy = true;
    pressFingers(fingers);
    stopTime = millis() + holdTime;
    String reply = "ACCEPTED,";
    reply += number;
    sendStuk(reply);
    Serial.print("Event ");
    Serial.print(number);
    Serial.print(" mask=");
    Serial.print(fingers, BIN);
    Serial.print(" hold=");
    Serial.print(holdTime);
    Serial.println(" ms");
}
void checkMessage(String text) {
    Serial.println("Received: " + text);
    if (text == "STOP") {
        stopEverything();
        sendStuk("STOPPED");
        return;
    }
    unsigned int number = 0;
    unsigned int fingers = 0;
    unsigned int holdTime = 0;
    int bitsRead = sscanf(text.c_str(), "PLAY,%u,%u,%u", &number, &fingers, &holdTime);
    if (bitsRead == 3) {
        if (fingers == 0 || fingers > 63) {
            sendStuk("ERROR,BAD_MASK");
            return;
        }
        playEvent((uint16_t)number, (uint8_t)fingers, (uint16_t)holdTime);
        return;
    }
    sendStuk("ERROR,BAD_COMMAND");
}
void setup() {
    Serial.begin(115200);
    // outputs
    for (int i = 0; i < 6; i++) {
        pinMode(fingerPins[i], OUTPUT);
        digitalWrite(fingerPins[i], LOW);
    }
    pinMode(rePin, OUTPUT);
    pinMode(dePin, OUTPUT);
    listenMode();
    RS485.begin(9600, SERIAL_8N1, rxPin, txPin);
    Serial.println("Finger ESP32 ready.");
    Serial.println("Minimum press time: 100 ms.");
    Serial.println("Waiting for PLAY commands.");
}
void loop() {
    String message = "";
    if (readStuk(message)) {
        checkMessage(message);
    }
    if (busy && timerDone(millis(), stopTime)) {
        uint16_t finishedEvent = eventNumber;
        turnFingersOk();
        busy = false;
        eventNumber = 0;
        lastEvent = finishedEvent;
        String reply = "DONE,";
        reply += finishedEvent;
        sendStuk(reply);
    }
}
