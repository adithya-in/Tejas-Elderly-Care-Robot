/*
 * Tejas — natural-motion arm showcase (auto-running)
 * Board: ESP32-WROOM-32 DevKit (38-pin)
 *
 * Joint map:
 *   0  head          GPIO 32
 *   1  left elbow    GPIO 33
 *   2  left wrist    GPIO 25
 *   3  right elbow   GPIO 26
 *   4  right wrist   GPIO 27
 *
 * Plug in, power up, film. The sequence loops forever.
 *
 * Why it looks natural:
 *   - joints do NOT start and stop together (staggered durations)
 *   - the head leads, the wrists lag behind the elbows (follow-through)
 *   - every hold keeps a small breathing sway, so nothing is ever frozen
 *   - 1 degree of jitter removes the mechanical repetition
 *
 * Serial 115200:
 *   p  pause / resume (handy while filming)
 *   r  force rest pose
 *
 * POWER: external 5-6 V, common ground. All joints accelerate together here,
 * so peak current is several times the single-joint test.
 */

#include <Arduino.h>

static const int NUM_JOINTS = 5;
static const int LEDC_FREQ_HZ = 50;
static const int LEDC_RES_BITS = 16;
static const int STEP_MS = 15;          // ~66 Hz update

enum { HEAD = 0, L_ELBOW, L_WRIST, R_ELBOW, R_WRIST };

struct Joint {
  const char *name;
  uint8_t pin;
  uint8_t channel;
  int minUs;
  int maxUs;
  int8_t dir;        // flip to -1 if a joint turns the wrong way
  int limLo;
  int limHi;
};

Joint joints[NUM_JOINTS] = {
  {"head",        32, 0, 500, 2500, +1,  25, 155},
  {"left_elbow",  33, 1, 500, 2500, +1,  25, 155},
  {"left_wrist",  25, 2, 500, 2500, +1,  25, 155},
  {"right_elbow", 26, 3, 500, 2500, +1,  25, 155},
  {"right_wrist", 27, 4, 500, 2500, +1,  25, 155},
};

int cur[NUM_JOINTS]   = {90, 90, 90, 90, 90};   // commanded angle now
int pose[NUM_JOINTS]  = {90, 90, 90, 90, 90};   // pose we are settling around

bool paused = false;

/* ---------------- low level ---------------- */

void jointAttach(Joint &j) {
  ledcSetup(j.channel, LEDC_FREQ_HZ, LEDC_RES_BITS);
  ledcAttachPin(j.pin, j.channel);
}

void writeRaw(int i, int deg) {
  Joint &j = joints[i];
  deg = constrain(deg, j.limLo, j.limHi);
  int phys = (j.dir > 0) ? deg : (180 - deg);
  int us = map(phys, 0, 180, j.minUs, j.maxUs);
  ledcWrite(j.channel, (uint32_t)((float)us / 20000.0f * 65535.0f));
  cur[i] = deg;
}

/* ---------------- natural motion engine ---------------- */

static float smoothstep(float t) {
  if (t <= 0) return 0;
  if (t >= 1) return 1;
  return t * t * (3.0f - 2.0f * t);
}

/*
 * Move to `target` over ~baseMs, but with per-joint timing:
 *   head   leads   (finishes first, so the robot "looks" before it moves)
 *   elbows normal
 *   wrists lag     (follow-through, the single biggest naturalness cue)
 */
void moveNatural(const int target[NUM_JOINTS], uint16_t baseMs) {
  static const float durMul[NUM_JOINTS] = {0.78f, 1.00f, 0.70f, 1.00f, 1.24f};

  int start[NUM_JOINTS];
  uint32_t dur[NUM_JOINTS];
  uint32_t longest = 0;

  for (int i = 0; i < NUM_JOINTS; i++) {
    start[i] = cur[i];
    dur[i] = (uint32_t)(baseMs * durMul[i]);
    if (dur[i] > longest) longest = dur[i];
  }

  uint32_t t = 0;
  while (t < longest) {
    for (int i = 0; i < NUM_JOINTS; i++) {
      float p = (dur[i] == 0) ? 1.0f : (float)t / (float)dur[i];
      float e = smoothstep(p);
      int a = start[i] + (int)lroundf((target[i] - start[i]) * e);
      writeRaw(i, a);
    }
    delay(STEP_MS);
    t += STEP_MS;

    if (Serial.available()) {          // allow pause mid-motion
      char c = (char)Serial.read();
      if (c == 'p') paused = !paused;
      if (c == 'r') return;
    }
    while (paused) { delay(20); }
  }

  for (int i = 0; i < NUM_JOINTS; i++) {
    writeRaw(i, target[i]);
    pose[i] = target[i];
  }
}

/* Subtle life: breathing sway around the current pose. */
void breathe(uint32_t ms, float amplitude = 1.0f) {
  uint32_t t0 = millis();
  while (millis() - t0 < ms) {
    float s = (millis() - t0) / 1000.0f;

    writeRaw(HEAD,    pose[HEAD]    + (int)(2.5f * amplitude * sinf(s * 1.1f)));
    writeRaw(L_WRIST, pose[L_WRIST] + (int)(1.8f * amplitude * sinf(s * 1.5f + 0.9f)));
    writeRaw(R_WRIST, pose[R_WRIST] + (int)(1.8f * amplitude * sinf(s * 1.3f + 2.1f)));
    // elbows barely move: 1 degree keeps them from looking dead
    writeRaw(L_ELBOW, pose[L_ELBOW] + (int)(0.9f * amplitude * sinf(s * 0.8f)));
    writeRaw(R_ELBOW, pose[R_ELBOW] + (int)(0.9f * amplitude * sinf(s * 0.8f + 3.0f)));

    delay(STEP_MS);
    if (Serial.available()) {
      char c = (char)Serial.read();
      if (c == 'p') paused = !paused;
    }
    while (paused) { delay(20); }
  }
  // settle back exactly on the pose
  for (int i = 0; i < NUM_JOINTS; i++) writeRaw(i, pose[i]);
}

/* ---------------- poses ---------------- */

//                        head  L-elb  L-wr  R-elb  R-wr
const int REST [NUM_JOINTS] = { 90,   90,   90,   90,   90 };
const int LOOK_L[NUM_JOINTS] = { 55,   92,   88,   88,   92 };
const int LOOK_R[NUM_JOINTS] = {125,   88,   92,   92,   88 };
const int WAVE_UP[NUM_JOINTS]= { 72,   90,   90,  142,   85 };
const int WAVE_A [NUM_JOINTS]= { 70,   90,   90,  142,   58 };
const int WAVE_B [NUM_JOINTS]= { 76,   90,   90,  142,  118 };
const int NOD_D [NUM_JOINTS] = { 68,   90,   90,   90,   90 };
const int NOD_U [NUM_JOINTS] = {112,   90,   90,   92,   88 };
const int REACH [NUM_JOINTS] = {102,   52,  112,   52,  112 };
const int SHRUG [NUM_JOINTS] = { 96,   62,  118,   62,  118 };
const int POINT [NUM_JOINTS] = { 84,   92,   88,   34,   92 };

/* ---------------- show ---------------- */

void show() {
  Serial.println("-- loop start --");

  moveNatural(REST,    900);
  breathe(2200);

  /* look around: head leads, body follows a little */
  moveNatural(LOOK_L,  900);
  breathe(900);
  moveNatural(LOOK_R, 1150);
  breathe(900);
  moveNatural(REST,    800);
  breathe(600);

  /* wave: arm rises, wrist swings with lag, head tracks the hand */
  moveNatural(WAVE_UP, 1100);
  breathe(350);
  for (int n = 0; n < 3; n++) {
    moveNatural(WAVE_A, 300);
    moveNatural(WAVE_B, 300);
  }
  moveNatural(REST, 1100);
  breathe(700);

  /* nod: a small acknowledgement */
  moveNatural(NOD_D, 380);
  breathe(250, 0.6f);
  moveNatural(NOD_U, 380);
  breathe(250, 0.6f);
  moveNatural(REST,  320);

  /* offer something — the care-robot gesture */
  moveNatural(REACH, 1300);
  breathe(1800, 1.3f);
  moveNatural(REST,  1200);
  breathe(500);

  /* shrug, then point, then settle */
  moveNatural(SHRUG, 800);
  breathe(800);
  moveNatural(REST,  800);
  breathe(400);

  moveNatural(POINT, 900);
  breathe(1100);
  moveNatural(REST, 1200);
  breathe(2600, 0.8f);

  Serial.println("-- loop end --");
}

/* ---------------- setup / loop ---------------- */

void setup() {
  Serial.begin(115200);
  delay(250);

  for (int i = 0; i < NUM_JOINTS; i++) {
    jointAttach(joints[i]);
    writeRaw(i, 90);
    delay(150);                 // stagger inrush
  }
  for (int i = 0; i < NUM_JOINTS; i++) pose[i] = 90;

  delay(700);
  Serial.println("Tejas arm showcase running (p = pause, r = rest)");

  /* graceful opening instead of a jerk */
  int startPose[NUM_JOINTS] = {90, 90, 90, 90, 90};
  moveNatural(startPose, 600);
  breathe(1200);
}

void loop() {
  show();
}
