# tejas_ws — ROS 2 demo workspace

A minimal, working slice of Tejas Phase 1: **sensor → detector → care response**,
with no hardware required.

```
fake_imu  --/imu/data-->  fall_detector  --/sos-->  care_logic
 50 Hz                     thresholds               siren / speech / alert
```

## Build

From `ros2/docker/`:

```bash
./run.sh
```
```bash
cd /workspace/ros2/tejas_ws
colcon build
source install/setup.bash
```

## Run

```bash
ros2 launch tejas_sensors demo.launch.py
```

Expect, roughly every 18 seconds:

```
[fake_imu]      phase -> impact
[fall_detector] impact detected: 2.7 g
[fake_imu]      phase -> lying
[fall_detector] SOS -> FALL detected (tilt=88 deg after impact)
[care_logic]    EVENT #1: FALL detected (tilt=88 deg after impact)
[care_logic]      [1] local siren     : ON
[care_logic]      [2] speech          : 'I detected a fall. Are you alright?'
[care_logic]      [3] caregiver alert : queued (sends when online)
[care_logic]      [4] event log       : written
```

## Inspect

In a second shell:

```bash
ros2 node list
ros2 topic list
ros2 topic info /imu/data
ros2 topic hz /imu/data
ros2 topic echo /sos
ros2 param list /fall_detector
ros2 param set /fall_detector impact_g 1.5     # more sensitive, live
```

## Record and replay

```bash
ros2 bag record -o /workspace/ros2/tejas_ws/bags/fall_test /imu/data /sos
# later, debug the exact same data with no nodes running:
ros2 bag play /workspace/ros2/tejas_ws/bags/fall_test
```

## Files

| File | Role |
|---|---|
| `tejas_sensors/fake_imu.py` | Stand-in for the ESP32 + MPU6050. Cycles upright → impact → lying → recover. |
| `tejas_sensors/fall_detector.py` | Threshold logic. Impact (2 g) then tilt (>60°) within 2 s. |
| `tejas_sensors/care_logic.py` | Reacts to `/sos`: siren, speech, caregiver alert, log. |
| `launch/demo.launch.py` | Starts all three with the right parameters. |

## Replacing the fake sensor

Swap `fake_imu` for a real `imu_bridge` that reads the ESP32 over serial and
publishes the same `sensor_msgs/Imu` on `/imu/data`. Nothing downstream changes.
