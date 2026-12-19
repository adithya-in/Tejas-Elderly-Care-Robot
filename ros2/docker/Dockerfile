# Tejas — ROS 2 Jazzy development environment
#
# Why Docker on macOS: ROS 2 Jazzy is Tier-1 only on Ubuntu 24.04.
# Native macOS install is a multi-hour source build with missing packages.
# This image gives an identical, reproducible ROS 2 environment on any laptop.
#
# Build:  docker build -t tejas-ros2:jazzy .
# Run:    docker run -it --rm -v "$HOME/Tejas-Robot:/workspace" tejas-ros2:jazzy

FROM ros:jazzy

# ROS 2 learning + project packages
#   demo_nodes_*  -> the canonical talker/listener hello-world
#   turtlesim     -> the best intro for topics, services, params, tf2
#   rviz2         -> visualisation (needs XQuartz on macOS; Foxglove preferred)
#   tf2_tools     -> `ros2 run tf2_tools view_frames`
RUN apt-get update && apt-get install -y --no-install-recommends \
        ros-jazzy-demo-nodes-cpp \
        ros-jazzy-demo-nodes-py \
        ros-jazzy-turtlesim \
        ros-jazzy-rviz2 \
        ros-jazzy-tf2-tools \
        ros-jazzy-rqt \
    && rm -rf /var/lib/apt/lists/*

# Build tooling for the team's own packages
RUN apt-get update && apt-get install -y --no-install-recommends \
        ros-dev-tools \
        python3-pip \
        python3-colcon-common-extensions \
        git \
        nano \
        vim \
        less \
    && rm -rf /var/lib/apt/lists/*

# Auto-source ROS 2 in every shell
RUN echo "source /opt/ros/jazzy/setup.bash" >> /root/.bashrc

# Keep simulation time / domain consistent across the team
ENV ROS_DOMAIN_ID=42

WORKDIR /workspace

CMD ["bash"]
