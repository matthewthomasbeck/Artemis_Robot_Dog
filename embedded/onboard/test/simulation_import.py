"""Import the simulation helpers without making simulation a package."""

import sys
from pathlib import Path

_ROOT = Path(__file__).resolve().parents[3]
_SENSORS = _ROOT / "simulation" / "sensors"
if str(_SENSORS) not in sys.path:
    sys.path.insert(0, str(_SENSORS))

from packet import foot_voltage  # noqa: E402

__all__ = ["foot_voltage"]
