/*
 * Tejas — coordinated arm demo
 * Board: ESP32-WROOM-32 DevKit (38-pin)
 *
 * Same joint map as the test rig:
 *   0  head          GPIO 32
 *   1  left elbow    GPIO 33
 *   2  left wrist    GPIO 25
 *   3  right elbow   GPIO 26
 *   4  right wrist   GPIO 27
 *
 * NEW: all joints move together, smoothly interpolated between named poses.
 *
 * Serial 115200. Commands:
 *   d  full demo        w  wave        e  reach (offer)
 *   t  point            n  nod         s  shrug
 *   g  greet            r  rest        c  centre
 *   1-5 single joint sweep              h  help
 *
 * POWER: external 5-6 V supply, common ground with the ESP32.
 * Do not drive five servos from USB.
 */

#include <Arduino.h>

/* ---------------- configuration ---------------- */

static const int NUM_JOINTS = 5;
static const int LEDC_FREQ_HZ = 50;
static const int LEDC_RES_BITS = 16;
static const int STEP_MS = 20;          // 50 Hz update, matches servo frame

enum { HEAD = 0, L_ELBOW, L_WRIST, R_ELBOW, R_WRIST };

struct Joint {
  const char *name;
  uint8_t pin;
  uint8_t channel;
  int minUs;
  int maxUs;
  int8_t dir;        // +1 or -1: flip if a joint turns the wrong way
  int limLo;         // mechanical soft limit, degrees
  int limHi;
};

Joint joints[NUM_JOINTS] = {
  {"head",        32, 0, 500, 2500, +1,  20, 160},
  {"left_elbow",  33, 1, 500, 2500, +1,  20, 160},
  {"left_wrist",  25, 2, 500, 2500, +1,  20, 160},
  {"right_elbow", 26, 3, 500, 2500, +1,  20, 160},
  {"right_wrist", 27, 4, 500, 2500, +1,  20, 160},
};

/* current logical angle of each joint */
int cur[NUM_JOINTS] = {90, 90, 90, 90, 90};

/* ---------------- low level ---------------- */

void jointAttach(Joint &j) {
  ledcSetup(j.channel, LEDC_FREQ_HZ, LEDC_RES_BITS);
  ledcAttachPin(j.pin, j.channel);
}

void jointWriteDeg(int i, int deg) {
  Joint &j = joints[i];
  deg = constrain(deg, j.limLo, j.limHi);

  int phys = (j.dir > 0) ? deg : (180 - deg);
  int us = map(phys, 0, 180, j.minUs, j.maxUs);

  uint32_t duty = (uint32_t)((float)us / 20000.0f * 65535.0f);
  ledcWrite(j.channel, duty);

  cur[i] = deg;
}

/* ---------------- smooth motion ---------------- */

/* Move every joint to `target` over `durationMs`, with ease-in-out. */
void moveTo(const int target[NUM_JOINTS], uint32_t durationMs) {
  int start[NUM_JOINTS];
  for (int i = 0; i < NUM_JOINTS; i++) start[i] = cur[i];

  uint32_t steps = durationMs / STEP_MS;
  if (steps < 1) steps = 1;

  for (uint32_t s = 1; s <= steps; s++) {
    float t = (float)s / (float)steps;
    float e = t * t * (3.0f - 2.0f * t);        // smoothstep

    for (int i = 0; i < NUM_JOINTS; i++) {
      int a = start[i] + (int)lroundf((target[i] - start[i]) * e);
      jointWriteDeg(i, a);
    }
    delay(STEP_MS);
  }
}

void hold(uint32_t ms) { delay(ms); }

/* ---------------- poses ---------------- */

//                 head  L-elb  L-wr  R-elb  R-wr
const int POSE_REST [NUM_JOINTS] = { 90,   90,   90,   90,   90 };
const int POSE_REACH[NUM_JOINTS] = {105,   50,  115,   50,  115 };
const int POSE_POINT[NUM_JOINTS] = { 85,   90,   90,   30,   90 };
const int POSE_SHRUG[NUM_JOINTS] = { 95,   60,  120,   60,  120 };
const int POSE_WAVE [NUM_JOINTS] = { 72,   90,   90,  150,   90 };
const int POSE_NOD_D[NUM_JOINTS] = { 70,   90,   90,   90,   90 };
const int POSE_NOD_U[NUM_JOINTS] = {110,   90,   90,   90,   90 };

/* ---------------- gestures ---------------- */

void gRest()  { Serial.println("rest");  moveTo(POSE_REST,  700); }

void gNod() {
  Serial.println("nod");
  moveTo(POSE_NOD_D, 350);
  hold(120);
  moveTo(POSE_NOD_U, 350);
  hold(120);
  moveTo(POSE_REST,  300);
}

void gShrug() {
  Serial.println("shrug");
  moveTo(POSE_SHRUG, 500);
  hold(400);
  moveTo(POSE_REST,  500);
}

void gPoint() {
  Serial.println("point");
  moveTo(POSE_POINT, 600);
  hold(700);
  moveTo(POSE_REST,  600);
}

void gReach() {
  Serial.println("reach (offering)");
  moveTo(POSE_REACH, 800);
  hold(1200);
  moveTo(POSE_REST,  800);
}

void gWave() {
  Serial.println("wave");
  moveTo(POSE_WAVE, 800);
  hold(150);

  for (int n = 0; n < 3; n++) {
    int a[NUM_JOINTS];
    for (int i = 0; i < NUM_JOINTS; i++) a[i] = cur[i];
    a[R_WRIST] = 55;
    a[HEAD] = 68;
    moveTo(a, 240);

    for (int i = 0; i < NUM_JOINTS; i++) a[i] = cur[i];
    a[R_WRIST] = 125;
    a[HEAD] = 78;
    moveTo(a, 240);
  }

  moveTo(POSE_REST, 700);
}

void gGreet() {
  Serial.println("greet");
  gNod();
  hold(200);
  gWave();
}

void gDemo() {
  Serial.println("=== coordinated demo ===");
  gRest();   hold(300);
  gNod();    hold(300);
  gShrug();  hold(300);
  gReach();  hold(400);
  gPoint();  hold(300);
  gGreet();  hold(400);
  gRest();
  Serial.println("=== demo complete ===");
}

/* single-joint sweep, kept from the test rig */
void sweepJoint(int idx) {
  Serial.printf("sweeping %s (GPIO %d)\n", joints[idx].name, joints[idx].pin);
  for (int d = 45; d <= 135; d += 3) { jointWriteDeg(idx, d); delay(15); }
  for (int d = 135; d >= 45; d -= 3) { jointWriteDeg(idx, d); delay(15); }
  jointWriteDeg(idx, 90);
  Serial.printf("%s done\n", joints[idx].name);
}

void printHelp() {
  Serial.println();
  Serial.println("  d  full demo        w  wave         e  reach");
  Serial.println("  t  point            n  nod          s  shrug");
  Serial.println("  g  greet            r  rest         c  centre");
  Serial.println("  1-5 single joint    h  this help");
  Serial.println();
}

/* ---------------- setup / loop ---------------- */

void setup() {
  Serial.begin(115200);
  delay(300);

  Serial.println();
  Serial.println("=== Tejas coordinated arm demo ===");

  for (int i = 0; i < NUM_JOINTS; i++) {
    jointAttach(joints[i]);
    jointWriteDeg(i, 90);
    delay(120);   // stagger power-on draw
  }

  delay(500);
  Serial.println("all joints at 90 deg, ready");
  printHelp();
}

void loop() {
  if (!Serial.available()) return;

  char c = (char)Serial.read();
  switch (c) {
    case 'd': gDemo();  break;
    case 'w': gWave();  break;
    case 'e': gReach(); break;
    case 't': gPoint(); break;
    case 'n': gNod();   break;
    case 's': gShrug(); break;
    case 'g': gGreet(); break;
    case 'r': gRest();  break;

    case 'c': {
      int a[NUM_JOINTS] = {90, 90, 90, 90, 90};
      Serial.println("centre");
      moveTo(a, 600);
      break;
    }

    case '1': case '2': case '3': case '4': case '5':
      sweepJoint(c - '1');
      break;

    case 'h': printHelp(); break;
    case '\n': case '\r': break;

    default:
      Serial.printf("unknown '%c' (h for help)\n", c);
      break;
  }
}
