from glob import glob

from setuptools import find_packages, setup

package_name = "artemis_onboard"

setup(
    name=package_name,
    version="0.1.0",
    packages=find_packages(exclude=["test"]),
    data_files=[
        ("share/ament_index/resource_index/packages", ["resource/" + package_name]),
        ("share/" + package_name, ["package.xml"]),
        ("share/" + package_name + "/launch", glob("launch/*.py")),
    ],
    install_requires=["setuptools", "pyyaml"],
    zip_safe=True,
    maintainer="Matthew Thomas Beck",
    maintainer_email="97559355+matthewthomasbeck@users.noreply.github.com",
    description="ROS 2 graph for Artemis.",
    license="Proprietary",
    entry_points={
        "console_scripts": [
            "mock_pico = artemis_onboard.mock_pico:main",
            "mock_cameras = artemis_onboard.mock_cameras:main",
            "mock_actuators = artemis_onboard.mock_actuators:main",
            "hold = artemis_onboard.hold:main",
            "pico_link = artemis_onboard.pico_link:main",
        ],
    },
)
