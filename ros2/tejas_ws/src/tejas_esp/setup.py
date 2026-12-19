from setuptools import setup

package_name = "tejas_esp"

setup(
    name=package_name,
    version="0.1.0",
    packages=[package_name],
    data_files=[
        ("share/ament_index/resource_index/packages", ["resource/" + package_name]),
        ("share/" + package_name, ["package.xml"]),
    ],
    install_requires=["setuptools", "pyserial"],
    zip_safe=True,
    maintainer="Tejas Team",
    maintainer_email="team@tejas.local",
    description="ROS 2 bridge to the ESP32 servo/sensor hub over USB serial",
    license="Apache-2.0",
    entry_points={
        "console_scripts": [
            "esp_bridge = tejas_esp.esp_bridge:main",
        ],
    },
)
