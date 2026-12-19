/*
 * Tejas — 5-servo test rig
 * Board: ESP32-WROOM-32 DevKit (38-pin)
 *
 * Joint map (consecutive on the left header):
 *   1  head          GPIO 32
 *   2  left elbow    GPIO 33   (bicep -> forearm)
 *   3  left wrist    GPIO 25   (rotation)
 *   4  right elbow   GPIO 26
 *   5  right wrist   GPIO 27
 *
 * Uses the ESP32 LEDC peripheral directly — no servo library dependency.
 * 50 Hz, 16-bit resolution, 500-2500 us pulse.
 *
 * POWER: servos must be on an external 5-6 V supply with a COMMON GROUND
 * to the ESP32. Do not power them from VIN or the 3V3 pin.
 *
 * Serial 115200. Commands:
 *   1-5  sweep that joint       a  sweep all joints
 *   c    centre all joints      p  print pin map
 *   m    set min (0 deg)        x  set max (180 deg)
 */

#include <Arduino.h>

static const int NUM_JOINTS = 5;
static const int LEDC_FREQ_HZ = 50;
static const int LEDC_RES_BITS = 16;

struct Joint {
  const char *name;
  uint8_t pin;
  uint8_t channel;
  int minUs;
  int maxUs;
};

Joint joints[NUM_JOINTS] = {
  {"head",        32, 0, 500, 2500},
  {"left_elbow",  33, 1, 500, 2500},
  {"left_wrist",  25, 2, 500, 2500},
  {"right_elbow", 26, 3, 500, 2500},
  {"right_wrist", 27, 4, 500, 2500},
};

/* ---------- low-level ---------- */

void jointAttach(Joint &j) {
  ledcSetup(j.channel, LEDC_FREQ_HZ, LEDC_RES_BITS);
  ledcAttachPin(j.pin, j.channel);
}

void jointWriteUs(Joint &j, int us) {
  us = constrain(us, j.minUs, j.maxUs);
  // 20 ms period, 16-bit duty
  uint32_t duty = (uint32_t)((float)us / 20000.0f * 65535.0f);
  ledcWrite(j.channel, duty);
}

void jointWriteDeg(Joint &j, int deg) {
  deg = constrain(deg, 0, 180);
  int us = map(deg, 0, 180, j.minUs, j.maxUs);
  jointWriteUs(j, us);
}

/* ---------- actions ---------- */

void centreAll() {
  for (int i = 0; i < NUM_JOINTS; i++) jointWriteDeg(joints[i], 90);
  Serial.println("all joints -> 90 deg");
}

void printMap() {
  Serial.println();
  Serial.println("  #  joint          GPIO  channel");
  Serial.println("  -  -------------- ----  -------");
  for (int i = 0; i < NUM_JOINTS; i++) {
    Serial.printf("  %d  %-14s %-4d  %d\n",
                  i + 1, joints[i].name, joints[i].pin, joints[i].channel);
  }
  Serial.println();
  Serial.println("  commands: 1-5 sweep | a all | c centre | p map | m min | x max");
  Serial.println();
}

void sweepJoint(int idx) {
  Joint &j = joints[idx];
  Serial.printf("sweeping %s (GPIO %d)\n", j.name, j.pin);

  for (int d = 45; d <= 135; d += 3) { jointWriteDeg(j, d); delay(15); }
  for (int d = 135; d >= 45; d -= 3) { jointWriteDeg(j, d); delay(15); }

  jointWriteDeg(j, 90);
  Serial.printf("%s done\n", j.name);
}

/* ---------- setup / loop ---------- */

void setup() {
  Serial.begin(115200);
  delay(300);

  Serial.println();
  Serial.println("=== Tejas 5-servo test rig ===");

  for (int i = 0; i < NUM_JOINTS; i++) {
    jointAttach(joints[i]);
    jointWriteDeg(joints[i], 90);   // safe centre before anything moves
  }
  delay(600);

  printMap();
  Serial.println("ready.");
}

void loop() {
  if (!Serial.available()) return;

  char c = (char)Serial.read();

  switch (c) {
    case '1': case '2': case '3': case '4': case '5':
      sweepJoint(c - '1');
      break;

    case 'a':
      for (int i = 0; i < NUM_JOINTS; i++) sweepJoint(i);
      break;

    case 'c':
      centreAll();
      break;

    case 'p':
      printMap();
      break;

    case 'm': {
      int us = Serial.parseInt();
      if (us >= 300 && us <= 1500) {
        for (int i = 0; i < NUM_JOINTS; i++) joints[i].minUs = us;
        Serial.printf("min pulse set to %d us\n", us);
      } else {
        Serial.println("usage: m1500  (300..1500)");
      }
      break;
    }

    case 'x': {
      int us = Serial.parseInt();
      if (us >= 1500 && us <= 3000) {
        for (int i = 0; i < NUM_JOINTS; i++) joints[i].maxUs = us;
        Serial.printf("max pulse set to %d us\n", us);
      } else {
        Serial.println("usage: x2500  (1500..3000)");
      }
      break;
    }

    case '\n': case '\r':
      break;

    default:
      Serial.printf("unknown command '%c'\n", c);
      break;
  }
}
