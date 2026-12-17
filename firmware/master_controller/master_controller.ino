#include <AccelStepper.h>
#include <WiFi.h>
#include <NetworkClient.h>
#include <WiFiAP.h>
const int Step_PIN = 14;
const int Dir_PIN = 16;
const int Enable_PIN = 17;
const int Start_PIN = 13;
const int Stop_PIN = 12;
const int RightLimit_PIN = 34;
const int LeftLimit_PIN = 35;
const int LimitPressed = HIGH;
const int Rs485_RX_PIN = 26;
const int Rs485_RE_PIN = 27;
const int Rs485_DE_PIN = 32;
const int Rs485_TX_PIN = 33;
const char *WifiName = "PianoRobot";
const char *WifiPassword = "CHANGE_ME_123";
const float StepsPerMM = 21.93;
const float WhiteKeyPitchMM = 23.4;
const long StepsPerWhiteKey =
(long)(StepsPerMM * WhiteKeyPitchMM + 0.5);
const float HomingSpeed = 800.0;
const float MaxMoveSpeed = 10000.0;
const float MoveAcceleration = 8000.0;
const unsigned long HomingTimeout = 60000;
const unsigned long MoveTimeout = 20000;
const unsigned long ReplyMargin = 1500;
const unsigned long FingerResetTime = 50;
int SongChoice = 0;
struct Song {
    uint32_t startTime;
    uint16_t holdTime;
    uint8_t key1;
    uint8_t key2;
};
struct Pirate {
    uint32_t startTime;
    uint16_t holdTime;
    uint8_t leftKey;
    uint8_t key1;
    uint8_t key2;
};
// Fixed-position test sequence (original song schedule withheld).
const Pirate PirateSong[] = {
    // Illustrative test events only; original song schedule withheld.
    {0, 150, 1, 1, 0},
    {1000, 150, 1, 2, 4},
    {2500, 150, 7, 7, 0}
};
const int PirateSongLength =
sizeof(PirateSong) / sizeof(PirateSong[0]);
// time, hold, key, optional second key
const Song GodfatherSong[] = {
    // Illustrative test events only; original song schedule withheld.
    {0, 150, 1, 0},
    {1000, 150, 2, 4},
    {2500, 150, 8, 0}
};

const Song RainbowSong[] = {
    // Illustrative test events only; original song schedule withheld.
    {0, 150, 12, 0},
    {1000, 150, 13, 15},
    {2500, 150, 21, 0}
};
AccelStepper Stepper(AccelStepper::DRIVER, Step_PIN, Dir_PIN);
HardwareSerial Rs485(2);
NetworkServer SongServer(80);
String Incoming;
int CurrentLeftKey = 1;
int songLength() {
    if (SongChoice == 1) {
        return sizeof(GodfatherSong) / sizeof(GodfatherSong[0]);
    }
    return sizeof(RainbowSong) / sizeof(RainbowSong[0]);
}
String Songname() {
    if (SongChoice == 1) {
        return "Dynamic test A";
    }
    if (SongChoice == 2) {
        return "Dynamic test B";
    }
    if (SongChoice == 3) {
        return "Fixed-position test";
    }
    return "No song selected";
}
void readSongChoice() {
    bool changed = false;
    while (Serial.available()) {
        char choice = Serial.read();
        if (choice == '1') {
            SongChoice = 1;
            changed = true;
        }
        if (choice == '2') {
            SongChoice = 2;
            changed = true;
        }
        if (choice == '3') {
            SongChoice = 3;
            changed = true;
        }
    }
    if (changed) {
        Serial.println("Selected: " + Songname());
        Serial.println("Press START to play.");
    }
}
void Website() {
    NetworkClient client = SongServer.accept();
    if (client) {
        String Line = "";
        while (client.connected()) {
            if (client.available()) {
                char letter = client.read();
                if (letter == '\n') {
                    if (Line.length() == 0) {
                        client.println("HTTP/1.1 200 OK");
                        client.println("Content-type:text/html");
                        client.println();
                        client.println("<html><body>");
                        client.println("<h1>Piano Robot</h1>");
                        client.print("Selected: ");
                        client.print(Songname());
                        client.println("<br><br>");
                        client.println("Click <a href=\"/song1\">here</a> for Dynamic test A.<br>");
                        client.println("Click <a href=\"/song2\">here</a> for Dynamic test B.<br>");
                        client.println("Click <a href=\"/song3\">here</a> for Fixed-position test.<br><br>");
                        client.println("After choosing, press the physical START button.");
                        client.println("</body></html>");
                        client.println();
                        break;
                    } else {
                        Line = "";
                    }
                } else if (letter != '\r') {
                    Line += letter;
                }
                if (Line.endsWith("GET /song1")) {
                    SongChoice = 1;
                    Serial.println("Phone selected: " + Songname());
                }
                if (Line.endsWith("GET /song2")) {
                    SongChoice = 2;
                    Serial.println("Phone selected: " + Songname());
                }
                if (Line.endsWith("GET /song3")) {
                    SongChoice = 3;
                    Serial.println("Phone selected: " + Songname());
                }
            }
        }
        client.stop();
        Serial.println("Phone disconnected.");
    }
}
void startWifiPage() {
    WiFi.mode(WIFI_AP);
    if (!WiFi.softAP(WifiName, WifiPassword)) {
        Serial.println("Wi-Fi access point failed.");
        return;
    }
    SongServer.begin();
    Serial.println("Phone control ready.");
    Serial.println("Wi-Fi name: PianoRobot");
    Serial.println("Wi-Fi password configured in sketch.");
    Serial.println("Open: http://192.168.4.1");
}
Song getEvent(int eventNumber) {
    if (SongChoice == 1) {
        return GodfatherSong[eventNumber];
    }
    return RainbowSong[eventNumber];
}
bool eventFits(Song event, int leftKey) {
    int rightKey = leftKey + 5;
    if (event.key1 < leftKey || event.key1 > rightKey) {
        return false;
    }
    if (event.key2 != 0 &&
    (event.key2 < leftKey || event.key2 > rightKey)) {
        return false;
    }
    return true;
}
int choosePosition(int firstEvent) {
    int bestPosition = 1;
    int bestRun = -1;
    int bestNotes = -1;
    int bestDistance = 999;
    for (int position = 1; position <= 31; position++) {
        if (!eventFits(getEvent(firstEvent), position)) {
            continue;
        }
        int run = 0;
        int notes = 0;
        for (int i = firstEvent; i < songLength(); i++) {
            Song event = getEvent(i);
            if (!eventFits(event, position)) {
                break;
            }
            run++;
            notes++;
            if (event.key2 != 0) {
                notes++;
            }
        }
        int distance = abs(position - CurrentLeftKey);
        bool isBetter = run > bestRun;
        if (run == bestRun && notes > bestNotes) {
            isBetter = true;
        }
        if (run == bestRun &&
        notes == bestNotes &&
        distance < bestDistance) {
            isBetter = true;
        }
        if (isBetter) {
            bestPosition = position;
            bestRun = run;
            bestNotes = notes;
            bestDistance = distance;
        }
    }
    Serial.print("Look-ahead chose position ");
    Serial.print(bestPosition);
    Serial.print(" for the next ");
    Serial.print(bestRun);
    Serial.println(" event(s).");
    return bestPosition;
}
bool timeHasCome(unsigned long now, unsigned long target) {
    return (long)(now - target) >= 0;
}
bool stopPressed() {
    return digitalRead(Stop_PIN) == LOW;
}
bool leftLimitPressed() {
    return digitalRead(LeftLimit_PIN) == LimitPressed;
}
bool rightLimitPressed() {
    return digitalRead(RightLimit_PIN) == LimitPressed;
}
void listenMode() {
    digitalWrite(Rs485_DE_PIN, LOW);
    digitalWrite(Rs485_RE_PIN, LOW);
}
void sendMode() {
    digitalWrite(Rs485_RE_PIN, HIGH);
    digitalWrite(Rs485_DE_PIN, HIGH);
}
void Send(String Message) {
    sendMode();
    delayMicroseconds(200);
    Rs485.println(Message);
    Rs485.flush();
    delayMicroseconds(500);
    listenMode();
    Serial.println("Sent: " + Message);
}
bool Read(String &Message) {
    while (Rs485.available()) {
        char letter = Rs485.read();
        if (letter == '\n') {
            Message = Incoming;
            Message.trim();
            Incoming = "";
            return Message.length() > 0;
        }
        if (letter != '\r') {
            Incoming += letter;
            if (Incoming.length() > 96) {
                Incoming = "";
            }
        }
    }
    return false;
}
void motorOn() {
    digitalWrite(Enable_PIN, LOW);
}
void motorOk() {
    digitalWrite(Enable_PIN, HIGH);
    digitalWrite(Step_PIN, LOW);
}
bool stopNow(const char *reason) {
    motorOk();
    Send("STOP");
    Serial.print("STOPPED: ");
    Serial.println(reason);
    return false;
}
bool waitFor(unsigned long waitTime) {
    unsigned long started = millis();
    while (millis() - started < waitTime) {
        if (stopPressed()) {
            return stopNow("STOP button pressed.");
        }
        delay(1);
    }
    return true;
}
bool homeLeft() {
    if (leftLimitPressed() && rightLimitPressed()) {
        return stopNow("Both limit switches are active.");
    }
    motorOn();
    if (leftLimitPressed()) {
        Stepper.setCurrentPosition(0);
        CurrentLeftKey = 1;
        return true;
    }
    unsigned long started = millis();
    Stepper.setSpeed(-HomingSpeed);
    Serial.println("Homing left.");
    while (!leftLimitPressed()) {
        if (stopPressed()) {
            return stopNow("STOP button pressed.");
        }
        if (millis() - started > HomingTimeout) {
            return stopNow("Homing took too long.");
        }
        Stepper.runSpeed();
    }
    digitalWrite(Step_PIN, LOW);
    Stepper.setCurrentPosition(0);
    CurrentLeftKey = 1;
    Serial.println("Home found.");
    return true;
}
bool moveToKey(int leftKey) {
    if (leftKey < 1 || leftKey > 31) {
        return stopNow("The hand position is outside keys 1 to 31.");
    }
    if (leftKey == CurrentLeftKey) {
        return true;
    }
    bool movingRight = leftKey > CurrentLeftKey;
    long target = (long)(leftKey - 1) * StepsPerWhiteKey;
    unsigned long started = millis();
    Stepper.setMaxSpeed(MaxMoveSpeed);
    Stepper.setAcceleration(MoveAcceleration);
    Stepper.moveTo(target);
    Serial.print("Moving Finger 1 to key ");
    Serial.println(leftKey);
    while (Stepper.distanceToGo() != 0) {
        if (stopPressed()) {
            return stopNow("STOP button pressed.");
        }
        if (movingRight && rightLimitPressed()) {
            return stopNow("Right limit reached too early.");
        }
        if (!movingRight && leftLimitPressed()) {
            if (leftKey == 1) {
                Stepper.setCurrentPosition(0);
                CurrentLeftKey = 1;
                digitalWrite(Step_PIN, LOW);
                return true;
            }
            return stopNow("Left limit reached too early.");
        }
        if (millis() - started > MoveTimeout) {
            return stopNow("Carriage movement took too long.");
        }
        Stepper.run();
    }
    digitalWrite(Step_PIN, LOW);
    CurrentLeftKey = leftKey;
    return true;
}
uint8_t fingersFor(Song event) {
    uint8_t fingers = 0;
    fingers |= 1 << (event.key1 - CurrentLeftKey);
    if (event.key2 != 0) {
        fingers |= 1 << (event.key2 - CurrentLeftKey);
    }
    return fingers;
}
bool waitUntil(unsigned long targetTime) {
    while (!timeHasCome(millis(), targetTime)) {
        if (stopPressed()) {
            return stopNow("STOP button pressed.");
        }
        delay(1);
    }
    return true;
}
bool playEvent(int eventIndex) {
    Song event = getEvent(eventIndex);
    if (!eventFits(event, CurrentLeftKey)) {
        return stopNow("A note does not fit the chosen position.");
    }
    uint8_t fingers = fingersFor(event);
    int eventNumber = eventIndex + 1;
    String Play = "PLAY,";
    Play += eventNumber;
    Play += ",";
    Play += fingers;
    Play += ",";
    Play += event.holdTime;
    Send(Play);
    unsigned long replyDeadline =
    millis() + event.holdTime + ReplyMargin;
    while (!timeHasCome(millis(), replyDeadline)) {
        if (stopPressed()) {
            return stopNow("STOP button pressed.");
        }
        String reply;
        if (!Read(reply)) {
            delay(1);
            continue;
        }
        unsigned int replyEvent = 0;
        if ((sscanf(reply.c_str(), "DONE,%u", &replyEvent) == 1 ||
        sscanf(reply.c_str(), "ALREADY_DONE,%u", &replyEvent) == 1) &&
        replyEvent == eventNumber) {
            Serial.print("Played key ");
            Serial.print(event.key1);
            if (event.key2 != 0) {
                Serial.print(" + ");
                Serial.print(event.key2);
            }
            Serial.println();
            return true;
        }
        if (sscanf(reply.c_str(), "BUSY,%u", &replyEvent) == 1) {
            return stopNow("The finger board was busy.");
        }
    }
    return stopNow("The finger board did not reply.");
}
uint8_t pirateFingersFor(const Pirate &event) {
    uint8_t fingers = 0;
    fingers |= 1 << (event.key1 - event.leftKey);
    if (event.key2 != 0) {
        fingers |= 1 << (event.key2 - event.leftKey);
    }
    return fingers;
}
bool playPirateEvent(int eventIndex) {
    const Pirate &event = PirateSong[eventIndex];
    uint8_t fingers = pirateFingersFor(event);
    int eventNumber = 1001 + eventIndex;
    String Play = "PLAY,";
    Play += eventNumber;
    Play += ",";
    Play += fingers;
    Play += ",";
    Play += event.holdTime;
    Send(Play);
    unsigned long replyDeadline =
    millis() + event.holdTime + ReplyMargin;
    while (!timeHasCome(millis(), replyDeadline)) {
        if (stopPressed()) {
            return stopNow("STOP button pressed.");
        }
        String reply;
        if (!Read(reply)) {
            delay(1);
            continue;
        }
        unsigned int replyEvent = 0;
        if ((sscanf(reply.c_str(), "DONE,%u", &replyEvent) == 1 ||
        sscanf(reply.c_str(), "ALREADY_DONE,%u", &replyEvent) == 1) &&
        replyEvent == eventNumber) {
            return true;
        }
        if (sscanf(reply.c_str(), "BUSY,%u", &replyEvent) == 1) {
            return stopNow("The finger board was busy.");
        }
    }
    return stopNow("The finger board did not reply.");
}
void playPirateSong() {
    Send("STOP");
    delay(10);
    if (!homeLeft()) {
        return;
    }
    if (!moveToKey(PirateSong[0].leftKey)) {
        return;
    }
    unsigned long songStarted = millis();
    unsigned long songDelay = 0;
    Serial.println("Playing Fixed-position test with fixed positions.");
    for (int i = 0; i < PirateSongLength; i++) {
        const Pirate &event = PirateSong[i];
        if (!moveToKey(event.leftKey)) {
            return;
        }
        unsigned long eventTime =
        songStarted + event.startTime + songDelay;
        unsigned long now = millis();
        if (timeHasCome(now, eventTime)) {
            songDelay += now - eventTime;
        } else if (!waitUntil(eventTime)) {
            return;
        }
        if (!playPirateEvent(i)) {
            return;
        }
        if (!waitFor(FingerResetTime)) {
            return;
        }
    }
    motorOk();
    Serial.println("SONG COMPLETE");
}
void playSong() {
    if (SongChoice == 3) {
        playPirateSong();
        return;
    }
    if (SongChoice < 1 || SongChoice > 2) {
        Serial.println("Choose a song first.");
        return;
    }
    Send("STOP");
    delay(10);
    if (!homeLeft()) {
        return;
    }
    int firstPosition = choosePosition(0);
    if (!moveToKey(firstPosition)) {
        return;
    }
    unsigned long songStarted = millis();
    unsigned long songDelay = 0;
    Serial.println("Playing " + Songname() + ".");
    for (int i = 0; i < songLength(); i++) {
        Song event = getEvent(i);
        if (!eventFits(event, CurrentLeftKey)) {
            int newPosition = choosePosition(i);
            if (!moveToKey(newPosition)) {
                return;
            }
        }
        unsigned long eventTime =
        songStarted + event.startTime + songDelay;
        unsigned long now = millis();
        if (timeHasCome(now, eventTime)) {
            songDelay += now - eventTime;
        } else if (!waitUntil(eventTime)) {
            return;
        }
        if (!playEvent(i)) {
            return;
        }
        if (!waitFor(FingerResetTime)) {
            return;
        }
    }
    motorOk();
    Serial.println("SONG COMPLETE");
}
void setup() {
    Serial.begin(115200);
    pinMode(Start_PIN, INPUT_PULLUP);
    pinMode(Stop_PIN, INPUT_PULLUP);
    pinMode(LeftLimit_PIN, INPUT);
    pinMode(RightLimit_PIN, INPUT);
    pinMode(Step_PIN, OUTPUT);
    pinMode(Dir_PIN, OUTPUT);
    pinMode(Enable_PIN, OUTPUT);
    motorOk();
    Stepper.setMaxSpeed(MaxMoveSpeed);
    Stepper.setAcceleration(MoveAcceleration);
    Stepper.setMinPulseWidth(3);
    pinMode(Rs485_RE_PIN, OUTPUT);
    pinMode(Rs485_DE_PIN, OUTPUT);
    listenMode();
    Rs485.begin(9600, SERIAL_8N1, Rs485_RX_PIN, Rs485_TX_PIN);
    startWifiPage();
    Serial.println("Dynamic song master ready.");
    Serial.println("Type 1 for Dynamic test A.");
    Serial.println("Type 2 for Dynamic test B.");
    Serial.println("Type 3 for Fixed-position test.");
}
void loop() {
    Website();
    if (Serial.available()) {
        readSongChoice();
    }
    if (digitalRead(Start_PIN) == LOW) {
        if (SongChoice == 0) {
            Serial.println("Choose song 1, 2, or 3 first.");
        } else {
            playSong();
        }
        while (digitalRead(Start_PIN) == LOW) {
            delay(10);
        }
    }
}
