#!/usr/bin/env python3
"""Generate the Tejas 2-layer architecture PDF."""
import subprocess
from weasyprint import HTML

SVG = """
<svg viewBox="0 0 760 560" xmlns="http://www.w3.org/2000/svg" width="100%">
  <defs>
    <marker id="ar" markerWidth="9" markerHeight="9" refX="8" refY="3.2"
            orient="auto" markerUnits="strokeWidth">
      <path d="M0,0 L9,3.2 L0,6.4 z" fill="#333"/>
    </marker>
    <marker id="arw" markerWidth="9" markerHeight="9" refX="8" refY="3.2"
            orient="auto" markerUnits="strokeWidth">
      <path d="M0,0 L9,3.2 L0,6.4 z" fill="#B26B00"/>
    </marker>
  </defs>

  <!-- ============ Pi ============ -->
  <rect x="230" y="150" width="300" height="112" rx="8"
        fill="#E8EEF9" stroke="#002D72" stroke-width="2"/>
  <text x="380" y="188" text-anchor="middle" font-family="Helvetica,Arial"
        font-size="19" font-weight="bold" fill="#002D72">RASPBERRY PI 5</text>
  <text x="380" y="212" text-anchor="middle" font-family="Helvetica,Arial"
        font-size="12" fill="#334">High-level layer</text>
  <text x="380" y="234" text-anchor="middle" font-family="Helvetica,Arial"
        font-size="11.5" fill="#556">ROS 2 Jazzy · RTAB-Map · SLAM · AI · REST API</text>

  <!-- ============ direct bypass devices ============ -->
  <rect x="18" y="112" width="150" height="46" rx="6"
        fill="#EAF6EE" stroke="#2E7D32" stroke-width="1.6"/>
  <text x="93" y="132" text-anchor="middle" font-family="Helvetica,Arial"
        font-size="11.5" font-weight="bold" fill="#1B5E20">CAMERA v3 WIDE</text>
  <text x="93" y="148" text-anchor="middle" font-family="Helvetica,Arial"
        font-size="9.5" fill="#33691E">CSI · video stream</text>

  <rect x="18" y="183" width="150" height="46" rx="6"
        fill="#EAF6EE" stroke="#2E7D32" stroke-width="1.6"/>
  <text x="93" y="203" text-anchor="middle" font-family="Helvetica,Arial"
        font-size="11.5" font-weight="bold" fill="#1B5E20">RPLIDAR A1M8</text>
  <text x="93" y="219" text-anchor="middle" font-family="Helvetica,Arial"
        font-size="9.5" fill="#33691E">USB · 2000 pts/rev</text>

  <line x1="168" y1="135" x2="228" y2="168" stroke="#333" stroke-width="1.6" marker-end="url(#ar)"/>
  <line x1="168" y1="206" x2="228" y2="200" stroke="#333" stroke-width="1.6" marker-end="url(#ar)"/>

  <rect x="592" y="183" width="150" height="46" rx="6"
        fill="#EAF6EE" stroke="#2E7D32" stroke-width="1.6"/>
  <text x="667" y="203" text-anchor="middle" font-family="Helvetica,Arial"
        font-size="11.5" font-weight="bold" fill="#1B5E20">CROWPANEL 7&quot;</text>
  <text x="667" y="219" text-anchor="middle" font-family="Helvetica,Arial"
        font-size="9.5" fill="#33691E">UART · UI only</text>
  <line x1="590" y1="206" x2="532" y2="206" stroke="#333" stroke-width="1.6" marker-end="url(#ar)"/>

  <!-- ============ UART link ============ -->
  <line x1="380" y1="262" x2="380" y2="356" stroke="#B26B00" stroke-width="2.6"
        marker-end="url(#arw)"/>
  <line x1="380" y1="356" x2="380" y2="262" stroke="#B26B00" stroke-width="0"/>
  <rect x="352" y="292" width="120" height="26" rx="4" fill="#fff" stroke="none"/>
  <text x="412" y="310" text-anchor="middle" font-family="Helvetica,Arial"
        font-size="11" font-weight="bold" fill="#8D5100">UART 460800</text>

  <!-- ============ ESP32 ============ -->
  <rect x="230" y="360" width="300" height="92" rx="8"
        fill="#FFF4E5" stroke="#B26B00" stroke-width="2"/>
  <text x="380" y="392" text-anchor="middle" font-family="Helvetica,Arial"
        font-size="18" font-weight="bold" fill="#8D5100">ESP32-S3 HUB</text>
  <text x="380" y="413" text-anchor="middle" font-family="Helvetica,Arial"
        font-size="11.5" fill="#6D4000">Low-level layer · real-time I/O</text>
  <text x="380" y="434" text-anchor="middle" font-family="Helvetica,Arial"
        font-size="10.5" fill="#7A4A00">FreeRTOS · watchdog · CRC framing</text>

  <!-- ============ bus to devices ============ -->
  <line x1="380" y1="452" x2="380" y2="480" stroke="#B26B00" stroke-width="2"/>
  <line x1="80" y1="480" x2="680" y2="480" stroke="#B26B00" stroke-width="2"/>
  <line x1="80" y1="480" x2="80" y2="498" stroke="#B26B00" stroke-width="2"/>
  <line x1="230" y1="480" x2="230" y2="498" stroke="#B26B00" stroke-width="2"/>
  <line x1="380" y1="480" x2="380" y2="498" stroke="#B26B00" stroke-width="2"/>
  <line x1="530" y1="480" x2="530" y2="498" stroke="#B26B00" stroke-width="2"/>
  <line x1="680" y1="480" x2="680" y2="498" stroke="#B26B00" stroke-width="2"/>

  <!-- devices -->
  <g font-family="Helvetica,Arial">
    <rect x="20" y="498" width="120" height="44" rx="5" fill="#F4F6F8" stroke="#777"/>
    <text x="80" y="517" text-anchor="middle" font-size="11" font-weight="bold" fill="#222">MPU6050</text>
    <text x="80" y="532" text-anchor="middle" font-size="9" fill="#555">I²C · 100 Hz</text>

    <rect x="170" y="498" width="120" height="44" rx="5" fill="#F4F6F8" stroke="#777"/>
    <text x="230" y="517" text-anchor="middle" font-size="11" font-weight="bold" fill="#222">MR24HPC1</text>
    <text x="230" y="532" text-anchor="middle" font-size="9" fill="#555">UART · 10 Hz</text>

    <rect x="320" y="498" width="120" height="44" rx="5" fill="#F4F6F8" stroke="#777"/>
    <text x="380" y="517" text-anchor="middle" font-size="11" font-weight="bold" fill="#222">WS2812B</text>
    <text x="380" y="532" text-anchor="middle" font-size="9" fill="#555">GPIO · eyes</text>

    <rect x="470" y="498" width="120" height="44" rx="5" fill="#F4F6F8" stroke="#777"/>
    <text x="530" y="517" text-anchor="middle" font-size="11" font-weight="bold" fill="#222">MOTORS</text>
    <text x="530" y="532" text-anchor="middle" font-size="9" fill="#555">PWM + encoders</text>

    <rect x="620" y="498" width="120" height="44" rx="5" fill="#FDECEA" stroke="#C62828" stroke-width="1.6"/>
    <text x="680" y="517" text-anchor="middle" font-size="11" font-weight="bold" fill="#8E1B1B">SOS / BUZZER</text>
    <text x="680" y="532" text-anchor="middle" font-size="9" fill="#A33">works Pi-less</text>
  </g>
</svg>
"""

HTML_DOC = f"""<!DOCTYPE html>
<html><head><meta charset="utf-8"><title>Tejas — 2-Layer Architecture</title>
<style>
  @page {{
    size: A4; margin: 16mm 14mm 18mm 14mm;
    @bottom-center {{ content: "Tejas — 2-Layer Architecture  ·  page " counter(page) " of " counter(pages);
                     font-size: 7.5pt; color: #777; }}
  }}
  body {{ font-family: "Helvetica Neue", Helvetica, Arial, sans-serif;
          font-size: 9.3pt; line-height: 1.55; color: #1a1a1a; }}
  h1 {{ font-size: 20pt; color: #002D72; margin: 0 0 2mm 0; letter-spacing: -0.2pt; }}
  .sub {{ font-size: 10pt; color: #555; margin: 0 0 1mm 0; }}
  .meta {{ font-size: 7.8pt; color: #888; border-bottom: 2.2pt solid #002D72;
           padding-bottom: 3mm; margin-bottom: 6mm; }}
  h2 {{ font-size: 12.5pt; color: #002D72; margin: 7mm 0 2.5mm 0;
        border-bottom: 0.8pt solid #c9d4e8; padding-bottom: 1.2mm;
        page-break-after: avoid; }}
  h3 {{ font-size: 10pt; color: #123; margin: 4mm 0 1.5mm 0;
        page-break-after: avoid; }}
  p {{ margin: 0 0 2.2mm 0; text-align: justify; }}
  table {{ width: 100%; border-collapse: collapse; margin: 2.5mm 0 3mm 0; font-size: 8.4pt; }}
  th {{ background: #002D72; color: #fff; text-align: left; padding: 2.2mm 2mm;
        font-weight: 600; font-size: 8.2pt; }}
  td {{ padding: 1.8mm 2mm; border-bottom: 0.4pt solid #d8dde6; vertical-align: top; }}
  tr:nth-child(even) td {{ background: #f6f8fb; }}
  .yes {{ color: #1B5E20; font-weight: 700; }}
  .no  {{ color: #B71C1C; font-weight: 700; }}
  .warn {{ color: #8D5100; font-weight: 700; }}
  .fig {{ border: 0.6pt solid #ccd5e2; border-radius: 3pt; padding: 4mm 3mm 2mm 3mm;
          background: #fdfdff; margin: 3mm 0 2mm 0; }}
  .cap {{ font-size: 7.8pt; color: #666; text-align: center; margin-top: 2mm; }}
  .note {{ background: #FFF8E7; border-left: 3pt solid #B26B00; padding: 2.5mm 3mm;
           font-size: 8.6pt; margin: 3mm 0; }}
  .key {{ background: #EEF4EC; border-left: 3pt solid #2E7D32; padding: 2.5mm 3mm;
          font-size: 8.6pt; margin: 3mm 0; }}
  pre {{ font-family: "SF Mono", Menlo, Consolas, monospace; font-size: 8pt;
         background: #f4f6f9; border: 0.5pt solid #d5dbe4; border-radius: 2pt;
         padding: 2.5mm 3mm; line-height: 1.5; white-space: pre;
         page-break-inside: avoid; }}
  ul {{ margin: 1mm 0 2.5mm 0; padding-left: 5mm; }}
  li {{ margin-bottom: 1.2mm; }}
  .avoid-break {{ page-break-inside: avoid; }}
</style></head>
<body>

<h1>Tejas — Two-Layer Control Architecture</h1>
<p class="sub">Sensor &amp; actuator hub on ESP32-S3 · high-level compute on Raspberry Pi 5</p>
<div class="meta">Tejas · Autonomous Elderly Care Companion Robot &nbsp;|&nbsp; Phase 1 — Brain + Senses
&nbsp;|&nbsp; Document v1.0 · December 2026 &nbsp;|&nbsp; Owner: Team Lead &amp; System Architect</div>

<h2>1. Architecture at a glance</h2>

<p>The system is split into two compute layers. The <b>Raspberry Pi 5</b> runs Ubuntu 24.04, ROS 2
Jazzy, RTAB-Map SLAM and the conversational stack. The <b>ESP32-S3 hub</b> owns everything that
needs deterministic timing: sensor sampling, LED animation, motor control, encoder counting and
the safety path.</p>

<p>Two devices deliberately bypass the hub: the <b>camera</b> and the <b>LiDAR</b>. Both are
high-bandwidth, timestamp-sensitive streams that gain nothing from an intermediate
microcontroller — routing them through the ESP32 would add jitter and risk dropped scans.</p>

<div class="fig">
{SVG}
<div class="cap">Figure 1 — Two-layer topology. Green = high-bandwidth devices connected directly to the Pi.
Amber = the real-time hub layer. Red = the safety path, which functions without the Pi.</div>
</div>

<div class="key"><b>Design rule:</b> high-bandwidth streaming goes direct to the Pi; hard real-time,
low-bandwidth and safety-critical I/O lives on the ESP32.</div>

<h2>2. Device-to-controller mapping</h2>

<table>
<thead><tr><th style="width:27%">Device</th><th style="width:19%">Controller</th>
<th style="width:17%">Interface</th><th>Rationale</th></tr></thead>
<tbody>
<tr><td><b>Raspberry Pi Camera v3</b></td><td>Pi</td><td>CSI</td>
<td>Video is megabits per second. Required raw for SLAM; no UART can carry it.</td></tr>
<tr><td><b>RPLIDAR A1M8</b></td><td>Pi</td><td>USB</td>
<td>~2,000 points/rev at 5.5 Hz. Scan timestamps drive SLAM accuracy — no forwarding hop.</td></tr>
<tr><td><b>CrowPanel 7" display</b></td><td>Pi</td><td>UART</td>
<td>The panel is itself an ESP32-S3 node. Talks to the Pi directly; carries UI state only.</td></tr>
<tr><td><b>MPU6050 IMU</b></td><td>ESP32-S3</td><td>I²C</td>
<td>100 Hz sampling with tight timing; feeds fall detection.</td></tr>
<tr><td><b>MR24HPC1 mmWave</b></td><td>ESP32-S3</td><td>UART</td>
<td>10 Hz presence and respiration data; low bandwidth.</td></tr>
<tr><td><b>WS2812B LED rings</b></td><td>ESP32-S3</td><td>GPIO</td>
<td>Needs microsecond-accurate bit-banging; Linux cannot guarantee this.</td></tr>
<tr><td><b>Drive motors</b></td><td>ESP32-S3</td><td>PWM</td>
<td>Deterministic PWM and ramp control.</td></tr>
<tr><td><b>Wheel encoders</b></td><td>ESP32-S3</td><td>Interrupts</td>
<td>Edge counting must never miss a pulse; publishes odometry.</td></tr>
<tr><td><b>SOS button &amp; buzzer</b></td><td>ESP32-S3</td><td>GPIO</td>
<td><b>Must work if the Pi is dead.</b> Alarm fires locally, then notifies the Pi.</td></tr>
</tbody></table>

<h2>3. Why the LiDAR and camera must bypass the hub</h2>

<h3>LiDAR</h3>
<ul>
<li><b>Jitter.</b> SLAM matches scans using timestamps. An ESP32 servicing IMU interrupts, PWM and
LED DMA introduces variable delay that is very hard to diagnose later.</li>
<li><b>Bandwidth ceiling.</b> LiDAR at ~8 KB/s plus ~8 KB/s of telemetry on one 115200 UART is
about 70% utilisation. One burst drops a packet, which appears as a phantom wall in the map.</li>
<li><b>No functional gain.</b> The hub would only parse and re-emit. Plugging the LiDAR into the
Pi's USB lets the standard <span style="font-family:monospace">rplidar_ros</span> driver handle it natively.</li>
</ul>

<h3>Camera</h3>
<p>The same argument, one hundred times stronger. A 1080p stream is several megabits per second —
three orders of magnitude beyond any UART link — and the Pi needs the raw frames for SLAM.</p>

<h2>4. Serial protocol (Pi ↔ ESP32-S3)</h2>

<p>A framed binary protocol at <b>460800 baud</b>, with CRC on every packet. JSON is deliberately
avoided: at 100 Hz it is wasteful and fragile.</p>

<pre>  ┌──────┬──────┬─────┬───────────────┬──────┐
  │ 0xAA │ 0x55 │ len │    payload    │ CRC8 │
  └──────┴──────┴─────┴───────────────┴──────┘</pre>

<table>
<thead><tr><th style="width:18%">Packet</th><th style="width:14%">Rate</th><th>Contents</th></tr></thead>
<tbody>
<tr><td><b>IMU</b></td><td>100 Hz</td><td>ax, ay, az, gx, gy, gz (int16), device timestamp</td></tr>
<tr><td><b>PRESENCE</b></td><td>10 Hz</td><td>occupied flag, distance, motion, respiration rate</td></tr>
<tr><td><b>ENCODERS</b></td><td>50 Hz</td><td>left ticks, right ticks, device timestamp</td></tr>
<tr><td><b>STATUS</b></td><td>1 Hz</td><td>battery voltage, board temperature, fault flags</td></tr>
<tr><td><b>EVENT</b></td><td>on change</td><td>SOS pressed, physical button, fall candidate</td></tr>
<tr><td><b>CMD</b> (Pi→ESP32)</td><td>on demand</td><td>SET_LED, SET_MOTOR, PING, CONFIG</td></tr>
</tbody></table>

<h3>Two details that matter more than the rest</h3>
<p><b>1. The ESP32 timestamps every packet</b> using its own microsecond clock. The Pi estimates a
clock offset once and converts. If the Pi stamped on arrival, IMU-to-LiDAR timing would be wrong and
SLAM would drift in ways that are expensive to debug.</p>

<p><b>2. A watchdog on the ESP32.</b> If no packet arrives from the Pi for 500 ms, the hub enters a
safe state: motors stop, LEDs remain in a calm pattern, the buzzer stays armed. On a care robot,
"the Pi crashed" must never mean "the wheels keep spinning".</p>

<div class="note"><b>Bandwidth check.</b> 100 Hz IMU + 50 Hz encoders + 10 Hz presence ≈ 8 KB/s.
At 460800 baud the link is ~46 KB/s, leaving roughly 5× headroom for bursts and future sensors.</div>

<h2>5. Failure modes and mitigations</h2>

<table>
<thead><tr><th style="width:26%">Failure</th><th style="width:30%">Effect</th><th>Mitigation</th></tr></thead>
<tbody>
<tr><td>ESP32 firmware crash</td><td>All sensors and actuators stop</td>
<td>Hardware task watchdog (<span style="font-family:monospace">esp_task_wdt</span>), auto-reboot in &lt;1 s</td></tr>
<tr><td>UART noise / dropped bytes</td><td>Corrupt packet, bad motor command</td>
<td>CRC8 on every frame; reject-on-error; sequence numbers</td></tr>
<tr><td>Pi hangs or crashes</td><td>Last motor command persists</td>
<td>ESP32 watchdog → safe state; SOS and buzzer remain live</td></tr>
<tr><td>LiDAR USB disconnect</td><td>SLAM stops</td>
<td>Supervisor node detects and auto-restarts the driver</td></tr>
<tr><td>Single point of failure</td><td>Hub is now critical</td>
<td>Accepted; safety path kept on the ESP32 so it survives a Pi failure</td></tr>
<tr><td>Brown-out under motor load</td><td>Random resets</td>
<td>Separate 5–6 V motor rail, common ground, bulk capacitor</td></tr>
</tbody></table>

<h2>6. ESP32 firmware structure</h2>

<p>One firmware image, modular inside. FreeRTOS tasks with fixed priorities rather than a single
<span style="font-family:monospace">loop()</span>, so the safety and comms tasks can never be starved
by an LED animation.</p>

<pre>  main.cpp
  ├── safety.cpp     SOS, watchdog, safe-state entry
  ├── comms.cpp      framing, CRC8, UART to Pi
  ├── imu.cpp        MPU6050 @ 100 Hz
  ├── mmwave.cpp     MR24HPC1 @ 10 Hz
  ├── motors.cpp     PWM output + encoder ISRs
  ├── leds.cpp       WS2812B animations
  └── scheduler.cpp  fixed-rate task dispatch

  Task priority:  safety &gt; comms &gt; imu / encoders &gt; mmwave &gt; leds</pre>

<h2>7. Design verdict</h2>

<table>
<thead><tr><th style="width:52%">Proposal</th><th>Decision</th></tr></thead>
<tbody>
<tr><td>ESP32 acts as the sensor &amp; actuator hub</td><td class="yes">ADOPTED</td></tr>
<tr><td>ESP32 handles IMU, mmWave, LEDs, motors, encoders, SOS</td><td class="yes">ADOPTED</td></tr>
<tr><td>ESP32 handles the LiDAR</td><td class="no">REJECTED — Pi USB directly</td></tr>
<tr><td>ESP32 handles the camera</td><td class="no">REJECTED — Pi CSI directly</td></tr>
<tr><td>ESP32 handles the display</td><td class="warn">SEPARATE NODE — display is its own ESP32-S3, talks to the Pi</td></tr>
<tr><td>micro-ROS instead of a custom protocol</td><td class="warn">DEFERRED — noted as future work</td></tr>
</tbody></table>

<p style="margin-top:4mm">The resulting design is a <b>two-layer architecture with a high-bandwidth
bypass</b>: the Pi does the thinking, the ESP32 does the timing, and anything that streams fast goes
straight to the Pi. This is a deliberate split, not an accident, and it should be described that way
in the technical report.</p>

</body></html>
"""

out = "/Users/adithya/Tejas-Robot/docs/TEJAS_2LAYER_ARCHITECTURE.pdf"
html_path = "/Users/adithya/Tejas-Robot/docs/TEJAS_2LAYER_ARCHITECTURE.html"

with open(html_path, "w") as f:
    f.write(HTML_DOC)

HTML(string=HTML_DOC, base_url="/Users/adithya/Tejas-Robot/docs/").write_pdf(out)
print("written:", out)
