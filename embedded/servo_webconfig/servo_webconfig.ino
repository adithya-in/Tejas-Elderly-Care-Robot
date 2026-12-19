/*
 * Tejas — Wi-Fi servo configurator + sequence builder
 * Board: ESP32-WROOM-32 DevKit (38-pin)
 *
 * Joints (fixed pins):
 *   0 head         GPIO 32
 *   1 left elbow   GPIO 33
 *   2 left wrist   GPIO 25
 *   3 right elbow  GPIO 26
 *   4 right wrist  GPIO 27
 *
 * Connects to Wi-Fi "Tejas-Servo" / "tejas1234", then open:
 *   http://192.168.4.1
 *
 * Features
 *   - per-joint: name, pulse min/max, reverse, soft limits, test slider
 *   - capture poses into a sequence, set move time + hold per step
 *   - play / loop / stop
 *   - everything saved to NVS, survives power cycles
 *
 * POWER: external 5-6 V for the servos, common ground with the ESP32.
 */

#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <math.h>

/* ---------------- hardware ---------------- */

static const int NJ = 5;
static const int MAX_STEPS = 24;
static const int LEDC_FREQ_HZ = 50;
static const int LEDC_RES_BITS = 16;

enum { HEAD = 0, L_ELBOW, L_WRIST, R_ELBOW, R_WRIST };

struct Joint {
  char     name[16];
  uint8_t  pin;
  uint8_t  channel;
  uint16_t minUs;
  uint16_t maxUs;
  int8_t   dir;      // +1 or -1
  int16_t  lo;
  int16_t  hi;
};

Joint joints[NJ] = {
  {"head",        32, 0, 500, 2500, +1, 25, 155},
  {"left elbow",  33, 1, 500, 2500, +1, 25, 155},
  {"left wrist",  25, 2, 500, 2500, +1, 25, 155},
  {"right elbow", 26, 3, 500, 2500, +1, 25, 155},
  {"right wrist", 27, 4, 500, 2500, +1, 25, 155},
};

/* ---------------- motion state ---------------- */

struct Axis {
  int      cur;       // logical angle now
  int      from;
  int      to;
  uint32_t t0;
  uint32_t dur;
  bool     active;
} ax[NJ];

struct Step {
  int      ang[NJ];
  uint16_t dur;
  uint16_t hold;
};

Step steps[MAX_STEPS];
int  stepCount = 0;

bool     playing = false;
bool     looping = false;
int      playIdx = 0;
uint32_t stepStart = 0;

Preferences prefs;
WebServer   server(80);

/* ---------------- servo output ---------------- */

static void attachAll() {
  for (int i = 0; i < NJ; i++) {
    ledcSetup(joints[i].channel, LEDC_FREQ_HZ, LEDC_RES_BITS);
    ledcAttachPin(joints[i].pin, joints[i].channel);
  }
}

static void writeDeg(int i, int deg) {
  Joint &j = joints[i];
  deg = constrain(deg, j.lo, j.hi);
  int phys = (j.dir > 0) ? deg : (180 - deg);
  int us = map(phys, 0, 180, j.minUs, j.maxUs);
  ledcWrite(j.channel, (uint32_t)((float)us / 20000.0f * 65535.0f));
  ax[i].cur = deg;
}

static void moveAll(const int target[NJ], uint32_t dur) {
  uint32_t now = millis();
  for (int i = 0; i < NJ; i++) {
    ax[i].from   = ax[i].cur;
    ax[i].to     = constrain(target[i], joints[i].lo, joints[i].hi);
    ax[i].t0     = now;
    ax[i].dur    = (dur < 20) ? 20 : dur;
    ax[i].active = true;
  }
}

static void centreAll(uint32_t dur) {
  int t[NJ] = {90, 90, 90, 90, 90};
  moveAll(t, dur);
}

static float smoothstep(float t) {
  if (t <= 0) return 0;
  if (t >= 1) return 1;
  return t * t * (3.0f - 2.0f * t);
}

/* ---------------- persistence ---------------- */

static void saveConfig() {
  DynamicJsonDocument d(1024);
  JsonArray arr = d.createNestedArray("j");
  for (int i = 0; i < NJ; i++) {
    JsonObject o = arr.createNestedObject();
    o["n"]  = joints[i].name;
    o["mn"] = joints[i].minUs;
    o["mx"] = joints[i].maxUs;
    o["d"]  = joints[i].dir;
    o["lo"] = joints[i].lo;
    o["hi"] = joints[i].hi;
  }
  String s;
  serializeJson(d, s);
  prefs.putString("cfg", s);
}

static void loadConfig() {
  String s = prefs.getString("cfg", "");
  if (!s.length()) return;

  DynamicJsonDocument d(1024);
  if (deserializeJson(d, s)) return;

  JsonArray arr = d["j"];
  if (arr.isNull()) return;

  for (int i = 0; i < NJ && i < (int)arr.size(); i++) {
    JsonObject o = arr[i];
    const char *n = o["n"] | "";
    if (strlen(n)) { strncpy(joints[i].name, n, 15); joints[i].name[15] = 0; }
    joints[i].minUs = o["mn"] | joints[i].minUs;
    joints[i].maxUs = o["mx"] | joints[i].maxUs;
    joints[i].dir   = (o["d"] | joints[i].dir) < 0 ? -1 : 1;
    joints[i].lo    = o["lo"] | joints[i].lo;
    joints[i].hi    = o["hi"] | joints[i].hi;
  }
}

static void saveSeq() {
  DynamicJsonDocument d(4096);
  JsonArray arr = d.createNestedArray("s");
  for (int i = 0; i < stepCount; i++) {
    JsonObject o = arr.createNestedObject();
    JsonArray a = o.createNestedArray("a");
    for (int k = 0; k < NJ; k++) a.add(steps[i].ang[k]);
    o["d"] = steps[i].dur;
    o["h"] = steps[i].hold;
  }
  String s;
  serializeJson(d, s);
  prefs.putString("seq", s);
}

static void loadSeq() {
  stepCount = 0;
  String s = prefs.getString("seq", "");
  if (!s.length()) return;

  DynamicJsonDocument d(4096);
  if (deserializeJson(d, s)) return;

  JsonArray arr = d["s"];
  if (arr.isNull()) return;

  for (JsonObject o : arr) {
    if (stepCount >= MAX_STEPS) break;
    JsonArray a = o["a"];
    for (int k = 0; k < NJ && k < (int)a.size(); k++)
      steps[stepCount].ang[k] = a[k] | 90;
    steps[stepCount].dur  = o["d"] | 800;
    steps[stepCount].hold = o["h"] | 0;
    stepCount++;
  }
}

static void loadDefaults() {
  stepCount = 0;
  int poses[4][NJ] = {
    { 90,  90,  90,  90,  90 },
    { 72,  90,  90, 142,  85 },
    { 90,  90,  90,  90,  90 },
    {102,  52, 112,  52, 112 },
  };
  uint16_t durs[4] = {900, 1000, 900, 1000};
  for (int i = 0; i < 4; i++) {
    for (int k = 0; k < NJ; k++) steps[i].ang[k] = poses[i][k];
    steps[i].dur  = durs[i];
    steps[i].hold = 400;
    stepCount++;
  }
}

/* ---------------- player ---------------- */

static void startStep(int idx) {
  if (idx < 0 || idx >= stepCount) return;
  moveAll(steps[idx].ang, steps[idx].dur);
  stepStart = millis();
}

static void play(bool loop) {
  if (stepCount == 0) return;
  playing = true;
  looping = loop;
  playIdx = 0;
  startStep(0);
}

static void stopPlay() { playing = false; }

static void updatePlayer() {
  if (!playing || stepCount == 0) return;
  uint32_t need = (uint32_t)steps[playIdx].dur + steps[playIdx].hold;
  if (millis() - stepStart < need) return;

  playIdx++;
  if (playIdx >= stepCount) {
    if (looping) playIdx = 0;
    else { playing = false; return; }
  }
  startStep(playIdx);
}

/* ---------------- web UI ---------------- */

static const char PAGE[] PROGMEM = R"HTML(<!doctype html>
<html><head><meta charset=utf-8>
<meta name=viewport content="width=device-width,initial-scale=1,maximum-scale=1">
<title>Tejas Servos</title>
<style>
:root{--bg:#0e1319;--card:#171e27;--line:#27313d;--txt:#e6edf3;--dim:#8b98a5;--acc:#4ea1ff;--ok:#3fb950;--bad:#f85149}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
body{margin:0;font:15px/1.45 -apple-system,Segoe UI,Roboto,sans-serif;background:var(--bg);color:var(--txt)}
header{position:sticky;top:0;z-index:5;padding:12px 14px;background:#0b1016;border-bottom:1px solid var(--line);display:flex;justify-content:space-between;align-items:center}
h1{font-size:15px;margin:0;letter-spacing:.2px}
.wrap{padding:12px;max-width:720px;margin:0 auto;padding-bottom:40px}
.card{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:12px;margin-bottom:12px}
h2{font-size:12px;text-transform:uppercase;letter-spacing:.08em;color:var(--dim);margin:0 0 10px}
.j{border-top:1px solid var(--line);padding:10px 0}
.j:first-of-type{border-top:0;padding-top:0}
.jt{display:flex;justify-content:space-between;align-items:center;margin-bottom:6px}
.jt b{font-size:14px}
.g{display:flex;gap:8px;align-items:center;flex-wrap:wrap;font-size:12px;color:var(--dim)}
input[type=number],input[type=text]{background:#0b1016;border:1px solid var(--line);color:var(--txt);border-radius:8px;padding:7px 8px;width:72px;font-size:14px}
input[type=text]{width:110px}
input[type=range]{-webkit-appearance:none;width:100%;height:30px;background:transparent}
input[type=range]::-webkit-slider-runnable-track{height:6px;background:#243040;border-radius:3px}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:26px;height:26px;margin-top:-10px;border-radius:50%;background:var(--acc)}
button{background:#232f3d;color:var(--txt);border:1px solid var(--line);border-radius:9px;padding:9px 13px;font-size:14px;font-weight:500}
button:active{transform:scale(.97)}
button.p{background:var(--acc);border-color:var(--acc);color:#04121f;font-weight:700}
button.d{background:#33191c;border-color:#5c272c;color:#ffb3ae}
button.s{padding:6px 10px;font-size:13px}
.step{display:flex;gap:8px;align-items:center;padding:9px 0;border-top:1px solid var(--line);font-size:13px}
.step:first-of-type{border-top:0}
.num{width:24px;height:24px;flex:0 0 24px;border-radius:50%;background:#243040;display:grid;place-items:center;font-size:11px;color:var(--dim)}
.ang{flex:1;color:var(--dim);font-size:11px;font-family:ui-monospace,Menlo,monospace}
.pill{font-size:10px;padding:2px 7px;border-radius:20px;background:#0b1016;border:1px solid var(--line);color:var(--dim)}
.on{color:var(--ok)}
</style></head><body>
<header><h1>Tejas · Servo Config</h1><span class=pill id=st>idle</span></header>
<div class=wrap>

<div class=card>
  <h2>Joints</h2>
  <div id=joints></div>
</div>

<div class=card>
  <h2>Sequence</h2>
  <div class=g style="margin-bottom:10px">
    <button class=s onclick="capture()">+ Capture pose</button>
    <button class=s onclick="clearSeq()">Clear</button>
    <button class=s onclick="play(false)">Play</button>
    <button class=s onclick="play(true)">Loop</button>
    <button class=s onclick="stop()">Stop</button>
  </div>
  <div id=seq></div>
</div>

<div class=card>
  <h2>All</h2>
  <div class=g>
    <button class=s onclick="centre()">Centre all</button>
    <button class=s onclick="saveCfg()">Save config</button>
  </div>
</div>

</div>
<script>
let cfg=null;
const $=s=>document.querySelector(s);
const jn=['head','left elbow','left wrist','right elbow','right wrist'];

async function get(u){const r=await fetch(u);return r.json()}
async function post(u,b){const r=await fetch(u,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(b||{})});return r.json()}

function setStatus(t,bad){$('#st').textContent=t;$('#st').className='pill'+(bad?'':' on')}

async function load(){
  const d=await get('/api/config');
  cfg=d.j;
  renderJoints();
  renderSeq(await get('/api/seq'));
}

function renderJoints(){
  const host=$('#joints');host.innerHTML='';
  cfg.forEach((j,i)=>{
    const el=document.createElement('div');el.className='j';
    el.innerHTML=`
      <div class=jt><b>${i}. ${j.n}</b><span class=pill>GPIO ${[32,33,25,26,27][i]}</span></div>
      <div class=g>
        <label>min <input type=number id=mn${i} value=${j.mn}></label>
        <label>max <input type=number id=mx${i} value=${j.mx}></label>
        <label>lo <input type=number id=lo${i} value=${j.lo}></label>
        <label>hi <input type=number id=hi${i} value=${j.hi}></label>
        <label style="display:flex;gap:6px;align-items:center;color:${j.d<0?'#f85149':'#8b98a5'}">
          <input type=checkbox id=rv${i} ${j.d<0?'checked':''}> reverse</label>
      </div>
      <input type=range min=${j.lo} max=${j.hi} value=${(j.lo+j.hi)/2|0}
             oninput="mv(${i},this.value)" ontouchend="saveCfg()" onmouseup="saveCfg()">
    `;
    host.appendChild(el);
  });
}

async function mv(i,d){setStatus('joint '+i);await post('/api/move',{i:i,d:+d});setStatus('idle')}

async function saveCfg(){
  const j=cfg.map((o,i)=>({n:o.n,mn:+$('#mn'+i).value,mx:+$('#mx'+i).value,
    d:$('#rv'+i).checked?-1:1,lo:+$('#lo'+i).value,hi:+$('#hi'+i).value}));
  cfg=j;
  await post('/api/config',{j:j});
  setStatus('saved');
  setTimeout(()=>setStatus('idle'),1200);
}

async function capture(){
  const d=await post('/api/seq/capture',{dur:900,hold:300});
  renderSeq(d);
}

async function delStep(i){renderSeq(await post('/api/seq/del',{i:i}))}
async function clearSeq(){renderSeq(await post('/api/seq/clear',{}))}
async function play(loop){await post('/api/play',{loop:loop});setStatus(loop?'looping':'playing')}
async function stop(){await post('/api/stop',{});setStatus('stopped')}
async function centre(){await post('/api/center',{});setStatus('centred')}

function renderSeq(d){
  const host=$('#seq');
  if(!d.steps.length){host.innerHTML='<div class=g>No steps yet — move the joints, then tap <b>Capture pose</b>.</div>';return}
  host.innerHTML=d.steps.map((s,i)=>`
    <div class=step>
      <div class=num>${i+1}</div>
      <div class=ang>${s.a.join(' · ')}</div>
      <span class=pill>${s.d}ms +${s.h}</span>
      <button class="s d" onclick="delStep(${i})">✕</button>
    </div>`).join('');
}

load();
setInterval(async()=>{
  const s=await get('/api/seq');
  if(s.playing!==undefined) setStatus(s.playing?'playing':'idle');
},2000);
</script></body></html>)HTML";

/* ---------------- handlers ---------------- */

static String body() { return server.hasArg("plain") ? server.arg("plain") : String("{}"); }

static void hConfigGet() {
  DynamicJsonDocument d(1024);
  JsonArray arr = d.createNestedArray("j");
  for (int i = 0; i < NJ; i++) {
    JsonObject o = arr.createNestedObject();
    o["n"]  = joints[i].name;
    o["mn"] = joints[i].minUs;
    o["mx"] = joints[i].maxUs;
    o["d"]  = joints[i].dir;
    o["lo"] = joints[i].lo;
    o["hi"] = joints[i].hi;
  }
  String s; serializeJson(d, s);
  server.send(200, "application/json", s);
}

static void hConfigPost() {
  DynamicJsonDocument d(1024);
  if (deserializeJson(d, body())) { server.send(400, "application/json", "{\"e\":1}"); return; }

  JsonArray arr = d["j"];
  for (int i = 0; i < NJ && i < (int)arr.size(); i++) {
    JsonObject o = arr[i];
    joints[i].minUs = constrain((int)(o["mn"] | joints[i].minUs), 300, 1500);
    joints[i].maxUs = constrain((int)(o["mx"] | joints[i].maxUs), 1500, 3000);
    joints[i].dir   = ((int)(o["d"] | 1) < 0) ? -1 : 1;
    joints[i].lo    = constrain((int)(o["lo"] | joints[i].lo), 0, 180);
    joints[i].hi    = constrain((int)(o["hi"] | joints[i].hi), 0, 180);
    if (joints[i].lo > joints[i].hi) { int t = joints[i].lo; joints[i].lo = joints[i].hi; joints[i].hi = t; }
  }
  saveConfig();
  server.send(200, "application/json", "{\"ok\":1}");
}

static void hMove() {
  DynamicJsonDocument d(256);
  if (deserializeJson(d, body())) { server.send(400, "application/json", "{}"); return; }
  int i = d["i"] | -1;
  int deg = d["d"] | 90;
  if (i < 0 || i >= NJ) { server.send(400, "application/json", "{}"); return; }
  int t[NJ];
  for (int k = 0; k < NJ; k++) t[k] = ax[k].cur;
  t[i] = deg;
  moveAll(t, 300);
  server.send(200, "application/json", "{\"ok\":1}");
}

static void hCenter() { centreAll(600); server.send(200, "application/json", "{\"ok\":1}"); }

static void sendSeq() {
  DynamicJsonDocument d(4096);
  JsonArray arr = d.createNestedArray("steps");
  for (int i = 0; i < stepCount; i++) {
    JsonObject o = arr.createNestedObject();
    JsonArray a = o.createNestedArray("a");
    for (int k = 0; k < NJ; k++) a.add(steps[i].ang[k]);
    o["d"] = steps[i].dur;
    o["h"] = steps[i].hold;
  }
  d["playing"] = playing;
  d["idx"] = playIdx;
  String s; serializeJson(d, s);
  server.send(200, "application/json", s);
}

static void hCapture() {
  if (stepCount >= MAX_STEPS) { sendSeq(); return; }
  DynamicJsonDocument d(256);
  deserializeJson(d, body());
  Step &st = steps[stepCount];
  for (int k = 0; k < NJ; k++) st.ang[k] = ax[k].cur;
  st.dur  = constrain((int)(d["dur"]  | 900), 100, 5000);
  st.hold = constrain((int)(d["hold"] | 300), 0, 5000);
  stepCount++;
  saveSeq();
  sendSeq();
}

static void hDel() {
  DynamicJsonDocument d(256);
  deserializeJson(d, body());
  int i = d["i"] | -1;
  if (i >= 0 && i < stepCount) {
    for (int k = i; k < stepCount - 1; k++) steps[k] = steps[k + 1];
    stepCount--;
    if (playIdx >= stepCount) playIdx = 0;
    saveSeq();
  }
  sendSeq();
}

static void hClear() { stepCount = 0; playIdx = 0; playing = false; saveSeq(); sendSeq(); }

static void hPlay() {
  DynamicJsonDocument d(256);
  deserializeJson(d, body());
  play(d["loop"] | false);
  server.send(200, "application/json", "{\"ok\":1}");
}

static void hStop() { stopPlay(); server.send(200, "application/json", "{\"ok\":1}"); }

/* ---------------- serial link (Pi) ----------------
 * Newline-terminated ASCII commands at 115200.
 *   PING                      -> PONG
 *   STATUS                    -> {"cur":[...],"playing":false,"steps":4}
 *   MOVE <i> <deg> [dur]      -> move one joint
 *   POSE <a0> <a1> <a2> <a3> <a4> [dur]  -> move all
 *   CENTER [dur]
 *   PLAY | LOOP | STOP
 *   CAPTURE <dur> <hold>      -> store current pose as a step
 *   DEL <i> | CLEAR
 *   SEQ                       -> {"steps":[...],"playing":..,"idx":..}
 */

static char     sLine[160];
static uint16_t sLen = 0;

static void serialSeq() {
  DynamicJsonDocument d(4096);
  JsonArray arr = d.createNestedArray("steps");
  for (int i = 0; i < stepCount; i++) {
    JsonObject o = arr.createNestedObject();
    JsonArray a = o.createNestedArray("a");
    for (int k = 0; k < NJ; k++) a.add(steps[i].ang[k]);
    o["d"] = steps[i].dur;
    o["h"] = steps[i].hold;
  }
  d["playing"] = playing;
  d["idx"] = playIdx;
  String s; serializeJson(d, s);
  Serial.println(s);
}

static int floatArg() {
  char *t = strtok(NULL, " ");
  return t ? atoi(t) : 0;
}

static void handleSerialLine(char *line) {
  char *cmd = strtok(line, " ");
  if (!cmd) return;
  for (char *p = cmd; *p; p++) *p = toupper(*p);

  if (!strcmp(cmd, "PING"))    { Serial.println("PONG"); return; }

  if (!strcmp(cmd, "STATUS")) {
    DynamicJsonDocument d(256);
    JsonArray a = d.createNestedArray("cur");
    for (int i = 0; i < NJ; i++) a.add(ax[i].cur);
    d["playing"] = playing;
    d["steps"] = stepCount;
    String s; serializeJson(d, s);
    Serial.println(s);
    return;
  }

  if (!strcmp(cmd, "MOVE")) {
    int i = floatArg(), deg = floatArg(), dur = floatArg();
    if (i < 0 || i >= NJ) { Serial.println("ERR index"); return; }
    if (dur <= 0) dur = 300;
    int t[NJ];
    for (int k = 0; k < NJ; k++) t[k] = ax[k].cur;
    t[i] = deg;
    moveAll(t, dur);
    Serial.println("OK MOVE");
    return;
  }

  if (!strcmp(cmd, "POSE")) {
    int t[NJ];
    for (int k = 0; k < NJ; k++) t[k] = floatArg();
    int dur = floatArg();
    if (dur <= 0) dur = 700;
    moveAll(t, dur);
    Serial.println("OK POSE");
    return;
  }

  if (!strcmp(cmd, "CENTER")) {
    int dur = floatArg();
    centreAll(dur > 0 ? dur : 600);
    Serial.println("OK CENTER");
    return;
  }

  if (!strcmp(cmd, "PLAY"))  { play(false); Serial.println("OK PLAY");  return; }
  if (!strcmp(cmd, "LOOP"))  { play(true);  Serial.println("OK LOOP");  return; }
  if (!strcmp(cmd, "STOP"))  { stopPlay();  Serial.println("OK STOP");  return; }

  if (!strcmp(cmd, "CAPTURE")) {
    int dur = floatArg(), hold = floatArg();
    if (stepCount >= MAX_STEPS) { Serial.println("ERR full"); return; }
    Step &st = steps[stepCount];
    for (int k = 0; k < NJ; k++) st.ang[k] = ax[k].cur;
    st.dur  = constrain(dur  > 0 ? dur  : 900, 100, 5000);
    st.hold = constrain(hold > 0 ? hold : 300, 0, 5000);
    stepCount++;
    saveSeq();
    serialSeq();
    return;
  }

  if (!strcmp(cmd, "DEL")) {
    int i = floatArg();
    if (i >= 0 && i < stepCount) {
      for (int k = i; k < stepCount - 1; k++) steps[k] = steps[k + 1];
      stepCount--;
      if (playIdx >= stepCount) playIdx = 0;
      saveSeq();
    }
    serialSeq();
    return;
  }

  if (!strcmp(cmd, "CLEAR")) {
    stepCount = 0; playIdx = 0; playing = false; saveSeq();
    Serial.println("OK CLEAR");
    return;
  }

  if (!strcmp(cmd, "SEQ")) { serialSeq(); return; }

  Serial.print("ERR unknown "); Serial.println(cmd);
}

static void pollSerial() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (sLen) { sLine[sLen] = 0; handleSerialLine(sLine); sLen = 0; }
    } else if (sLen < sizeof(sLine) - 1) {
      sLine[sLen++] = c;
    }
  }
}

/* ---------------- setup ---------------- */

void setup() {
  Serial.begin(115200);
  delay(200);

  attachAll();
  loadConfig();
  loadSeq();
  if (stepCount == 0) { loadDefaults(); saveSeq(); }

  for (int i = 0; i < NJ; i++) { ax[i].cur = 90; writeDeg(i, 90); delay(120); }

  WiFi.mode(WIFI_AP);
  WiFi.softAP("Tejas-Servo", "tejas1234");
  Serial.print("AP IP: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", []() { server.send_P(200, "text/html", PAGE); });
  server.on("/api/config",    HTTP_GET,  hConfigGet);
  server.on("/api/config",    HTTP_POST, hConfigPost);
  server.on("/api/move",      HTTP_POST, hMove);
  server.on("/api/center",    HTTP_POST, hCenter);
  server.on("/api/seq",       HTTP_GET,  []() { sendSeq(); });
  server.on("/api/seq/capture", HTTP_POST, hCapture);
  server.on("/api/seq/del",   HTTP_POST, hDel);
  server.on("/api/seq/clear", HTTP_POST, hClear);
  server.on("/api/play",      HTTP_POST, hPlay);
  server.on("/api/stop",      HTTP_POST, hStop);

  server.begin();
  Serial.println("HTTP ready on http://192.168.4.1");
}

void loop() {
  server.handleClient();
  pollSerial();

  /* motion interpolation */
  uint32_t now = millis();
  for (int i = 0; i < NJ; i++) {
    if (!ax[i].active) continue;
    float p = (float)(now - ax[i].t0) / (float)ax[i].dur;
    if (p >= 1.0f) { p = 1.0f; ax[i].active = false; }
    float e = smoothstep(p);
    int a = ax[i].from + (int)lroundf((ax[i].to - ax[i].from) * e);
    writeDeg(i, a);
  }

  updatePlayer();
}
