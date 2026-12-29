// Animation clips as keyframe data (degrees, frames at 30 fps) and a seekable evaluator.
// Conventions: shoulderPitch 0 = arm down, 90 = forward, 180 = up; shoulderRoll 0 = against body, 90 = straight out;
// hipPitch + = leg forward; headYaw + = to the left of the character; headPitch + = down; torsoPitch + = lean forward.
// Timings measured on the reference (reconstruction report D, section 8); rig-space angles are estimates.
import { evalTrack, Key } from "../core/ease";
import { Registry } from "../core/registry";

export type Pose = Record<string, number>;
export type Clip = { loop?: boolean; period?: number; tracks: Record<string, Key[]> };

export const clips = new Registry<Clip>("clip");
const both = (name: string, keys: Key[]) => ({ ["L." + name]: keys, ["R." + name]: keys });

clips.add("rest", { tracks: {} });
clips.add("shrugOut", { tracks: both("shoulderRoll", [{ f: 0, v: 0 }, { f: 2, v: 40, ease: "backOut" }, { f: 3, v: 42 }, { f: 15, v: 35, ease: "settle" }]) });
clips.add("wave", {
  tracks: {
    "R.shoulderPitch": [{ f: 0, v: 0 }, { f: 3, v: 165, ease: "snap" }, { f: 26, v: 165 }, { f: 28, v: 0, ease: "snap" }],
    "R.shoulderRoll": [{ f: 0, v: 0 }, { f: 3, v: 72, ease: "snap" }, { f: 8.75, v: 24, ease: "sine" }, { f: 14.5, v: 72, ease: "sine" }, { f: 20.25, v: 24, ease: "sine" }, { f: 26, v: 72, ease: "sine" }, { f: 28, v: 0, ease: "snap" }],
  },
});
clips.add("handUpQuick", { tracks: { "R.shoulderPitch": [{ f: 0, v: 0 }, { f: 2, v: 120, ease: "snap" }], "R.shoulderRoll": [{ f: 0, v: 0 }, { f: 2, v: 15, ease: "snap" }] } });
clips.add("pointUp", {
  tracks: {
    "R.shoulderPitch": [{ f: 0, v: 0 }, { f: 2, v: 135, ease: "snap" }, { f: 3, v: 145, ease: "backOut" }, { f: 5, v: 140 }, { f: 18, v: 140 }, { f: 20, v: 0, ease: "snap" }],
    "R.shoulderRoll": [{ f: 0, v: 0 }, { f: 3, v: 20, ease: "snap" }, { f: 18, v: 20 }, { f: 20, v: 0, ease: "snap" }],
  },
});
clips.add("armsUp", { tracks: { ...both("shoulderPitch", [{ f: 0, v: 0 }, { f: 2, v: 160, ease: "backOut" }]), ...both("shoulderRoll", [{ f: 0, v: 0 }, { f: 2, v: 20, ease: "snap" }]) } });
clips.add("castForward", { tracks: { "R.shoulderPitch": [{ f: 0, v: 0 }, { f: 7, v: 95, ease: "snap" }, { f: 9, v: 90 }], torsoPitch: [{ f: 0, v: 0 }, { f: 9, v: 0 }, { f: 11, v: -10, ease: "snap" }] } });
clips.add("castUpBoth", { tracks: { ...both("shoulderPitch", [{ f: 0, v: 0 }, { f: 4, v: 150, ease: "snap" }]), ...both("shoulderRoll", [{ f: 0, v: 0 }, { f: 4, v: 25, ease: "snap" }]) } });
clips.add("reachForward", { tracks: { "R.shoulderPitch": [{ f: 0, v: 0 }, { f: 3, v: 62, ease: "snap" }] } }); // arm held forward and down, as in S24
clips.add("presentPlate", { tracks: { "R.shoulderPitch": [{ f: 0, v: 0 }, { f: 14, v: 80, ease: "smooth" }] } });
clips.add("cheerLoop", {
  loop: true, period: 12,
  tracks: {
    "L.shoulderPitch": [{ f: 0, v: 150 }, { f: 6, v: 175, ease: "sine" }, { f: 12, v: 150, ease: "sine" }],
    "R.shoulderPitch": [{ f: 0, v: 175 }, { f: 6, v: 150, ease: "sine" }, { f: 12, v: 175, ease: "sine" }],
    ...both("shoulderRoll", [{ f: 0, v: 20 }]),
    rootY: [{ f: 0, v: 0 }, { f: 3, v: 0.15, ease: "sine" }, { f: 6, v: 0, ease: "sine" }, { f: 9, v: 0.15, ease: "sine" }, { f: 12, v: 0, ease: "sine" }],
  },
});
clips.add("walk", {
  loop: true, period: 20,
  tracks: {
    "L.shoulderPitch": [{ f: 0, v: -30 }, { f: 10, v: 30, ease: "sine" }, { f: 20, v: -30, ease: "sine" }],
    "R.shoulderPitch": [{ f: 0, v: 30 }, { f: 10, v: -30, ease: "sine" }, { f: 20, v: 30, ease: "sine" }],
    "L.hipPitch": [{ f: 0, v: 35 }, { f: 10, v: -35, ease: "sine" }, { f: 20, v: 35, ease: "sine" }],
    "R.hipPitch": [{ f: 0, v: -35 }, { f: 10, v: 35, ease: "sine" }, { f: 20, v: -35, ease: "sine" }],
  },
});
clips.add("runLeaning", {
  loop: true, period: 14,
  tracks: {
    torsoPitch: [{ f: 0, v: 28 }], ...both("shoulderPitch", [{ f: 0, v: -40 }]), headPitch: [{ f: 0, v: -25 }],
    "L.hipPitch": [{ f: 0, v: 55 }, { f: 7, v: -55, ease: "sine" }, { f: 14, v: 55, ease: "sine" }],
    "R.hipPitch": [{ f: 0, v: -55 }, { f: 7, v: 55, ease: "sine" }, { f: 14, v: -55, ease: "sine" }],
  },
});

// --- Expressive, continuous animation clips for cinematic character acting ---
// Gentle breathing and weight shift: the base layer under every standing shot.
clips.add("idleBreathe", {
  loop: true, period: 48,
  tracks: {
    rootY: [{ f: 0, v: 0 }, { f: 12, v: 0.045, ease: "sine" }, { f: 24, v: 0, ease: "sine" }, { f: 36, v: 0.045, ease: "sine" }, { f: 48, v: 0, ease: "sine" }],
    headPitch: [{ f: 0, v: 1.5 }, { f: 16, v: -2, ease: "sine" }, { f: 32, v: 2.5, ease: "sine" }, { f: 48, v: 1.5, ease: "sine" }],
    headYaw: [{ f: 0, v: -3 }, { f: 24, v: 3, ease: "sine" }, { f: 48, v: -3, ease: "sine" }],
    "L.shoulderRoll": [{ f: 0, v: 2 }, { f: 24, v: 5, ease: "sine" }, { f: 48, v: 2, ease: "sine" }],
    "R.shoulderRoll": [{ f: 0, v: 5 }, { f: 24, v: 2, ease: "sine" }, { f: 48, v: 5, ease: "sine" }],
  },
});
// Natural walk: counter-swinging arms and legs, subtle vertical bounce, head bob and forward lean.
const walkBase = (period: number, amp: number) => ({
  "L.shoulderPitch": [{ f: 0, v: -amp }, { f: period / 2, v: amp, ease: "sine" }, { f: period, v: -amp, ease: "sine" }],
  "R.shoulderPitch": [{ f: 0, v: amp }, { f: period / 2, v: -amp, ease: "sine" }, { f: period, v: amp, ease: "sine" }],
  "L.hipPitch": [{ f: 0, v: amp + 8 }, { f: period / 2, v: -(amp + 8), ease: "sine" }, { f: period, v: amp + 8, ease: "sine" }],
  "R.hipPitch": [{ f: 0, v: -(amp + 8) }, { f: period / 2, v: amp + 8, ease: "sine" }, { f: period, v: -(amp + 8), ease: "sine" }],
  rootY: [{ f: 0, v: 0 }, { f: period / 4, v: 0.11, ease: "sine" }, { f: period / 2, v: 0, ease: "sine" }, { f: (3 * period) / 4, v: 0.11, ease: "sine" }, { f: period, v: 0, ease: "sine" }],
  headPitch: [{ f: 0, v: 2 }, { f: period / 2, v: 5, ease: "sine" }, { f: period, v: 2, ease: "sine" }],
  headYaw: [{ f: 0, v: -2 }, { f: period / 2, v: 2, ease: "sine" }, { f: period, v: -2, ease: "sine" }],
  torsoPitch: [{ f: 0, v: 5 }],
  "L.shoulderRoll": [{ f: 0, v: 4 }], "R.shoulderRoll": [{ f: 0, v: 4 }],
});
clips.add("walkNatural", { loop: true, period: 20, tracks: walkBase(20, 38) });
clips.add("walkBrisk", { loop: true, period: 16, tracks: { ...walkBase(16, 46), torsoPitch: [{ f: 0, v: 10 }] } });
// Walking while holding the partner's hand: one arm reaches toward them, the other swings naturally.
clips.add("walkHoldL", {
  loop: true, period: 20,
  tracks: { ...walkBase(20, 34), "L.shoulderPitch": [{ f: 0, v: 72 }], "L.shoulderRoll": [{ f: 0, v: 24 }], "L.hipPitch": [{ f: 0, v: 40 }, { f: 10, v: -40, ease: "sine" }, { f: 20, v: 40, ease: "sine" }] },
});
clips.add("walkHoldR", {
  loop: true, period: 20,
  tracks: { ...walkBase(20, 34), "R.shoulderPitch": [{ f: 0, v: 72 }], "R.shoulderRoll": [{ f: 0, v: 24 }], "R.hipPitch": [{ f: 0, v: -40 }, { f: 10, v: 40, ease: "sine" }, { f: 20, v: -40, ease: "sine" }] },
});
// Small nod / double nod / head tilt toward the partner / shy look down.
clips.add("nodSoft", {
  tracks: {
    headPitch: [{ f: 0, v: 0 }, { f: 3, v: 13, ease: "snap" }, { f: 7, v: -2, ease: "sine" }, { f: 11, v: 9, ease: "sine" }, { f: 16, v: 0, ease: "sine" }],
    torsoPitch: [{ f: 0, v: 0 }, { f: 4, v: 5, ease: "snap" }, { f: 16, v: 0, ease: "sine" }],
    rootY: [{ f: 0, v: 0 }, { f: 4, v: -0.04, ease: "snap" }, { f: 16, v: 0, ease: "sine" }],
  },
});
clips.add("headTurnLeft", {
  tracks: {
    headYaw: [{ f: 0, v: 0 }, { f: 5, v: 32, ease: "snap" }, { f: 14, v: 28, ease: "sine" }, { f: 22, v: 22, ease: "sine" }],
    headRoll: [{ f: 0, v: 0 }, { f: 7, v: -7, ease: "snap" }],
    "L.shoulderRoll": [{ f: 0, v: 3 }, { f: 6, v: 10, ease: "snap" }],
  },
});
clips.add("headTurnRight", {
  tracks: {
    headYaw: [{ f: 0, v: 0 }, { f: 5, v: -32, ease: "snap" }, { f: 14, v: -28, ease: "sine" }, { f: 22, v: -22, ease: "sine" }],
    headRoll: [{ f: 0, v: 0 }, { f: 7, v: 7, ease: "snap" }],
    "R.shoulderRoll": [{ f: 0, v: 3 }, { f: 6, v: 10, ease: "snap" }],
  },
});
clips.add("shyTilt", {
  tracks: {
    headPitch: [{ f: 0, v: 0 }, { f: 5, v: 12, ease: "snap" }, { f: 18, v: 9, ease: "sine" }],
    headRoll: [{ f: 0, v: 0 }, { f: 5, v: 11, ease: "snap" }, { f: 18, v: 8, ease: "sine" }],
    "L.shoulderPitch": [{ f: 0, v: 0 }, { f: 5, v: 35, ease: "snap" }],
    "R.shoulderPitch": [{ f: 0, v: 0 }, { f: 5, v: 35, ease: "snap" }],
    "L.shoulderRoll": [{ f: 0, v: 0 }, { f: 5, v: 14, ease: "snap" }],
    "R.shoulderRoll": [{ f: 0, v: 0 }, { f: 5, v: 14, ease: "snap" }],
    rootY: [{ f: 0, v: 0 }, { f: 5, v: -0.06, ease: "snap" }],
  },
});
clips.add("leanIn", {
  tracks: {
    torsoPitch: [{ f: 0, v: 0 }, { f: 6, v: 12, ease: "snap" }, { f: 20, v: 10, ease: "sine" }],
    headPitch: [{ f: 0, v: 0 }, { f: 6, v: -6, ease: "snap" }],
    "L.shoulderPitch": [{ f: 0, v: 0 }, { f: 6, v: 22, ease: "snap" }],
    "R.shoulderPitch": [{ f: 0, v: 0 }, { f: 6, v: 22, ease: "snap" }],
    rootY: [{ f: 0, v: 0 }, { f: 6, v: -0.05, ease: "snap" }],
  },
});
clips.add("laughBounce", {
  loop: true, period: 14,
  tracks: {
    rootY: [{ f: 0, v: 0 }, { f: 3, v: 0.16, ease: "sine" }, { f: 7, v: 0, ease: "sine" }, { f: 10, v: 0.12, ease: "sine" }, { f: 14, v: 0, ease: "sine" }],
    headPitch: [{ f: 0, v: -8 }, { f: 7, v: 6, ease: "sine" }, { f: 14, v: -8, ease: "sine" }],
    headRoll: [{ f: 0, v: -5 }, { f: 7, v: 5, ease: "sine" }, { f: 14, v: -5, ease: "sine" }],
    "L.shoulderPitch": [{ f: 0, v: 55 }, { f: 7, v: 78, ease: "sine" }, { f: 14, v: 55, ease: "sine" }],
    "R.shoulderPitch": [{ f: 0, v: 78 }, { f: 7, v: 55, ease: "sine" }, { f: 14, v: 78, ease: "sine" }],
    "L.shoulderRoll": [{ f: 0, v: 26 }], "R.shoulderRoll": [{ f: 0, v: 26 }],
  },
});
// Rose choreography: draw from behind the back, present, offer, then accept with both arms.
clips.add("drawRose", {
  tracks: {
    "R.shoulderPitch": [{ f: 0, v: -20 }, { f: 5, v: 95, ease: "snap" }, { f: 12, v: 110, ease: "backOut" }],
    "R.shoulderRoll": [{ f: 0, v: 5 }, { f: 5, v: 18, ease: "snap" }],
    torsoPitch: [{ f: 0, v: 0 }, { f: 5, v: -6, ease: "snap" }, { f: 12, v: 2, ease: "sine" }],
    headRoll: [{ f: 0, v: -8 }, { f: 12, v: 5, ease: "snap" }],
    "L.shoulderRoll": [{ f: 0, v: 0 }, { f: 6, v: 22, ease: "snap" }],
  },
});
clips.add("offerRose", {
  tracks: {
    "R.shoulderPitch": [{ f: 0, v: 95 }, { f: 7, v: 78, ease: "sine" }],
    "R.shoulderRoll": [{ f: 0, v: 18 }, { f: 7, v: 30, ease: "sine" }],
    "L.shoulderPitch": [{ f: 0, v: 0 }, { f: 7, v: 28, ease: "snap" }],
    "L.shoulderRoll": [{ f: 0, v: 0 }, { f: 7, v: 18, ease: "snap" }],
    torsoPitch: [{ f: 0, v: 2 }, { f: 7, v: 11, ease: "snap" }],
    headPitch: [{ f: 0, v: 0 }, { f: 7, v: 8, ease: "snap" }],
    headYaw: [{ f: 0, v: 0 }, { f: 7, v: -8, ease: "snap" }],
  },
});
clips.add("acceptRose", {
  tracks: {
    "R.shoulderPitch": [{ f: 0, v: 0 }, { f: 6, v: 78, ease: "snap" }, { f: 14, v: 66, ease: "sine" }],
    "R.shoulderRoll": [{ f: 0, v: 0 }, { f: 6, v: 28, ease: "snap" }],
    "L.shoulderPitch": [{ f: 0, v: 0 }, { f: 6, v: 34, ease: "snap" }],
    headPitch: [{ f: 0, v: 0 }, { f: 6, v: 10, ease: "snap" }, { f: 14, v: -4, ease: "sine" }],
    headRoll: [{ f: 0, v: 0 }, { f: 8, v: 10, ease: "snap" }],
    torsoPitch: [{ f: 0, v: 0 }, { f: 8, v: 8, ease: "snap" }],
  },
});
clips.add("holdHandL", {
  tracks: {
    "L.shoulderPitch": [{ f: 0, v: 0 }, { f: 4, v: 70, ease: "snap" }],
    "L.shoulderRoll": [{ f: 0, v: 0 }, { f: 4, v: 22, ease: "snap" }],
    "R.shoulderRoll": [{ f: 0, v: 0 }, { f: 4, v: 8, ease: "snap" }],
    headYaw: [{ f: 0, v: 0 }, { f: 6, v: 12, ease: "sine" }],
    headRoll: [{ f: 0, v: 0 }, { f: 6, v: -7, ease: "sine" }],
    torsoPitch: [{ f: 0, v: 0 }, { f: 6, v: 6, ease: "sine" }],
  },
});
clips.add("holdHandR", {
  tracks: {
    "R.shoulderPitch": [{ f: 0, v: 0 }, { f: 4, v: 70, ease: "snap" }],
    "R.shoulderRoll": [{ f: 0, v: 0 }, { f: 4, v: 22, ease: "snap" }],
    "L.shoulderRoll": [{ f: 0, v: 0 }, { f: 4, v: 8, ease: "snap" }],
    headYaw: [{ f: 0, v: 0 }, { f: 6, v: -12, ease: "sine" }],
    headRoll: [{ f: 0, v: 0 }, { f: 6, v: 7, ease: "sine" }],
    torsoPitch: [{ f: 0, v: 0 }, { f: 6, v: 6, ease: "sine" }],
  },
});
clips.add("waveHello", {
  tracks: {
    "R.shoulderPitch": [{ f: 0, v: 0 }, { f: 3, v: 160, ease: "snap" }, { f: 22, v: 160 }, { f: 25, v: 20, ease: "snap" }],
    "R.shoulderRoll": [{ f: 0, v: 0 }, { f: 3, v: 65, ease: "snap" }, { f: 8, v: 25, ease: "sine" }, { f: 13, v: 65, ease: "sine" }, { f: 18, v: 25, ease: "sine" }, { f: 22, v: 65, ease: "sine" }, { f: 25, v: 5, ease: "snap" }],
    headRoll: [{ f: 0, v: 0 }, { f: 4, v: -8, ease: "snap" }, { f: 22, v: -5, ease: "sine" }, { f: 25, v: 0, ease: "sine" }],
    rootY: [{ f: 0, v: 0 }, { f: 4, v: 0.08, ease: "snap" }, { f: 25, v: 0, ease: "sine" }],
  },
});

// Side-by-side hand holding: the outer arm opens toward the partner walking alongside (+Z/-Z in world).
clips.add("linkHandsR", {
  tracks: {
    "R.shoulderRoll": [{ f: 0, v: 0 }, { f: 4, v: 46, ease: "snap" }],
    "R.shoulderPitch": [{ f: 0, v: 0 }, { f: 4, v: 18, ease: "snap" }],
    "L.shoulderRoll": [{ f: 0, v: 0 }, { f: 4, v: 8, ease: "snap" }],
    headYaw: [{ f: 0, v: 0 }, { f: 6, v: -16, ease: "sine" }],
    headRoll: [{ f: 0, v: 0 }, { f: 6, v: 8, ease: "sine" }],
    torsoPitch: [{ f: 0, v: 0 }, { f: 6, v: 6, ease: "sine" }],
  },
});
clips.add("linkHandsL", {
  tracks: {
    "L.shoulderRoll": [{ f: 0, v: 0 }, { f: 4, v: 46, ease: "snap" }],
    "L.shoulderPitch": [{ f: 0, v: 0 }, { f: 4, v: 18, ease: "snap" }],
    "R.shoulderRoll": [{ f: 0, v: 0 }, { f: 4, v: 8, ease: "snap" }],
    headYaw: [{ f: 0, v: 0 }, { f: 6, v: 16, ease: "sine" }],
    headRoll: [{ f: 0, v: 0 }, { f: 6, v: -8, ease: "sine" }],
    torsoPitch: [{ f: 0, v: 0 }, { f: 6, v: 6, ease: "sine" }],
  },
});
const walkLink = (period: number, side: "L" | "R") => ({
  loop: true, period,
  tracks: {
    ...walkBase(period, 34),
    [`${side}.shoulderRoll`]: [{ f: 0, v: 44 }],
    [`${side}.shoulderPitch`]: [{ f: 0, v: 18 }],
    [`${side}.hipPitch`]: side === "L"
      ? [{ f: 0, v: 40 }, { f: period / 2, v: -40, ease: "sine" }, { f: period, v: 40, ease: "sine" }]
      : [{ f: 0, v: -40 }, { f: period / 2, v: 40, ease: "sine" }, { f: period, v: -40, ease: "sine" }],
  },
});
clips.add("walkLinkR", walkLink(20, "R"));
clips.add("walkLinkL", walkLink(20, "L"));

/** pose of a clip at local frame f (frames since the clip started). Pure and seekable. */
export const evalClip = (id: string, f: number): Pose => {
  const c = clips.get(id);
  const lf = c.loop && c.period ? ((f % c.period) + c.period) % c.period : f;
  const pose: Pose = {};
  for (const [name, keys] of Object.entries(c.tracks)) pose[name] = evalTrack(keys, lf);
  return pose;
};
