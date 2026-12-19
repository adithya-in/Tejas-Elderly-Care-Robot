# ROS 2 Jazzy — Development Environment

ROS 2 Jazzy Jalisco is **Tier-1 only on Ubuntu 24.04**. On macOS a native install is a
multi-hour source build with missing packages, so the laptop environment runs in Docker
with an identical ROS 2 stack.

> This container is for **development and learning on your Mac**.
> The robot itself runs Ubuntu 24.04 natively on the Raspberry Pi 5.

## Quick start

```bash
# one-time: build the image
docker build -t tejas-ros2:jazzy .

# enter the environment (repo mounted at /workspace)
./run.sh

# run a one-off command
./run.sh -c "ros2 topic list"
```

## What's inside

| Package | Purpose |
|---|---|
| `demo_nodes_cpp` / `demo_nodes_py` | talker / listener hello-world |
| `turtlesim` | topics, services, parameters, tf2 — best intro |
| `rviz2` | visualisation (needs XQuartz on macOS; prefer Foxglove) |
| `tf2_ros`, `tf2_tools` | transforms, `view_frames` |
| `rqt` | introspection GUI |
| `colcon`, `ros-dev-tools` | building the team's own packages |

Not included: `rtabmap_ros`, `nav2`, camera drivers. Add them when you reach that stage:

```bash
./run.sh -c "apt-get update && apt-get install -y ros-jazzy-rtabmap-ros"
```

## Verify the install

```bash
./run.sh
# inside the container:
ros2 run demo_nodes_cpp talker      # terminal 1 of the container
ros2 run demo_nodes_py listener     # terminal 2
```

Expect `I heard: [Hello World: N]`.

For two terminals, either open two shells with `./run.sh`, or use `docker exec`:

```bash
docker run -d --name ros tejas-ros2:jazzy sleep infinity
docker exec -it ros bash
```

## Notes

- `ROS_DOMAIN_ID=42` is set for the whole team. Keep it identical everywhere, or nodes
  on the Pi and laptop will not discover each other.
- `--network host` is **not** used — Docker Desktop on macOS has partial support for it.
  To connect to the Pi's topics, add port forwarding or run the container with
  `--net=host` after enabling host networking in Docker Desktop settings.
- `rosbag` files should be recorded under `/workspace/bags/` so they survive the
  container being removed.
- Do **not** run `sudo ros2 ...` — it breaks file ownership in `~/.ros`.
