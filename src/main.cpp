#include <Arduino.h>
#include <MIDI.h>

// MIDI auf HardwareSerial (Pin 0 = RX, Pin 1 = TX)
MIDI_CREATE_INSTANCE(HardwareSerial, Serial, MIDI);

// Konstanten
const int ledPin = LED_BUILTIN;  // Eingebaute LED (Pin 13 auf UNO)
const int buttonPin = 2;          // Taster an Pin 2 (GND schalten)

// Puffer für die letzte Note On/Off Meldung
char lastNoteMsg[32] = "";

// Entprellung für den Taster
unsigned long lastButtonPress = 0;
const unsigned long debounceDelay = 100; // 100ms Entprellzeit

// Forward declaration der Callback-Funktionen
void handleNoteOn(byte channel, byte pitch, byte velocity);
void handleNoteOff(byte channel, byte pitch, byte velocity);
const char* noteName(byte note);

void setup() {
  // Serial für MIDI auf 31250 Baud
  Serial.begin(31250);

  // LED-Pin als Ausgang
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);

  // Taster-Pin als Eingang mit Pull-up (Taster gegen GND)
  pinMode(buttonPin, INPUT_PULLUP);

  // MIDI-Callbacks registrieren
  MIDI.setHandleNoteOn(handleNoteOn);
  MIDI.setHandleNoteOff(handleNoteOff);

  // MIDI initialisieren
  MIDI.begin(MIDI_CHANNEL_OMNI);
}

void loop() {
  // Eingehende MIDI-Nachrichten verarbeiten
  MIDI.read();

  // Taster abfragen (LOW = gedrückt, weil INPUT_PULLUP)
  if (digitalRead(buttonPin) == LOW) {
    // Entprellen
    unsigned long now = millis();
    if (now - lastButtonPress >= debounceDelay) {
      lastButtonPress = now;

      // Kurz warten, damit der Taster sicher entprellt ist
      delay(50);

      // Nochmal prüfen, ob der Taster wirklich gedrückt ist
      if (digitalRead(buttonPin) == LOW) {
        // Jetzt Serial auf 115200 umschalten und den String ausgeben
        Serial.end();
        Serial.begin(115200);
        Serial.println("");
        Serial.println("=== MIDI Debug ===");
        Serial.println(lastNoteMsg);
        Serial.println("==================");
        Serial.end();
        Serial.begin(31250);

        // Kurz warten, bis der Taster losgelassen wurde
        while (digitalRead(buttonPin) == LOW) {
          delay(10);
        }
      }
    }
  }
}

// Callback: Note On
void handleNoteOn(byte channel, byte pitch, byte velocity) {
  digitalWrite(ledPin, HIGH);

  // Letzte Note On Meldung speichern
  snprintf(lastNoteMsg, sizeof(lastNoteMsg),
           "ON  Ch:%d Note:%d (%s) Vel:%d",
           channel, pitch, noteName(pitch), velocity);
}

// Callback: Note Off
void handleNoteOff(byte channel, byte pitch, byte velocity) {
  digitalWrite(ledPin, LOW);

  // Letzte Note Off Meldung speichern
  snprintf(lastNoteMsg, sizeof(lastNoteMsg),
           "OFF Ch:%d Note:%d (%s) Vel:%d",
           channel, pitch, noteName(pitch), velocity);
}

// Hilfsfunktion: MIDI-Note (0-127) in Notennamen mit Oktave umwandeln
const char* noteName(byte note) {
  const char* notes[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  static char buffer[12];
  int octave = (note / 12) - 1;
  int noteIndex = note % 12;
  sprintf(buffer, "%s%d", notes[noteIndex], octave);
  return buffer;
}
