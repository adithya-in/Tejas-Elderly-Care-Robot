from glob import glob
import os

from setuptools import find_packages, setup

package_name = "tejas_sensors"

setup(
    name=package_name,
    version="0.1.0",
    packages=find_packages(exclude=["test"]),
    data_files=[
        ("share/ament_index/resource_index/packages", ["resource/" + package_name]),
        ("share/" + package_name, ["package.xml"]),
        (os.path.join("share", package_name, "launch"), glob("launch/*.launch.py")),
    ],
    install_requires=["setuptools"],
    zip_safe=True,
    maintainer="Tejas Team",
    maintainer_email="team@tejas.local",
    description="Tejas Phase 1 -- sensor simulation, fall detection and care logic demo",
    license="Apache-2.0",
    tests_require=["pytest"],
    entry_points={
        "console_scripts": [
            "fake_imu = tejas_sensors.fake_imu:main",
            "fall_detector = tejas_sensors.fall_detector:main",
            "care_logic = tejas_sensors.care_logic:main",
        ],
    },
)
