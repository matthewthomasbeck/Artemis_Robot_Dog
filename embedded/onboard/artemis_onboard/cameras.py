"""Pinhole intrinsics from the contracted field of view.

Isaac Lab's camera and the Pi driver both use this, so a pixel is the same ray.
"""

from __future__ import annotations

import math


def intrinsics(width: int, height: int, horizontal_fov_deg, vertical_fov_deg):
    if horizontal_fov_deg is None or vertical_fov_deg is None:
        return None
    fx = (width / 2.0) / math.tan(math.radians(horizontal_fov_deg) / 2.0)
    fy = (height / 2.0) / math.tan(math.radians(vertical_fov_deg) / 2.0)
    return {
        "fx": fx,
        "fy": fy,
        "cx": width / 2.0,
        "cy": height / 2.0,
    }


def matrix(width: int, height: int, horizontal_fov_deg, vertical_fov_deg):
    model = intrinsics(width, height, horizontal_fov_deg, vertical_fov_deg)
    if model is None:
        return None
    return [
        model["fx"],
        0.0,
        model["cx"],
        0.0,
        model["fy"],
        model["cy"],
        0.0,
        0.0,
        1.0,
    ]
