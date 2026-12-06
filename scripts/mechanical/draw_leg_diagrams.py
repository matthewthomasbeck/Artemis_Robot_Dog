#!/usr/bin/env python3
"""Side-profile leg triangles from standing height minus actuator radius."""
import math
import os

os.environ["MPLBACKEND"] = "Agg"
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Arc, Circle

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ROOT = os.path.join(REPO, "mechanical", "research", "robot_dogs")


def mm(v):
    return "{:.2f}".format(v).rstrip("0").rstrip(".")


def solve(H, D, L1, L2):
    r = D / 2.0
    h = H - r
    if L1 + L2 <= h or abs(L1 - L2) >= h:
        raise ValueError("links cannot close a triangle at this hip height")
    z = (h * h - L1 * L1 + L2 * L2) / (2.0 * h)
    x = math.sqrt(L2 * L2 - z * z)
    hip = math.degrees(math.acos((L1 * L1 + h * h - L2 * L2) / (2.0 * L1 * h)))
    knee = math.degrees(math.acos((L1 * L1 + L2 * L2 - h * h) / (2.0 * L1 * L2)))
    return r, h, x, z, hip, knee


def dim_v(ax, x, y0, y1, text, ha="right"):
    ax.annotate(
        "",
        xy=(x, y1),
        xytext=(x, y0),
        arrowprops=dict(arrowstyle="<->", color="#222", lw=0.8, shrinkA=0, shrinkB=0),
    )
    ax.plot([x - 6, x + 6], [y0, y0], color="#222", lw=0.6)
    ax.plot([x - 6, x + 6], [y1, y1], color="#222", lw=0.6)
    ax.text(x - 8, (y0 + y1) / 2.0, text, ha=ha, va="center", fontsize=8, color="#222", rotation=90)


def draw(dog, H, D, L1, L2, height_about, links_about, out_pdf):
    r, h, xk, zk, hip_deg, knee_deg = solve(H, D, L1, L2)
    about_h = "about " if height_about else ""
    about_L = "about " if links_about else ""
    about_derived = "about " if (height_about or links_about) else ""

    fig = plt.figure(figsize=(8.5, 11))
    ax = fig.add_axes([0.08, 0.16, 0.84, 0.74])

    # ground
    gx0, gx1 = -r - 130, xk + 90
    ax.plot([gx0, gx1], [0, 0], color="#111", lw=1.6, solid_capstyle="butt")
    for gx in [i for i in range(int(gx0) + 8, int(gx1), 14)]:
        ax.plot([gx, gx - 7], [0, -8], color="#111", lw=0.6)

    # standing-height line, tangent to the top of the actuator
    ax.plot([-r - 18, r + 28], [H, H], color="#111", lw=0.9)
    ax.text(r + 32, H, "standing height\n{}{} mm".format(about_h, mm(H)), ha="left", va="center", fontsize=8)

    # actuator, hip at its center, top of the case on the standing height
    ax.add_patch(Circle((0, h), r, fill=False, ec="#111", lw=1.3, zorder=3))
    ax.plot([0, 0], [h, H], color="#111", lw=0.7)
    ax.plot(0, h, marker="+", color="#111", ms=8, mew=1.0, zorder=4)
    ax.annotate(
        "radius {} mm".format(mm(r)),
        xy=(0, (h + H) / 2.0),
        xytext=(r + 10, h + r * 0.35),
        fontsize=8,
        arrowprops=dict(arrowstyle="-", color="#444", lw=0.6),
        ha="left",
        va="center",
    )

    # triangle: dashed hip-to-foot, solid links
    ax.plot([0, 0], [0, h], color="#666", lw=0.9, ls=(0, (4, 3)), zorder=1)
    ax.plot([0, xk], [h, zk], color="#111", lw=2.2, solid_capstyle="round", zorder=2)
    ax.plot([xk, 0], [zk, 0], color="#111", lw=2.2, solid_capstyle="round", zorder=2)
    ax.plot([xk], [zk], "o", color="#111", ms=5, zorder=4)
    ax.plot([0], [0], "o", color="#111", ms=5, zorder=4)

    # A deeply folded leg lies almost on the ground, so its labels sit above the links.
    folded = hip_deg > 60
    if folded:
        ax.text(
            xk * 0.62,
            h + 0.62 * (zk - h) + 8,
            "thigh\n{}{} mm".format(about_L, mm(L1)),
            fontsize=8,
            ha="center",
            va="bottom",
        )
        ax.text(
            xk * 0.40,
            zk * 0.40 + 10,
            "calf\n{}{} mm".format(about_L, mm(L2)),
            fontsize=8,
            ha="center",
            va="bottom",
        )
    else:
        ax.text(
            xk * 0.55 + 14,
            (h + zk) / 2.0 + 6,
            "thigh\n{}{} mm".format(about_L, mm(L1)),
            fontsize=8,
            ha="left",
            va="center",
        )
        ax.text(
            xk * 0.48 + 16,
            zk * 0.45,
            "calf\n{}{} mm".format(about_L, mm(L2)),
            fontsize=8,
            ha="left",
            va="center",
        )

    # short arc from straight down to the thigh. theta2 must be above theta1
    # or Matplotlib sweeps the long way around.
    hip_ang = math.degrees(math.atan2(zk - h, xk))
    arc_r = r + 18
    ax.add_patch(
        Arc(
            (0, h),
            2 * arc_r,
            2 * arc_r,
            theta1=-90,
            theta2=hip_ang,
            color="#333",
            lw=0.9,
        )
    )
    if folded:
        ax.text(
            xk * 0.36,
            h + 0.36 * (zk - h) - 12,
            "hip {}{:.0f}°\nfrom vertical".format(about_derived, hip_deg),
            fontsize=8,
            ha="left",
            va="top",
        )
    else:
        t = 0.34
        px = t * xk
        py = h + t * (zk - h)
        nx = -(zk - h) / L1
        ny = xk / L1
        ax.text(
            px + 26 * nx,
            py + 26 * ny,
            "hip {}{:.0f}°\nfrom vertical".format(about_derived, hip_deg),
            fontsize=8,
            ha="left",
            va="center",
        )

    # knee angle inside the triangle
    to_hip = math.degrees(math.atan2(h - zk, -xk))
    to_foot = math.degrees(math.atan2(-zk, -xk))
    # CCW sweep inside the triangle runs from to_hip up across 180 to to_foot
    k_r = 22 if folded else 36
    ax.add_patch(
        Arc(
            (xk, zk),
            2 * k_r,
            2 * k_r,
            theta1=to_hip,
            theta2=to_foot if to_foot > to_hip else to_foot + 360,
            color="#333",
            lw=0.9,
        )
    )
    if folded:
        ax.text(
            xk,
            zk + 12,
            "knee {}{:.0f}°\nbetween links".format(about_derived, knee_deg),
            fontsize=8,
            ha="center",
            va="bottom",
        )
    else:
        ax.text(
            xk - k_r - 8,
            zk,
            "knee {}{:.0f}°\nbetween links".format(about_derived, knee_deg),
            fontsize=8,
            ha="right",
            va="center",
        )

    dim_v(ax, -r - 28, 0, h, "hip axis  {}{} mm".format(about_derived, mm(h)))
    dim_v(ax, -r - 78, 0, H, "standing  {}{} mm".format(about_h, mm(H)))

    ax.text(8, 10, "foot", fontsize=8, ha="left", va="bottom")
    ax.text(xk + 6, zk, "knee", fontsize=8, ha="left", va="center")

    ax.set_aspect("equal")
    ax.set_xlim(gx0 - 10, xk + 150)
    ax.set_ylim(-28, H + 36)
    ax.axis("off")

    fig.suptitle("{}   leg, side profile".format(dog), fontsize=14, y=0.96, ha="center")
    fig.text(
        0.08,
        0.085,
        "Construction, not a measured stance.\n"
        "Hip height = standing height − actuator radius. The top of the actuator is taken as the standing height.\n"
        "The foot is drawn on the ground directly under the hip. The knee is drawn to one side;\n"
        "the description does not say which way the knee points.",
        fontsize=8,
        va="top",
        ha="left",
        color="#222",
        linespacing=1.45,
    )

    fig.savefig(out_pdf)
    plt.close(fig)
    print(dog, "hip", round(h, 1), "knee_xy", round(xk, 1), round(zk, 1), "hip_deg", round(hip_deg, 1), "knee_deg", round(knee_deg, 1))


draw(
    "anymal-2016",
    H=500,
    D=80,
    L1=250,
    L2=250,
    height_about=True,
    links_about=True,
    out_pdf=os.path.join(ROOT, "anymal-2016", "leg_diagram-side_profile.pdf"),
)
draw(
    "cheetah-mini",
    H=300,
    D=96,
    L1=209,
    L2=175,
    height_about=True,
    links_about=False,
    out_pdf=os.path.join(ROOT, "cheetah-mini", "leg_diagram-side_profile.pdf"),
)
draw(
    "go-2",
    H=400,
    D=96.5,
    L1=213,
    L2=213,
    height_about=False,
    links_about=False,
    out_pdf=os.path.join(ROOT, "go-2", "leg_diagram-side_profile.pdf"),
)
draw(
    "cheetah-3",
    H=200,
    D=96,
    L1=340,
    L2=340,
    height_about=False,
    links_about=False,
    out_pdf=os.path.join(ROOT, "cheetah-3", "leg_diagram-side_profile.pdf"),
)
