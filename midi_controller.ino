#include <Arduino.h>
// ===============================
// MIDI / VECOVEN CONFIG
// ===============================
const byte MIDI_CHANNEL = 6; // Channel 7 (0-based)

// ===============================
// CD4067 MUX CONFIG
// ===============================
const byte muxPins[4] = {2, 3, 4, 5}; // S0, S1, S2, S3
const byte muxSignalPin = A0;

// ===============================
// KNOB STRUCT
// ===============================
struct Knob {
  byte muxChannel; // 0–15
  byte nrpnMSB;
  byte nrpnLSB;
  int lastValue;
};

// ===============================
// KNOB DEFINITIONS
// Edit NRPN LSBs to match Vecoven docs
// ===============================
Knob knobs[] = {
  {0, 0, 9, -1}, // 1 – VCF Cutoff
  {1, 0, 1, -1}, // 2 – Resonance
  {2, 0, 32, -1}, // 3 – Env Amount
  {3, 0, 18, -1}, // 4 – LFO Rate
  {4, 0, 25, -1}, // 5 – LFO Depth
  {5, 0, 22, -1}, // 6 – DCO PWM
  {6, 0, 24, -1}, // 7 – DCO Range
  {7, 0, 23, -1}, // 8 – Chorus
  // Add more up to 15 if desired
};

const int NUM_KNOBS = sizeof(knobs) / sizeof(knobs[0]);

// ===============================
// SETUP
// ===============================
void setup() {
  Serial.begin(31250); // MIDI baud rate

  // Mux select pins
  for (int i = 0; i < 4; i++) {
    pinMode(muxPins[i], OUTPUT);
    digitalWrite(muxPins[i], LOW);
  }
}

// ===============================
// MAIN LOOP
// ===============================
void loop() {
  for (int i = 0; i < NUM_KNOBS; i++) {
    readKnob(i);
  }
}

// ===============================
// READ ONE KNOB
// ===============================
void readKnob(int index) {
  Knob &k = knobs[index];

  setMuxChannel(k.muxChannel);
  delayMicroseconds(5); // let mux settle

  int raw = analogRead(muxSignalPin);
  int value = map(raw, 0, 1023, 0, 127);

  // Deadband to avoid jitter
  if (abs(value - k.lastValue) >= 2) {
    sendNRPN(k.nrpnMSB, k.nrpnLSB, value);
    k.lastValue = value;
  }
}

// ===============================
// SELECT CD4067 CHANNEL
// ===============================
void setMuxChannel(byte channel) {
  for (int i = 0; i < 4; i++) {
    digitalWrite(muxPins[i], (channel >> i) & 1);
  }
}

// ===============================
// SEND VECOVEN NRPN (7-bit)
// ===============================
void sendNRPN(byte msb, byte lsb, byte value) {
  byte status = 0xB0 | MIDI_CHANNEL;

  // Select parameter
  Serial.write(status); Serial.write(99); Serial.write(msb);
  Serial.write(status); Serial.write(98); Serial.write(lsb);

  // Send value
  Serial.write(status); Serial.write(6); Serial.write(value);

  // Reset
  Serial.write(status); Serial.write(100); Serial.write(127);
  Serial.write(status); Serial.write(101); Serial.write(127);
}

