#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>

const int NUM_SENSORS = 4;

const int TRIG_PINS[NUM_SENSORS] = {2, 4, 6, 8};
const int ECHO_PINS[NUM_SENSORS] = {3, 5, 7, 9};
const int LED_PINS[NUM_SENSORS]  = {A0, A1, A2, A3};

// Audio track numbers on SD card (/mp3/0001.mp3 ... 0004.mp3)
const int VOICE_TRACKS[NUM_SENSORS] = {1, 2, 3, 4};

const float ALERT_DISTANCE_CM = 80.0;       // Adjust for cap wearers
const unsigned long ALERT_COOLDOWN_MS = 2500; // Prevent repeated voice spam
const unsigned long SENSOR_GAP_MS = 35;       // Avoid acoustic cross-talk

unsigned long lastSpokenMs[NUM_SENSORS] = {0, 0, 0, 0};

SoftwareSerial mp3Serial(10, 11); // RX, TX
DFRobotDFPlayerMini player;
bool audioReady = false;

float readDistanceCm(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  unsigned long duration = pulseIn(echoPin, HIGH, 25000UL); // ~4m timeout
  if (duration == 0) {
    return 999.0;
  }
  return (duration * 0.0343f) / 2.0f;
}

void setup() {
  Serial.begin(9600);
  mp3Serial.begin(9600);

  for (int i = 0; i < NUM_SENSORS; i++) {
    pinMode(TRIG_PINS[i], OUTPUT);
    pinMode(ECHO_PINS[i], INPUT);
    pinMode(LED_PINS[i], OUTPUT);
    digitalWrite(LED_PINS[i], LOW);
  }

  if (player.begin(mp3Serial)) {
    audioReady = true;
    player.setTimeOut(500);
    player.volume(25); // 0 to 30
  } else {
    Serial.println("DFPlayer Mini not detected; running LED/Serial mode.");
  }
}

void loop() {
  unsigned long now = millis();

  for (int i = 0; i < NUM_SENSORS; i++) {
    float distance = readDistanceCm(TRIG_PINS[i], ECHO_PINS[i]);
    bool detected = (distance > 2.0f && distance <= ALERT_DISTANCE_CM);

    digitalWrite(LED_PINS[i], detected ? HIGH : LOW);

    if (detected) {
      Serial.print("Zone ");
      Serial.print(i + 1);
      Serial.print(" obstacle at ");
      Serial.print(distance, 1);
      Serial.println(" cm");

      if (audioReady && (now - lastSpokenMs[i] >= ALERT_COOLDOWN_MS)) {
        player.playMp3Folder(VOICE_TRACKS[i]);
        lastSpokenMs[i] = now;
      }
    }

    delay(SENSOR_GAP_MS);
  }
}
