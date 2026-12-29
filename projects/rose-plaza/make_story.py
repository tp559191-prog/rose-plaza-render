"""Generate the animated 20-shot 'Rose by the Plaza' choreography.

Continuous world-space motion for both characters across all cuts, expressive
clips layered on every actor in every frame, and sweeping multi-angle cameras.
No captions or on-screen text.
"""
import json, math

FPS = 30
DUR = 18.837333
TOTAL = round(DUR * FPS)  # 565 frames

# Musical accent boundaries (seconds)
BOUNDS = [0.0, 0.8, 1.9, 2.6, 3.4, 4.4, 5.4, 6.0, 7.0, 7.8, 8.8, 9.8,
          10.5, 11.2, 12.2, 13.3, 14.2, 15.2, 15.8, 16.9, DUR]
FRAMES = [round(b * FPS) for b in BOUNDS]
FRAMES[-1] = TOTAL
for i in range(1, len(FRAMES)):
    if FRAMES[i] <= FRAMES[i - 1]:
        FRAMES[i] = FRAMES[i - 1] + 1
FRAMES[-1] = TOTAL


def length(i):
    return FRAMES[i + 1] - FRAMES[i]


def lerp(a, b, u):
    return [round(x + (y - x) * u, 3) for x, y in zip(a, b)]


def pos_at(t, table):
    """Continuous piecewise-linear character position at time t (seconds)."""
    if t <= table[0][0]:
        return table[0][1]
    for i in range(1, len(table)):
        t0, p0 = table[i - 1]
        t1, p1 = table[i]
        if t <= t1:
            return lerp(p0, p1, (t - t0) / (t1 - t0))
    return table[-1][1]


# --- continuous character trajectories -------------------------------------
BOY_TRACK = [
    (0.0, [9.0, -0.5]), (1.9, [5.4, -0.6]), (3.4, [3.4, -0.7]),
    (4.4, [2.9, -0.8]), (6.0, [2.9, -0.8]), (7.0, [1.0, -0.9]),
    (7.8, [0.9, -0.9]), (10.5, [0.75, -1.0]), (11.2, [0.5, -1.7]),
    (15.8, [-9.0, -1.7]), (18.84, [-10.2, -1.7]),
]
GIRL_TRACK = [
    (0.0, [-1.4, -1.2]), (3.4, [-1.3, -1.2]), (5.4, [-1.1, -1.15]),
    (7.0, [-0.95, -1.1]), (8.8, [-0.9, -1.05]), (10.5, [-0.8, -1.0]),
    (11.2, [0.5, -0.8]), (15.8, [-9.0, -0.8]), (18.84, [-10.2, -0.8]),
]


def global_frame(f):
    """Convert a frame local to the shot currently being built into an absolute frame."""
    return FRAMES[len(shots)] + f


def boy(f):
    return pos_at(BOUNDS[0] + global_frame(f) / FPS, BOY_TRACK)


def girl(f):
    return pos_at(BOUNDS[0] + global_frame(f) / FPS, GIRL_TRACK)


# --- shorthand --------------------------------------------------------------
F = lambda f, v: {"f": f, "v": v}
C = lambda clip, at=0: {"clip": clip, "at": at}
YK = lambda *pairs: [{"f": f, "v": v, "ease": e} for f, v, e in pairs]


def orbit(target, radius, az_deg, height):
    """Camera position on an arc around target: az 0 = +Z front, +90 = +X right."""
    a = math.radians(az_deg)
    return [round(target[0] + radius * math.sin(a), 2), round(height, 2),
            round(target[2] + radius * math.cos(a), 2)]


def mid(f, y=3.8):
    b, g = boy(f), girl(f)
    return [round((b[0] + g[0]) / 2, 2), y, round((b[1] + g[1]) / 2, 2)]


def cam(keys, fov=47, roll=None, shake=None):
    c = {"fov": fov, "keys": keys}
    if roll is not None:
        c["roll"] = roll
    if shake:
        c["shake"] = shake
    return c


def K(f, target, radius, az, height, ease="linear"):
    k = {"f": f, "pos": orbit(target, radius, az, height), "target": target}
    if ease != "linear":
        k["ease"] = ease
    return k


def bow():
    """White bow above the girl's head; follows her through every shot."""
    return {"type": "props", "follow": 1, "lag": 0, "items": [
        {"shape": "box", "pos": [-0.28, 5.55, 0.05], "size": [0.28, 0.18, 0.10], "color": "#f5f5f5", "rotZ": 0.35},
        {"shape": "box", "pos": [0.28, 5.55, 0.05], "size": [0.28, 0.18, 0.10], "color": "#f5f5f5", "rotZ": -0.35},
        {"shape": "box", "pos": [0.0, 5.55, 0.05], "size": [0.12, 0.12, 0.12], "color": "#ffffff"},
    ]}


def petals(t0):
    """Continuous drifting rose petals across all shots."""
    return {"type": "petals", "count": 85, "box": [36, 13, 24], "centre": [0, 5, -3],
            "size": 0.22, "fixedSeed": 7, "tOffset": round(t0 * FPS),
            "color": "#ffb3c6", "color2": "#ffe3eb", "wind": [0.85, 0.2]}


def heart():
    """Pulsing blocky heart tied to the two characters' linked hands."""
    return {"type": "linkHeart", "between": [0, 1], "hands": ["L", "R"], "pulse": 0.09}


def actor(character, pos, yaw=0, yaw_keys=None, clips=None, faces=None,
          path=None, look=None, prop=None, prop_hand=None):
    a = {"character": character, "pos": pos, "yaw": yaw,
         "clips": clips if clips is not None else [C("idleBreathe", -100)],
         "faces": faces or [F(0, "bigHappy")]}
    if yaw_keys:
        a["yawKeys"] = yaw_keys
    if path:
        a["path"] = path
    if look:
        a["look"] = look
    if prop:
        a["prop"] = prop
    if prop_hand:
        a["propHand"] = prop_hand
    return a


def walk_path(fn, s, e):
    """Linear path across this shot, sampled from the continuous track."""
    return [{"f": s, "pos": fn(s)}, {"f": e, "pos": fn(e)}]


shots = []

def add(sid, look, actors, camera, vfx=None, t0=0.0, shadow_focus=None,
        shadow_extent=40, set_params=None, motion_blur="auto"):
    i = len(shots)
    n = length(i)
    s = {
        "id": sid, "frames": n, "set": "tabletPlaza", "look": look,
        "actors": actors, "camera": camera,
        "shadow": {"focus": shadow_focus if shadow_focus else mid(round(n / 2)), "extent": shadow_extent},
        "vfx": [bow(), petals(t0)] + (vfx or []),
        "motionBlur": motion_blur,
    }
    if set_params:
        s["setParams"] = set_params
    shots.append(s)


# ---------------------------------------------------------------------------
# S01 0.00-0.80  Establishing crane sweep: boy enters from the right
# ---------------------------------------------------------------------------
n = length(0)
add("s01_establish", "DAY_SUN", [
    actor("boy", boy(0), yaw=-90,
          yaw_keys=YK((0, -90, "sine"), (n, -84, "sine")),
          clips=[C("idleBreathe", -100), C("walkNatural", -100)],
          faces=[F(0, "bigHappy"), F(14, "smug")], path=walk_path(boy, 0, n)),
    actor("girl", girl(0), yaw=35,
          yaw_keys=YK((0, 35, "sine"), (n, 58, "sine")),
          clips=[C("idleBreathe", -100), C("headTurnRight", 6)],
          faces=[F(0, "happyArcs"), F(14, "dotSmile")]),
], cam([
    K(0, [1.0, 3.4, -1.0], 16, -15, 6.8, "easeInOutSine"),
    K(n, [2.6, 3.6, -0.9], 11.5, 28, 4.2, "easeOutQuad"),
], 45), t0=BOUNDS[0], shadow_focus=[2, 0, -4], shadow_extent=55)

# S02 0.80-1.90  Low hero tracking dolly alongside the walking boy
n = length(1)
add("s02_boy_hero", "DAY_SUN", [
    actor("boy", boy(0), yaw=-88,
          yaw_keys=YK((0, -88, "sine"), (n, -78, "sine")),
          clips=[C("idleBreathe", -100), C("walkNatural", -100), C("nodSoft", 10)],
          faces=[F(0, "smug"), F(16, "bigHappy")], path=walk_path(boy, 0, n),
          look=[-0.02, 0.0]),
    actor("girl", girl(0), yaw=58,
          yaw_keys=YK((0, 58, "sine"), (n, 82, "sine")),
          clips=[C("idleBreathe", -100), C("headTurnLeft", 8)],
          faces=[F(0, "happyArcs")]),
], cam([
    K(0, boy(0)[0:1] + [3.8, boy(0)[1]], 5.6, 62, 2.6, "easeInOutSine"),
    K(n, [4.8, 3.7, -0.6], 6.4, 15, 3.6, "easeOutQuad"),
], 44, roll=-3), t0=BOUNDS[1], shadow_focus=[4, 0, -4], shadow_extent=40)

# S03 1.90-2.60  Whip pan from boy waving to the girl
n = length(2)
add("s03_whip_to_girl", "DAY_SUN", [
    actor("boy", boy(0), yaw=-80,
          yaw_keys=YK((0, -80, "sine"), (n, -92, "sine")),
          clips=[C("idleBreathe", -100), C("walkNatural", -100), C("waveHello", 2)],
          faces=[F(0, "bigHappy")], path=walk_path(boy, 0, n)),
    actor("girl", girl(0), yaw=82,
          yaw_keys=YK((0, 82, "sine"), (n, 94, "sine")),
          clips=[C("idleBreathe", -100), C("nodSoft", 10)],
          faces=[F(0, "bigHappy"), F(12, "dotSmile")]),
], cam([
    K(0, [5.0, 3.8, -0.6], 6.8, 25, 4.2, "snap"),
    K(10, [-1.0, 3.9, -1.2], 5.8, -12, 4.1, "easeOutQuad"),
    K(n, [-1.2, 4.0, -1.2], 5.2, -25, 4.4, "linear"),
], 47, shake=[{"f0": 7, "f1": 13, "ampDeg": [1.6, 0.9], "decay": 0.86}]),
    t0=BOUNDS[2], shadow_focus=[0, 0, -4], shadow_extent=50)

# S04 2.60-3.40  Girl's shy reaction, tight arc
n = length(3)
add("s04_girl_shy", "DAY_SUN", [
    actor("boy", boy(0), yaw=-92,
          yaw_keys=YK((0, -92, "sine"), (n, -98, "sine")),
          clips=[C("idleBreathe", -100), C("walkNatural", -100)],
          faces=[F(0, "bigHappy")], path=walk_path(boy, 0, n)),
    actor("girl", girl(0), yaw=94,
          yaw_keys=YK((0, 94, "sine"), (n, 102, "sine")),
          clips=[C("idleBreathe", -100), C("shyTilt", 2), C("nodSoft", 14)],
          faces=[F(0, "dotSmile"), F(12, "bigHappy")], look=[0.02, 0.0]),
], cam([
    K(0, [-1.2, 4.0, -1.2], 4.5, -38, 4.6, "easeInOutSine"),
    K(n, [-1.1, 4.1, -1.2], 4.0, 22, 4.0, "linear"),
], 44, roll=-4), t0=BOUNDS[3], shadow_focus=[-1, 0, -4], shadow_extent=32)

# S05 3.40-4.40  Over-the-shoulder push toward the girl waving
n = length(4)
add("s05_ots_wave", "DAY_SUN", [
    actor("boy", boy(0), yaw=-98,
          yaw_keys=YK((0, -98, "sine"), (n, -103, "sine")),
          clips=[C("idleBreathe", -100), C("walkNatural", -100), C("leanIn", 14)],
          faces=[F(0, "smug"), F(12, "bigHappy")], path=walk_path(boy, 0, n),
          look=[-0.02, 0.0]),
    actor("girl", girl(0), yaw=102,
          yaw_keys=YK((0, 102, "sine"), (n, 96, "sine")),
          clips=[C("idleBreathe", -100), C("waveHello", 4)],
          faces=[F(0, "bigHappy"), F(18, "laugh")]),
], cam([
    K(0, [-0.8, 4.0, -1.1], 9.5, 42, 4.6, "easeInOutSine"),
    K(n, [0.4, 3.9, -1.0], 6.2, 8, 4.1, "easeOutQuad"),
], 46), t0=BOUNDS[4], shadow_focus=[0, 0, -4], shadow_extent=38)

# S06 4.40-5.40  Girl turns & laughs, sweeping two-shot orbit
n = length(5)
add("s06_girl_turns", "DAY_SUN", [
    actor("boy", boy(0), yaw=-103,
          yaw_keys=YK((0, -103, "sine"), (n, -100, "sine")),
          clips=[C("idleBreathe", -100), C("leanIn", 10), C("nodSoft", 20)],
          faces=[F(0, "bigHappy"), F(16, "dotSmile")]),
    actor("girl", girl(0), yaw=96,
          yaw_keys=YK((0, 96, "sine"), (12, 70, "sine"), (n, 105, "sine")),
          clips=[C("idleBreathe", -100), C("laughBounce", 6)],
          faces=[F(0, "laugh"), F(18, "bigHappy")]),
], cam([
    K(0, [0.9, 3.8, -1.0], 7.8, -22, 4.8, "easeInOutQuad"),
    K(n, [0.8, 3.8, -1.0], 6.0, 38, 3.3, "linear"),
], 47), t0=BOUNDS[5], shadow_focus=[0, 0, -4], shadow_extent=36)

# S07 5.40-6.00  Quick eye-contact push on the boy
n = length(6)
add("s07_eye_boy", "DAY_SUN", [
    actor("boy", boy(0), yaw=-100,
          yaw_keys=YK((0, -100, "sine"), (n, -106, "sine")),
          clips=[C("idleBreathe", -100), C("nodSoft", 2), C("headTurnLeft", 8)],
          faces=[F(0, "smug"), F(8, "bigHappy")], path=walk_path(boy, 0, n),
          look=[-0.03, 0.0]),
    actor("girl", girl(0), yaw=105,
          clips=[C("idleBreathe", -100), C("shyTilt", 4)],
          faces=[F(0, "dotSmile")]),
], cam([
    K(0, [2.8, 4.1, -0.8], 6.8, 30, 4.0, "snap"),
    K(n, [2.7, 4.2, -0.8], 3.8, 62, 4.6, "easeOutQuad"),
], 44, roll=5), t0=BOUNDS[6], shadow_focus=[2, 0, -4], shadow_extent=30)

# S08 6.00-7.00  Boy strides in; low sweeping dolly on the music peak
n = length(7)
add("s08_approach", "DAY_SUN", [
    actor("boy", boy(0), yaw=-106,
          yaw_keys=YK((0, -106, "sine"), (n, -100, "sine")),
          clips=[C("idleBreathe", -100), C("walkBrisk", -100), C("drawRose", 16)],
          faces=[F(0, "bigHappy")], path=walk_path(boy, 0, n), prop="rose"),
    actor("girl", girl(0), yaw=105,
          yaw_keys=YK((0, 105, "sine"), (n, 96, "sine")),
          clips=[C("idleBreathe", -100), C("leanIn", 6), C("headTurnLeft", 16)],
          faces=[F(0, "bigHappy"), F(20, "happyArcs")]),
], cam([
    K(0, [1.9, 3.7, -1.0], 7.2, 72, 2.8, "easeInOutSine"),
    K(n, [0.0, 3.8, -1.0], 4.8, 10, 4.4, "linear"),
], 46, shake=[{"f0": 0, "f1": 7, "ampDeg": [1.2, 0.6], "decay": 0.84}]),
    t0=BOUNDS[7], shadow_focus=[0, 0, -4], shadow_extent=42)

# S09 7.00-7.80  Girl's close-up as the boy stops and prepares the rose
n = length(8)
add("s09_girl_close", "DAY_SUN", [
    actor("boy", boy(0), yaw=-100,
          clips=[C("idleBreathe", -100), C("walkBrisk", -100), C("drawRose", 6)],
          faces=[F(0, "smug"), F(10, "bigHappy")], path=walk_path(boy, 0, n), prop="rose"),
    actor("girl", girl(0), yaw=96,
          yaw_keys=YK((0, 96, "sine"), (n, 102, "sine")),
          clips=[C("idleBreathe", -100), C("shyTilt", 2), C("nodSoft", 14)],
          faces=[F(0, "dotSmile"), F(12, "bigHappy")], look=[0.03, 0.0]),
], cam([
    K(0, [-0.9, 4.1, -1.1], 4.9, 32, 4.6, "easeInOutQuad"),
    K(n, [-0.9, 4.1, -1.1], 4.2, -18, 4.2, "linear"),
], 43, roll=-3), t0=BOUNDS[8], shadow_focus=[-1, 0, -4], shadow_extent=30)

# S10 7.80-8.80  Rose reveal hero arc
n = length(9)
add("s10_rose_reveal", "DAY_SUN", [
    actor("boy", boy(0), yaw=-100,
          yaw_keys=YK((0, -100, "sine"), (n, -108, "sine")),
          clips=[C("idleBreathe", -100), C("drawRose", -18), C("offerRose", 10)],
          faces=[F(0, "bigHappy"), F(18, "dotSmile")], prop="rose"),
    actor("girl", girl(0), yaw=102,
          clips=[C("idleBreathe", -100), C("leanIn", 6), C("shyTilt", 16)],
          faces=[F(0, "bigHappy"), F(16, "laugh")]),
], cam([
    K(0, [0.2, 3.6, -1.0], 4.6, 52, 2.7, "easeInOutSine"),
    K(n, [0.1, 3.7, -1.0], 5.4, -26, 4.9, "linear"),
], 45, roll=3), t0=BOUNDS[9], shadow_focus=[0, 0, -4], shadow_extent=30)

# S11 8.80-9.80  Rose offer, orbit around the joined hands
n = length(10)
add("s11_rose_offer", "DAY_SUN", [
    actor("boy", boy(0), yaw=-108,
          yaw_keys=YK((0, -108, "sine"), (n, -102, "sine")),
          clips=[C("idleBreathe", -100), C("offerRose", -10), C("leanIn", 14)],
          faces=[F(0, "dotSmile"), F(14, "bigHappy")], path=walk_path(boy, 0, n), prop="rose"),
    actor("girl", girl(0), yaw=98,
          clips=[C("idleBreathe", -100), C("acceptRose", 6)],
          faces=[F(0, "bigHappy"), F(14, "laugh")], path=walk_path(girl, 0, n)),
], cam([
    K(0, [0.0, 3.6, -1.0], 5.4, -30, 3.6, "easeInOutSine"),
    K(n, [0.0, 3.7, -1.0], 4.6, 40, 4.5, "linear"),
], 47, roll=4), t0=BOUNDS[10], shadow_focus=[0, 0, -4], shadow_extent=32)

# S12 9.80-10.50  Girl accepts & holds the rose
n = length(11)
add("s12_accept", "DAY_SUN", [
    actor("boy", boy(0), yaw=-102,
          clips=[C("idleBreathe", -100), C("nodSoft", 4)],
          faces=[F(0, "bigHappy")], path=walk_path(boy, 0, n)),
    actor("girl", girl(0), yaw=98,
          yaw_keys=YK((0, 98, "sine"), (n, 90, "sine")),
          clips=[C("idleBreathe", -100), C("acceptRose", -6), C("nodSoft", 10)],
          faces=[F(0, "happyArcs"), F(10, "bigHappy")],
          path=walk_path(girl, 0, n), prop="rose", prop_hand="R", look=[0.02, 0.0]),
], cam([
    K(0, [-0.8, 4.1, -1.0], 4.0, 18, 4.7, "sine"),
    K(n, [-0.8, 4.1, -1.0], 3.6, -35, 4.0, "linear"),
], 43, roll=-3), t0=BOUNDS[11], shadow_focus=[-1, 0, -4], shadow_extent=28)

# S13 10.50-11.20  Shy smile together, turning into the walk
n = length(12)
add("s13_turn_together", "DAY_SUN", [
    actor("boy", boy(0), yaw=-102,
          yaw_keys=YK((0, -102, "sine"), (n, -90, "sine")),
          clips=[C("idleBreathe", -100), C("shyTilt", 0), C("nodSoft", 10)],
          faces=[F(0, "bigHappy"), F(10, "dotSmile")], path=walk_path(boy, 0, n)),
    actor("girl", girl(0), yaw=90,
          yaw_keys=YK((0, 90, "easeInOutSine"), (n, -90, "easeInOutSine")),
          clips=[C("idleBreathe", -100), C("shyTilt", 2)],
          faces=[F(0, "dotSmile"), F(10, "bigHappy")],
          path=walk_path(girl, 0, n), prop="rose", prop_hand="R"),
], cam([
    K(0, [0.2, 3.9, -1.2], 6.8, -25, 4.5, "snap"),
    K(n, [0.2, 3.9, -1.2], 5.8, 58, 4.2, "easeOutQuad"),
], 48, shake=[{"f0": 3, "f1": 9, "ampDeg": [1.3, 0.7], "decay": 0.85}]),
    t0=BOUNDS[12], shadow_focus=[0, 0, -4], shadow_extent=35)

# S14 11.20-12.20  Hands link & heart appears: intimate low tracking shot
n = length(13)
add("s14_link_hands", "DAY_SUN", [
    actor("boy", boy(0), yaw=-90,
          clips=[C("idleBreathe", -100), C("walkLinkL", -100)],
          faces=[F(0, "dotSmile"), F(16, "bigHappy")], path=walk_path(boy, 0, n)),
    actor("girl", girl(0), yaw=-90,
          clips=[C("idleBreathe", -100), C("walkLinkR", -100), C("laughBounce", 12)],
          faces=[F(0, "bigHappy"), F(16, "happyArcs")],
          path=walk_path(girl, 0, n), prop="rose", prop_hand="R"),
], cam([
    K(0, mid(0, 3.7), 5.6, 28, 3.0, "easeInOutSine"),
    K(n, mid(n, 3.8), 4.8, -32, 4.6, "linear"),
], 46, roll=5), vfx=[heart()], t0=BOUNDS[13], shadow_extent=38)

# S15 12.20-13.30  Walking together: front tracking arc
n = length(14)
add("s15_walk_front", "DAY_SUN", [
    actor("boy", boy(0), yaw=-90,
          clips=[C("idleBreathe", -100), C("walkLinkL", -100), C("nodSoft", 10)],
          faces=[F(0, "bigHappy")], path=walk_path(boy, 0, n)),
    actor("girl", girl(0), yaw=-90,
          clips=[C("idleBreathe", -100), C("walkLinkR", -100)],
          faces=[F(0, "happyArcs"), F(16, "bigHappy")],
          path=walk_path(girl, 0, n), prop="rose", prop_hand="R"),
], cam([
    K(0, mid(0, 3.8), 7.5, 12, 4.2, "easeInOutQuad"),
    K(n, mid(n, 3.8), 6.2, -45, 3.5, "linear"),
], 47), vfx=[heart()], t0=BOUNDS[14], shadow_extent=45)

# S16 13.30-14.20  Romantic crane up & they glance at each other
n = length(15)
add("s16_crane_glance", "DAY_SUN", [
    actor("boy", boy(0), yaw=-90,
          yaw_keys=YK((0, -90, "sine"), (14, -62, "sine"), (n, -90, "sine")),
          clips=[C("idleBreathe", -100), C("walkLinkL", -100)],
          faces=[F(0, "bigHappy"), F(14, "dotSmile")],
          path=walk_path(boy, 0, n), look=[-0.02, 0.0]),
    actor("girl", girl(0), yaw=-90,
          yaw_keys=YK((0, -90, "sine"), (14, -118, "sine"), (n, -90, "sine")),
          clips=[C("idleBreathe", -100), C("walkLinkR", -100), C("laughBounce", 8)],
          faces=[F(0, "bigHappy"), F(14, "laugh")],
          path=walk_path(girl, 0, n), prop="rose", prop_hand="R", look=[0.02, 0.0]),
], cam([
    K(0, mid(0, 3.6), 9.0, -45, 3.2, "easeInOutSine"),
    K(n, mid(n, 3.8), 12.5, 12, 7.6, "linear"),
], 46, roll=-3), vfx=[heart()], t0=BOUNDS[15], shadow_extent=55)

# S17 14.20-15.20  Over-the-shoulder laughs while walking hand-in-hand
n = length(16)
add("s17_walk_laugh", "DAY_SUN", [
    actor("boy", boy(0), yaw=-90,
          clips=[C("idleBreathe", -100), C("walkLinkL", -100), C("headTurnLeft", 6)],
          faces=[F(0, "bigHappy"), F(14, "laugh")], path=walk_path(boy, 0, n)),
    actor("girl", girl(0), yaw=-90,
          clips=[C("idleBreathe", -100), C("walkLinkR", -100), C("laughBounce", 4)],
          faces=[F(0, "laugh"), F(18, "bigHappy")],
          path=walk_path(girl, 0, n), prop="rose", prop_hand="R"),
], cam([
    K(0, mid(0, 3.9), 5.2, 32, 4.0, "easeInOutSine"),
    K(n, mid(n, 3.9), 4.6, 82, 4.5, "linear"),
], 45, roll=4), vfx=[heart()], t0=BOUNDS[16], shadow_extent=38)

# S18 15.20-15.80  Dusk shift whip arc as they slow and turn toward each other
n = length(17)
add("s18_dusk_whip", "DUSK_MAGENTA", [
    actor("boy", boy(0), yaw=-90,
          yaw_keys=YK((0, -90, "sine"), (n, -45, "sine")),
          clips=[C("idleBreathe", -100), C("walkLinkL", -100)],
          faces=[F(0, "bigHappy")], path=walk_path(boy, 0, n)),
    actor("girl", girl(0), yaw=-90,
          yaw_keys=YK((0, -90, "sine"), (n, -135, "sine")),
          clips=[C("idleBreathe", -100), C("walkLinkR", -100), C("shyTilt", 4)],
          faces=[F(0, "bigHappy"), F(10, "dotSmile")],
          path=walk_path(girl, 0, n), prop="rose", prop_hand="R"),
], cam([
    K(0, mid(0, 3.9), 6.2, 80, 4.0, "snap"),
    K(n, mid(n, 4.0), 4.4, -20, 4.8, "easeOutQuad"),
], 46, roll=7, shake=[{"f0": 0, "f1": 6, "ampDeg": [1.5, 0.8], "decay": 0.84}]),
    vfx=[heart()], t0=BOUNDS[17], shadow_extent=45,
    set_params={"houses": {"lit": 0.7}})

# S19 15.80-16.90  Final romantic close two-shot, facing camera & each other
n = length(18)
add("s19_final_close", "DUSK_MAGENTA", [
    actor("boy", boy(0), yaw=-45,
          yaw_keys=YK((0, -45, "easeInOutSine"), (n, 15, "sine")),
          clips=[C("idleBreathe", -100), C("leanIn", 4), C("holdHandL", 8)],
          faces=[F(0, "bigHappy"), F(18, "dotSmile")],
          path=walk_path(boy, 0, n), look=[-0.03, 0.0]),
    actor("girl", girl(0), yaw=-135,
          yaw_keys=YK((0, -135, "easeInOutSine"), (n, -15, "sine")),
          clips=[C("idleBreathe", -100), C("shyTilt", 2), C("laughBounce", 14)],
          faces=[F(0, "bigHappy"), F(18, "laugh")],
          path=walk_path(girl, 0, n), prop="rose", prop_hand="R", look=[0.03, 0.0]),
], cam([
    K(0, [-9.5, 4.0, -1.25], 5.0, -20, 4.4, "easeInOutSine"),
    K(n, [-9.9, 4.0, -1.25], 4.2, 25, 4.1, "linear"),
], 44, roll=-2), vfx=[heart()], t0=BOUNDS[18], shadow_extent=38,
    set_params={"houses": {"lit": 0.7}})

# S20 16.90-18.84  Grand sunset crane pull-back, still alive with gesture & petals
n = length(19)
add("s20_pullback_hold", "DUSK_MAGENTA", [
    actor("boy", boy(0), yaw=15,
          yaw_keys=YK((0, 15, "sine"), (n, 32, "sine")),
          clips=[C("idleBreathe", -100), C("nodSoft", 8), C("headTurnLeft", 26)],
          faces=[F(0, "dotSmile"), F(26, "bigHappy")], look=[-0.02, 0.0]),
    actor("girl", girl(0), yaw=-15,
          yaw_keys=YK((0, -15, "sine"), (n, -32, "sine")),
          clips=[C("idleBreathe", -100), C("laughBounce", 12), C("shyTilt", 34)],
          faces=[F(0, "laugh"), F(26, "bigHappy")],
          prop="rose", prop_hand="R", look=[0.02, 0.0]),
], cam([
    K(0, [-10.0, 3.9, -1.25], 4.4, 25, 4.3, "easeOutQuad"),
    K(40, [-9.8, 3.6, -1.4], 11.5, -5, 6.8, "easeOutQuad"),
    K(n, [-9.6, 3.4, -1.6], 16.0, -28, 8.2, "linear"),
], 45), vfx=[heart()], t0=BOUNDS[19], shadow_focus=[-9, 0, -5], shadow_extent=65,
    set_params={"houses": {"lit": 0.7}})

# --- write outputs ----------------------------------------------------------
total = sum(s["frames"] for s in shots)
assert total == TOTAL, f"frame total {total} != {TOTAL}"
cast = json.load(open("projects/rose-plaza/cast.json"))
shots_file = {"fps": FPS, "width": 720, "height": 960, "shots": shots, "cast": cast}
final = {"shots": shots_file, "captions": [], "audio": "audio/rose-plaza.wav"}
open("projects/rose-plaza/final.json", "w").write(json.dumps(final, indent=1))
open("projects/rose-plaza/story_raw.json", "w").write(json.dumps(shots_file, indent=1))
print("shots", len(shots), "total frames", total)
