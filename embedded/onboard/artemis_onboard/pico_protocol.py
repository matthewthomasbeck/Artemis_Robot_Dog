"""Parser for the Pico snapshot line.

The Pico owns the sensor clock. The Pi sends STREAM and then only reads.
LD19 packets stay on their own line because the lidar is a continuous stream.
"""

from __future__ import annotations

from dataclasses import dataclass


@dataclass
class Snap:
    ms: int
    seq: int
    ax_g: float
    ay_g: float
    az_g: float
    gx_dps: float
    gy_dps: float
    gz_dps: float
    temp_c: float
    volts: tuple[float, float, float, float]
    # Bit 0 is AIN0. A set bit means that channel converted since the previous SNAP.
    mask: int
    dist_cm: int
    strength: int
    tfl_temp_c: float

    @property
    def has_range(self) -> bool:
        return self.dist_cm >= 0


@dataclass
class Ld19Packet:
    ms: int
    raw: bytes


@dataclass
class Status:
    states: dict[str, str]


@dataclass
class Pong:
    version: str


def format_snap(snap: Snap) -> str:
    volts = snap.volts
    return (
        f"SNAP {snap.ms} {snap.seq} "
        f"{snap.ax_g:.6f} {snap.ay_g:.6f} {snap.az_g:.6f} "
        f"{snap.gx_dps:.6f} {snap.gy_dps:.6f} {snap.gz_dps:.6f} {snap.temp_c:.6f} "
        f"{volts[0]:.6f} {volts[1]:.6f} {volts[2]:.6f} {volts[3]:.6f} "
        f"{snap.mask} {snap.dist_cm} {snap.strength} {snap.tfl_temp_c:.6f}"
    )


def parse_line(line: str):
    text = line.strip()
    if not text:
        return None
    parts = text.split()
    kind = parts[0]
    if kind == "SNAP":
        if len(parts) != 18:
            raise ValueError(f"SNAP has {len(parts) - 1} fields, expected 17")
        return Snap(
            ms=int(parts[1]),
            seq=int(parts[2]),
            ax_g=float(parts[3]),
            ay_g=float(parts[4]),
            az_g=float(parts[5]),
            gx_dps=float(parts[6]),
            gy_dps=float(parts[7]),
            gz_dps=float(parts[8]),
            temp_c=float(parts[9]),
            volts=(float(parts[10]), float(parts[11]), float(parts[12]), float(parts[13])),
            mask=int(parts[14]),
            dist_cm=int(parts[15]),
            strength=int(parts[16]),
            tfl_temp_c=float(parts[17]),
        )
    if kind == "LDP":
        if len(parts) != 3 or len(parts[2]) != 94:
            raise ValueError("LDP expects a timestamp and 94 hex characters")
        return Ld19Packet(ms=int(parts[1]), raw=bytes.fromhex(parts[2]))
    if kind == "PONG":
        if len(parts) != 2:
            raise ValueError("PONG expects a version")
        return Pong(version=parts[1])
    if kind == "STATUS":
        states = {}
        for field in parts[1:]:
            name, value = field.split("=", 1)
            states[name] = value
        return Status(states=states)
    if kind in ("LOG", "STREAM"):
        return None
    return None


class Parser:
    """Collects bytes from the USB serial port and parses whole lines."""

    def __init__(self) -> None:
        self._pending = ""

    def feed(self, data: str) -> list:
        self._pending += data
        messages = []
        while "\n" in self._pending:
            line, self._pending = self._pending.split("\n", 1)
            parsed = parse_line(line.replace("\r", ""))
            if parsed is not None:
                messages.append(parsed)
        return messages
