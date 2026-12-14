"""The URDF, the policy files, and the Pico line describe one robot."""

import math
import sys
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import yaml

from artemis_onboard.cameras import intrinsics
from artemis_onboard.contract import (
    contract_path,
    env_document,
    io_descriptor_document,
    joint_names,
    joint_records,
    load,
    observation_size,
    policy_blockers,
    repo_root,
    saturation_effort_nm,
    velocity_limit_rad_s,
)
from artemis_onboard.observation import build, quantize_position, rotate_rpy, urdf_rpy
from artemis_onboard.pico_protocol import Parser, Snap, format_snap, parse_line
from simulation_import import foot_voltage


class ContractTest(unittest.TestCase):
    def test_twelve_joints_in_can_order(self):
        records = joint_records()
        self.assertEqual(len(records), 12)
        self.assertEqual([record["can_id"] for record in records], list(range(1, 13)))
        self.assertEqual(
            joint_names(),
            [
                "FL_hip_joint",
                "FL_thigh_joint",
                "FL_calf_joint",
                "FR_hip_joint",
                "FR_thigh_joint",
                "FR_calf_joint",
                "RL_hip_joint",
                "RL_thigh_joint",
                "RL_calf_joint",
                "RR_hip_joint",
                "RR_thigh_joint",
                "RR_calf_joint",
            ],
        )

    def test_urdf_uses_those_names_and_the_locked_span(self):
        root = ET.parse(repo_root() / "mechanical" / "description" / "urdf" / "artemis.urdf").getroot()
        revolute = [joint.get("name") for joint in root.findall("joint") if joint.get("type") == "revolute"]
        self.assertEqual(revolute, joint_names())
        text = (repo_root() / "mechanical" / "description" / "urdf" / "artemis.urdf").read_text()
        self.assertIn("placeholders", text)
        hip = next(joint for joint in root.findall("joint") if joint.get("name") == "FL_hip_joint")
        origin = hip.find("origin").get("xyz").split()
        self.assertAlmostEqual(float(origin[0]), 0.1725)
        self.assertAlmostEqual(float(origin[1]), 0.1)
        limit = hip.find("limit")
        self.assertAlmostEqual(float(limit.get("effort")), 6.0)
        self.assertAlmostEqual(float(limit.get("velocity")), velocity_limit_rad_s(), places=4)
        self.assertEqual(urdf_rpy("imu_joint"), (0.0, 0.0, 0.0))

    def test_policy_files_match_the_contract(self):
        policy = repo_root() / "simulation" / "policy"
        with (policy / "IO_descriptors.yaml").open() as handle:
            self.assertEqual(yaml.safe_load(handle), io_descriptor_document())
        with (policy / "env.yaml").open() as handle:
            written = yaml.safe_load(handle)
        self.assertEqual(written["joint_names"], joint_names())
        self.assertEqual(written["effort_limit_nm"], 6.0)
        self.assertAlmostEqual(written["velocity_limit_rad_s"], velocity_limit_rad_s())
        self.assertAlmostEqual(written["saturation_effort_nm"], 10.34)
        self.assertIsNone(written["stiffness"])
        self.assertEqual(written, env_document())

    def test_training_is_blocked_on_unmeasured_numbers(self):
        blocked = policy_blockers()
        for key in (
            "geometry.thigh_length_m",
            "geometry.hip_spacing_y_m",
            "actuator.stiffness",
            "actuator.command_delay_s",
            "feet.pressed_voltage",
            "sensors.imu.extrinsics",
            "inertia.from_cad",
        ):
            self.assertIn(key, blocked)
        with self.assertRaises(RuntimeError):
            foot_voltage(True)

    def test_observation_is_the_contracted_vector(self):
        self.assertEqual(observation_size(), 34)
        names = joint_names()
        vector = build([0.1] * 12, [0.0] * 12, (0.0, 0.0, 9.81), (0.0, 0.0, 0.0), [0.0, 0.0, 0.0, 0.0])
        self.assertEqual(len(vector), 34)
        self.assertEqual(len(names), 12)
        step = 2.0 * math.pi / 16384
        self.assertAlmostEqual(vector[0], quantize_position(0.1))
        self.assertAlmostEqual(quantize_position(quantize_position(0.2)), quantize_position(0.2))
        self.assertAlmostEqual(step, 2.0 * math.pi / 16384)

    def test_snap_line_round_trip(self):
        snap = Snap(
            ms=1000,
            seq=7,
            ax_g=0.0,
            ay_g=0.0,
            az_g=1.0,
            gx_dps=0.0,
            gy_dps=0.0,
            gz_dps=0.0,
            temp_c=25.0,
            volts=(0.1, 0.2, 0.3, 0.4),
            mask=15,
            dist_cm=42,
            strength=800,
            tfl_temp_c=30.0,
        )
        parsed = parse_line(format_snap(snap))
        self.assertEqual(parsed, snap)
        messages = Parser().feed(format_snap(snap) + "\nPONG 0.1.0\n")
        self.assertEqual(messages[0], snap)
        self.assertEqual(messages[1].version, load()["firmware"]["version"])
        self.assertIn("SNAP <ms> <seq>", load()["firmware"]["snap"])

    def test_imu_rotation_and_camera_fov(self):
        turned = rotate_rpy((1.0, 0.0, 0.0), 0.0, 0.0, math.pi)
        self.assertAlmostEqual(turned[0], -1.0, places=6)
        self.assertAlmostEqual(turned[1], 0.0, places=6)
        thermal = load()["sensors"]["thermal"]
        model = intrinsics(thermal["width"], thermal["height"], thermal["horizontal_fov_deg"], thermal["vertical_fov_deg"])
        self.assertGreater(model["fx"], 0.0)
        camera = load()["sensors"]["camera"]
        self.assertIsNone(intrinsics(camera["width"], camera["height"], camera["horizontal_fov_deg"], camera["vertical_fov_deg"]))

    def test_contract_file_is_the_one_source(self):
        self.assertTrue(contract_path().is_file())
        self.assertEqual(saturation_effort_nm(), 10.34)


if __name__ == "__main__":
    unittest.main()
