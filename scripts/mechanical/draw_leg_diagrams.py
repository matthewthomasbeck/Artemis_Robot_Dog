#!/usr/bin/env python3
"""Side-profile leg triangles.

Comparison dogs use standing height minus actuator radius. Artemis uses the
three lengths in mechanical/research/README.md.
"""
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
def artemis_options():
    """Three equal-link stances. Each keeps 60 mm of straightening.

    Short is the shortest pair that reaches the next tread from a fixed hip.
    Medium hangs the calf straight down on that tread, so the plant does not
    twist the knee. Long is the longest pair whose plant at 6.5 kg is still
    inside 6 N·m.
    """
    riser, tread = 203.2, 279.4
    reserve = 60.0
    contact = 46.3 / 2.0 + 23.0 / 2.0
    air = 5.0
    foot_force = 6.5 * 9.81 / 2.0

    def pack(name, length, blurb):
        alpha = math.acos(1.0 - reserve / (2.0 * length))
        xk = length * math.sin(alpha)
        zk = length * math.cos(alpha)
        h = 2.0 * zk
        phi = math.asin((contact + air) / length)
        d = math.hypot(tread, riser - h)
        mid_x, mid_y = tread / 2.0, (h + riser) / 2.0
        ux, uy = tread / d, (riser - h) / d
        arm = math.sqrt(max(0.0, length * length - (d / 2.0) ** 2))
        knee_a = (mid_x - uy * arm, mid_y + ux * arm)
        knee_b = (mid_x + uy * arm, mid_y - ux * arm)
        knee = knee_a if knee_a[1] >= knee_b[1] else knee_b
        plant_moment = foot_force * abs(knee[0] - tread) / 1000.0
        return {
            "name": name,
            "L": length,
            "h": h,
            "xk": xk,
            "zk": zk,
            "alpha_deg": math.degrees(alpha),
            "knee_deg": 180.0 - 2.0 * math.degrees(alpha),
            "fold_deg": math.degrees(phi),
            "moment": foot_force * xk / 1000.0,
            "plant_moment": plant_moment,
            "straight_left": 2.0 * length - h,
            "blurb": blurb,
        }

    h_reach = (tread * tread + riser * riser) / (2.0 * riser)
    l_short = (h_reach + reserve) / 2.0
    # Calf vertical on the next tread: equal links, plant knee over the foot.
    l_medium = (tread * tread + (riser + reserve) ** 2) / (2.0 * (riser + reserve))
    lo, hi = l_short, 2000.0
    for _ in range(70):
        mid = (lo + hi) / 2.0
        if pack("long", mid, "")["plant_moment"] < 6.0:
            lo = mid
        else:
            hi = mid
    l_long = (lo + hi) / 2.0
    return [
        pack(
            "short",
            l_short,
            "Shortest pair that reaches the next tread from this hip height\n"
            "with 60 mm of straightening left. Clearance on the riser is 30 mm.",
        ),
        pack(
            "medium",
            l_medium,
            "The calf hangs straight down onto the next tread, so that plant\n"
            "does not twist the knee. Straightening left is 60 mm.",
        ),
        pack(
            "long",
            l_long,
            "Longest pair that can still plant the next tread at 6.5 kg.\n"
            "That plant uses the full 6 N·m. There is no weight left above the budget.",
        ),
    ]


def draw_artemis(spec, out_pdf):
    L = spec["L"]
    h = spec["h"]
    xk = spec["xk"]
    zk = spec["zk"]
    diameter = 46.3
    r = diameter / 2.0

    fig = plt.figure(figsize=(8.5, 11))
    ax = fig.add_axes([0.08, 0.18, 0.84, 0.72])

    gx0, gx1 = -130, xk + 160
    ax.plot([gx0, gx1], [0, 0], color="#111", lw=1.6, solid_capstyle="butt")
    step = 14 if xk < 250 else 28
    for gx in range(int(gx0) + 8, int(gx1), step):
        ax.plot([gx, gx - 7], [0, -8], color="#111", lw=0.6)

    ax.add_patch(Circle((0, h), r, fill=False, ec="#111", lw=1.3, zorder=3))
    ax.plot(0, h, marker="+", color="#111", ms=8, mew=1.0, zorder=4)
    ax.annotate(
        "diameter {} mm".format(mm(diameter)),
        xy=(r * 0.7, h + r * 0.7),
        xytext=(r + 18, h + r + 10),
        fontsize=8,
        arrowprops=dict(arrowstyle="-", color="#444", lw=0.6),
        ha="left",
        va="bottom",
    )

    ax.plot([0, 0], [0, h], color="#666", lw=0.9, ls=(0, (4, 3)), zorder=1)
    ax.plot([0, xk], [h, zk], color="#111", lw=2.2, solid_capstyle="round", zorder=2)
    ax.plot([xk, 0], [zk, 0], color="#111", lw=2.2, solid_capstyle="round", zorder=2)
    ax.plot([xk], [zk], "o", color="#111", ms=5, zorder=4)
    ax.plot([0], [0], "o", color="#111", ms=5, zorder=4)

    ax.text(xk + 16, (h + zk) / 2.0, "thigh\n{:.1f} mm".format(L), fontsize=8, ha="left", va="center")
    ax.text(xk + 16, zk * 0.42, "calf\n{:.1f} mm".format(L), fontsize=8, ha="left", va="center")

    arc_r = r + 18
    hip_ang = math.degrees(math.atan2(zk - h, xk))
    ax.add_patch(Arc((0, h), 2 * arc_r, 2 * arc_r, theta1=-90, theta2=hip_ang, color="#333", lw=0.9))
    ax.annotate(
        "{:.1f}° from vertical".format(spec["alpha_deg"]),
        xy=(0, h),
        xytext=(34, -18),
        textcoords="offset points",
        fontsize=8,
        ha="left",
        va="top",
        annotation_clip=False,
    )

    k_r = max(22.0, min(36.0, 0.08 * L))
    to_hip = math.degrees(math.atan2(h - zk, -xk))
    to_foot = math.degrees(math.atan2(-zk, -xk))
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
    ax.annotate(
        "{:.1f}°\nbetween links".format(spec["knee_deg"]),
        xy=(xk, zk),
        xytext=(22, 8),
        textcoords="offset points",
        fontsize=8,
        ha="left",
        va="center",
        annotation_clip=False,
    )

    dim_v(ax, -r - 40, 0, h, "hip to foot  {:.1f} mm".format(h))
    y_off = zk + k_r + 16
    ax.annotate(
        "",
        xy=(xk, y_off),
        xytext=(0, y_off),
        arrowprops=dict(arrowstyle="<->", color="#222", lw=0.8, shrinkA=0, shrinkB=0),
    )
    ax.plot([0, 0], [zk, y_off], color="#222", lw=0.6)
    ax.plot([xk, xk], [zk, y_off], color="#222", lw=0.6)
    ax.annotate(
        "knee offset {:.1f} mm".format(xk),
        xy=(xk, y_off),
        xytext=(8, 2),
        textcoords="offset points",
        fontsize=8,
        ha="left",
        va="bottom",
        annotation_clip=False,
    )

    ax.annotate("foot", xy=(0, 0), xytext=(12, 8), textcoords="offset points", fontsize=8, ha="left", va="bottom", annotation_clip=False)
    ax.annotate("hip axis", xy=(r, h), xytext=(8, 0), textcoords="offset points", fontsize=8, ha="left", va="center", annotation_clip=False)
    ax.annotate("knee", xy=(xk, zk), xytext=(8, -16), textcoords="offset points", fontsize=8, ha="left", va="top", annotation_clip=False)

    ax.set_aspect("equal")
    ax.set_xlim(gx0 - 20, xk + max(190, k_r + 80))
    ax.set_ylim(-36, h + r + 48)
    ax.axis("off")

    fig.suptitle("artemis   leg, side profile, {}".format(spec["name"]), fontsize=14, y=0.97, ha="center")
    fig.text(
        0.08,
        0.105,
        spec["blurb"] + "\n"
        "Each link is {L:.1f} mm. The hip is {h:.1f} mm over the foot, {a:.1f}° off vertical, "
        "with {left:.1f} mm of straightening left.\n"
        "Knee offset is {off:.1f} mm, so this stance asks the knee for {mom:.2f} N·m at 6.5 kg. "
        "The calf is 23 mm thick.\n"
        "The fold stop is {fold:.1f}°, with 5 mm of air against the 46.3 mm hip motor. "
        "The knee is drawn to one side.".format(
            L=L,
            h=h,
            a=spec["alpha_deg"],
            left=spec["straight_left"],
            off=xk,
            mom=spec["moment"],
            fold=spec["fold_deg"],
        ),
        fontsize=8,
        va="top",
        ha="left",
        color="#222",
        linespacing=1.45,
    )
    fig.savefig(out_pdf)
    plt.close(fig)
    print(
        spec["name"],
        "L", round(L, 2),
        "hip", round(h, 2),
        "offset", round(xk, 2),
        "stance_deg", round(spec["alpha_deg"], 2),
        "knee_deg", round(spec["knee_deg"], 2),
        "fold_deg", round(spec["fold_deg"], 2),
        "moment", round(spec["moment"], 3),
        "plant", round(spec["plant_moment"], 3),
        "straight_left", round(spec["straight_left"], 2),
    )


for _spec in artemis_options():
    draw_artemis(
        _spec,
        os.path.join(ROOT, "artemis", "leg_diagram-side_profile-{}.pdf".format(_spec["name"])),
    )
