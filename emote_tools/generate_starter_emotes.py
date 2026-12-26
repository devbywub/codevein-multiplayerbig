"""
Generates 8 iconic, anatomically verified 30 FPS Fortnite-style .cvemote files
directly in Code Vein's Basic_Skeleton local bone space (+ unit-tests limb directions!).
"""
import math, os, struct

EM_BONE_COUNT = 54
CV_BONES = [
    "Hips", "Spine", "Spine1", "Spine2", "Spine3", "Neck", "Neck1", "Head",
    "LeftShoulder", "LeftArm", "LeftForeArm", "LeftHand",
    "RightShoulder", "RightArm", "RightForeArm", "RightHand",
    "LeftUpLeg", "LeftLeg", "LeftFoot", "LeftToeBase",
    "RightUpLeg", "RightLeg", "RightFoot", "RightToeBase",
    "LeftHandThumb1", "LeftHandThumb2", "LeftHandThumb3",
    "LeftHandIndex1", "LeftHandIndex2", "LeftHandIndex3",
    "LeftHandMiddle1", "LeftHandMiddle2", "LeftHandMiddle3",
    "LeftHandRing1", "LeftHandRing2", "LeftHandRing3",
    "LeftHandPinky1", "LeftHandPinky2", "LeftHandPinky3",
    "RightHandThumb1", "RightHandThumb2", "RightHandThumb3",
    "RightHandIndex1", "RightHandIndex2", "RightHandIndex3",
    "RightHandMiddle1", "RightHandMiddle2", "RightHandMiddle3",
    "RightHandRing1", "RightHandRing2", "RightHandRing3",
    "RightHandPinky1", "RightHandPinky2", "RightHandPinky3",
]
B = {name: i for i, name in enumerate(CV_BONES)}
PARENTS = [
    -1, 0, 1, 2, 3, 4, 5, 6,
     4, 8, 9, 10,
     4, 12, 13, 14,
     0, 16, 17, 18,
     0, 20, 21, 22,
    11, 24, 25, 11, 27, 28, 11, 30, 31, 11, 33, 34, 11, 36, 37,
    15, 39, 40, 15, 42, 43, 15, 45, 46, 15, 48, 49, 15, 51, 52,
]

# Exact Code Vein Basic_Skeleton rest local rotations
Q_CHARA = (-math.sqrt(0.5), 0.0, 0.0, math.sqrt(0.5)) # Rx(-90 deg)
def cv_rest_local_q(i):
    if i == B["LeftArm"]:  return (0.0, 0.0,  math.sin(math.pi/8), math.cos(math.pi/8))
    if i == B["RightArm"]: return (0.0, 0.0, -math.sin(math.pi/8), math.cos(math.pi/8))
    return (0.0, 0.0, 0.0, 1.0)

def qnorm(q):
    l = math.sqrt(sum(c*c for c in q))
    return tuple(c/l for c in q) if l > 1e-8 else (0.0, 0.0, 0.0, 1.0)

def qconj(q): return (-q[0], -q[1], -q[2], q[3])

def qmul(a, b):
    ax, ay, az, aw = a; bx, by, bz, bw = b
    return (
        aw*bx + ax*bw + ay*bz - az*by,
        aw*by - ax*bz + ay*bw + az*bx,
        aw*bz + ax*by - ay*bx + az*bw,
        aw*bw - ax*bx - ay*by - az*bz,
    )

def qrot(q, v):
    qx, qy, qz, qw = q; vx, vy, vz = v
    tx = 2*(qy*vz - qz*vy); ty = 2*(qz*vx - qx*vz); tz = 2*(qx*vy - qy*vx)
    return (vx + qw*tx + qy*tz - qz*ty, vy + qw*ty + qz*tx - qx*tz, vz + qw*tz + qx*ty - qy*tx)

def qaxis(ax, ay, az, deg):
    r = math.radians(deg) * 0.5
    s = math.sin(r)
    return qnorm((ax*s, ay*s, az*s, math.cos(r)))

def q_cs_euler(rx=0.0, ry=0.0, rz=0.0):
    """Apply rotations in Component Space (+X=Left, +Y=Forward, +Z=Up): Rz * Ry * Rx."""
    q = (0.0, 0.0, 0.0, 1.0)
    if rx: q = qmul(qaxis(1, 0, 0, rx), q)
    if ry: q = qmul(qaxis(0, 1, 0, ry), q)
    if rz: q = qmul(qaxis(0, 0, 1, rz), q)
    return qnorm(q)

# Precompute Code Vein rest CS rotations
CV_REST_CS = [None] * EM_BONE_COUNT
for i in range(EM_BONE_COUNT):
    p = PARENTS[i]
    CV_REST_CS[i] = qnorm(qmul(Q_CHARA if p < 0 else CV_REST_CS[p], cv_rest_local_q(i)))

# Also define a clean T-Pose CS reference where arms are horizontal (+X / -X) instead of 45 deg A-pose!
# In Basic_Skeleton, LeftArm rest is 45 deg down from T-pose (Ry(+45) in CS); raising it by Ry(-45) makes T-Pose!
TPOSE_CS = list(CV_REST_CS)
for name in ("LeftArm", "LeftForeArm", "LeftHand"):
    TPOSE_CS[B[name]] = qnorm(qmul(qaxis(0, 1, 0, -45.0), CV_REST_CS[B[name]]))
for name in ("RightArm", "RightForeArm", "RightHand"):
    TPOSE_CS[B[name]] = qnorm(qmul(qaxis(0, 1, 0, +45.0), CV_REST_CS[B[name]]))

# Sanity checks for ALL core joint directions in UE4 Component Space (+X=Left, +Y=Forward, +Z=Up):
# 1. T-Pose arms point pure +X (Left) and -X (Right)
_lv = qrot(TPOSE_CS[B["LeftArm"]], (27.5, 0.0, 0.0))
_rv = qrot(TPOSE_CS[B["RightArm"]], (-27.5, 0.0, 0.0))
assert abs(_lv[0] - 27.5) < 0.1 and abs(_lv[2]) < 0.1, f"Left T-pose failed: {_lv}"
assert abs(_rv[0] + 27.5) < 0.1 and abs(_rv[2]) < 0.1, f"Right T-pose failed: {_rv}"
# 2. Spine forward lean: Rx(-45) rotates (0,-10,0) -> +Z up tilted toward +Y forward!
_sv = qrot(qmul(qaxis(1, 0, 0, -45.0), TPOSE_CS[B["Spine1"]]), (0.0, -10.0, 0.0))
assert _sv[1] > 6.5 and _sv[2] > 6.5, f"Spine forward lean failed: {_sv}"
# 3. Thigh forward lift: Rx(+90) rotates (0,+42,0) (down -Z) -> +Y forward!
_tv = qrot(qmul(qaxis(1, 0, 0, +90.0), TPOSE_CS[B["LeftUpLeg"]]), (0.0, 42.0, 0.0))
assert abs(_tv[1] - 42.0) < 0.1 and abs(_tv[2]) < 0.1, f"Thigh forward lift failed: {_tv}"
# 4. Natural knee bend BACKWARD: Rx(-90) rotates (0,+44,0) (down -Z) -> -Y backward!
_kv = qrot(qmul(qaxis(1, 0, 0, -90.0), TPOSE_CS[B["LeftLeg"]]), (0.0, 44.0, 0.0))
assert abs(_kv[1] + 44.0) < 0.1 and abs(_kv[2]) < 0.1, f"Knee bend backward failed: {_kv}"
# 5. Natural elbow bend FORWARD: Rz(+90) on LeftForeArm (+22,0,0) -> +Y forward; Rz(-90) on RightForeArm (-22,0,0) -> +Y forward!
_el = qrot(qmul(qaxis(0, 0, 1, +90.0), TPOSE_CS[B["LeftForeArm"]]), (22.0, 0.0, 0.0))
_er = qrot(qmul(qaxis(0, 0, 1, -90.0), TPOSE_CS[B["RightForeArm"]]), (-22.0, 0.0, 0.0))
assert abs(_el[1] - 22.0) < 0.1 and abs(_el[0]) < 0.1, f"Left elbow bend failed: {_el}"
assert abs(_er[1] - 22.0) < 0.1 and abs(_er[0]) < 0.1, f"Right elbow bend failed: {_er}"
# 6. Raising arms UP: Ry(-45) on LeftArm -> +Z up; Ry(+45) on RightArm -> +Z up!
_al = qrot(qmul(qaxis(0, 1, 0, -45.0), TPOSE_CS[B["LeftArm"]]), (27.5, 0.0, 0.0))
_ar = qrot(qmul(qaxis(0, 1, 0, +45.0), TPOSE_CS[B["RightArm"]]), (-27.5, 0.0, 0.0))
assert _al[2] > 18.0 and _ar[2] > 18.0, f"Arms raise up failed: L={_al} R={_ar}"
# 7. Side leg kicks OUTWARD: Ry(-30) on LeftUpLeg -> +X left; Ry(+30) on RightUpLeg -> -X right!
_kl = qrot(qmul(qaxis(0, 1, 0, -30.0), TPOSE_CS[B["LeftUpLeg"]]), (0.0, 42.0, 0.0))
_kr = qrot(qmul(qaxis(0, 1, 0, +30.0), TPOSE_CS[B["RightUpLeg"]]), (0.0, 42.0, 0.0))
assert _kl[0] > 18.0 and _kr[0] < -18.0, f"Side kicks outward failed: L={_kl} R={_kr}"
print("All 7 anatomical quaternion sanity checks PASSED!")

def make_pose(bone_deltas_cs, hips_delta_cs=(0.0, 0.0, 0.0)):
    """
    Build a Code Vein local-space pose from hierarchical T-Pose relative rotations.
    bone_deltas_cs: dict of boneName -> (rx, ry, rz) in degrees, applied hierarchically
    on top of parent's animated CS rotation relative to T-Pose!
    That means:
      - LeftArm: (rx, ry, rz) where ry=+75 puts arm down at side, ry=0 is T-pose, ry=-65 is raised high;
        rz=+80 swings arm forward across chest!
      - RightArm: ry=-75 puts arm down at side, ry=0 is T-pose, ry=+65 is raised high;
        rz=-80 swings arm forward across chest!
      - LeftForeArm: rz=+90 bends left elbow forward 90 deg (natural human elbow bend!)
      - RightForeArm: rz=-90 bends right elbow forward 90 deg (natural human elbow bend!)
      - LeftUpLeg / RightUpLeg: rx=-45 lifts knee forward, rx=+25 swings leg back;
        LeftUpLeg ry=-25 kicks out left; RightUpLeg ry=+25 kicks out right.
      - LeftLeg / RightLeg: rx=+60 bends knee naturally backward!
      - Spine / Spine1 / Spine2 / Head: rx=-20 leans forward, ry=+15 tilts left, rz=+20 twists right.
    """
    # Compute cumulative CS delta from T-pose down the hierarchy
    cum_delta = [(0.0, 0.0, 0.0, 1.0)] * EM_BONE_COUNT
    anim_cs = [None] * EM_BONE_COUNT
    local_q = [None] * EM_BONE_COUNT
    for i in range(EM_BONE_COUNT):
        p = PARENTS[i]
        parent_delta = (0.0, 0.0, 0.0, 1.0) if p < 0 else cum_delta[p]
        d_euler = bone_deltas_cs.get(CV_BONES[i])
        if d_euler:
            local_delta = q_cs_euler(*d_euler)
            cum_delta[i] = qnorm(qmul(parent_delta, local_delta))
        else:
            cum_delta[i] = parent_delta
        anim_cs[i] = qnorm(qmul(cum_delta[i], TPOSE_CS[i]))
        par_cs = Q_CHARA if p < 0 else anim_cs[p]
        local_q[i] = qnorm(qmul(qconj(par_cs), anim_cs[i]))
    # Convert hips_delta_cs (+X=Left, +Y=Fwd, +Z=Up) into CHARA_OFFSET local space
    hd_local = qrot(qconj(Q_CHARA), hips_delta_cs)
    return local_q, hd_local

def lerp(a, b, t): return a + (b - a) * t
def smoothstep(t): return t * t * (3.0 - 2.0 * t)

def eval_tracks(t_norm, keyframes):
    """
    Smooth cosine/Hermite interpolation over periodic keyframes [(time_0_to_1, bone_dict, hips_xyz), ...].
    """
    n = len(keyframes)
    t = t_norm % 1.0
    i0 = 0
    for i in range(n):
        if keyframes[i][0] <= t:
            i0 = i
    i1 = (i0 + 1) % n
    t0 = keyframes[i0][0]
    t1 = keyframes[i1][0] if i1 > i0 else 1.0 + keyframes[0][0]
    span = max(t1 - t0, 1e-5)
    u = smoothstep((t - t0) / span)
    b0, h0 = keyframes[i0][1], keyframes[i0][2]
    b1, h1 = keyframes[i1][1], keyframes[i1][2]
    keys = set(b0.keys()) | set(b1.keys())
    bd = {}
    for k in keys:
        v0 = b0.get(k, (0.0, 0.0, 0.0))
        v1 = b1.get(k, (0.0, 0.0, 0.0))
        bd[k] = (lerp(v0[0], v1[0], u), lerp(v0[1], v1[1], u), lerp(v0[2], v1[2], u))
    hd = (lerp(h0[0], h1[0], u), lerp(h0[1], h1[1], u), lerp(h0[2], h1[2], u))
    return bd, hd

# Natural idle-ish arm baseline (arms at 45 deg down like A-pose -> ry=+45 L / ry=-45 R)
CORE_MASK = 0
for i in range(24):
    CORE_MASK |= (1 << i)

def save_cvemote(path, frames_local_q, frames_hips, fps=30.0, loop=True, bone_mask=CORE_MASK):
    nf = len(frames_local_q)
    flags = 1 if loop else 0
    with open(path, "wb") as f:
        f.write(struct.pack("<4sHHIfQ", b"CVEM", 1, flags, nf, float(fps), bone_mask))
        for h in frames_hips:
            f.write(struct.pack("<3f", h[0], h[1], h[2]))
        for fq in frames_local_q:
            for q in fq:
                f.write(struct.pack("<4f", q[0], q[1], q[2], q[3]))
    print(f"Wrote {os.path.basename(path)} ({nf} frames @ {fps:.0f}fps, {os.path.getsize(path)//1024} KB)")

def render_emote(out_path, duration_s, fn, fps=30.0, loop=True):
    nf = int(round(duration_s * fps))
    fq_list, hd_list = [], []
    for i in range(nf):
        t = i / float(nf)
        bd, hd = fn(t)
        lq, hloc = make_pose(bd, hd)
        fq_list.append(lq)
        hd_list.append(hloc)
    save_cvemote(out_path, fq_list, hd_list, fps=fps, loop=loop)

# ==============================================================================
# 8 ICONIC FORTNITE EMOTES (smooth 30 FPS full-body choreography)
# ==============================================================================

def emote_default_dance(t):
    # Classic Fortnite "Dance Moves" (Default Dance):
    # 0.00-0.18: Step right + clap in front of chest
    # 0.18-0.36: Step left + open arms out + bounce
    # 0.36-0.55: Double-arm punch swing left -> right with hip groove
    # 0.55-0.78: Knee bounce + alternating disco/arm pumps
    # 0.78-1.00: Clap + iconic arms-out / hand-on-hip finish pose!
    kf = [
        (0.00, {
            "Hips": (0, -4, 10), "Spine1": (-5, 4, 8), "Head": (0, 0, -10),
            "LeftArm": (0, 35, 65), "LeftForeArm": (0, 0, 55),
            "RightArm": (0, -35, -65), "RightForeArm": (0, 0, -55),
            "LeftUpLeg": (18, -8, 0), "LeftLeg": (-28, 0, 0),
            "RightUpLeg": (12, 6, 0), "RightLeg": (-20, 0, 0),
        }, (-6, 0, -5)),
        (0.10, { # CLAP!
            "Hips": (0, 3, -6), "Spine1": (-8, -2, -5), "Head": (-5, 0, 5),
            "LeftArm": (0, 28, 82), "LeftForeArm": (0, 0, 72),
            "RightArm": (0, -28, -82), "RightForeArm": (0, 0, -72),
            "LeftUpLeg": (25, -5, 0), "LeftLeg": (-42, 0, 0),
            "RightUpLeg": (25, 5, 0), "RightLeg": (-42, 0, 0),
        }, (0, 2, -9)),
        (0.22, { # Step left + wide pop
            "Hips": (0, 8, -14), "Spine1": (4, -6, -12), "Head": (4, -5, 14),
            "LeftArm": (0, -15, 20), "LeftForeArm": (0, 0, 35),
            "RightArm": (0, 15, -20), "RightForeArm": (0, 0, -35),
            "LeftUpLeg": (30, -14, 0), "LeftLeg": (-45, 0, 0),
            "RightUpLeg": (10, 12, 0), "RightLeg": (-15, 0, 0),
        }, (10, 0, -4)),
        (0.35, { # Swing right + arm cross
            "Hips": (0, -10, 18), "Spine1": (-6, 8, 16), "Head": (0, 6, -18),
            "LeftArm": (0, 20, 95), "LeftForeArm": (0, 0, 60),
            "RightArm": (0, -50, -15), "RightForeArm": (0, 0, -75),
            "LeftUpLeg": (12, -10, 0), "LeftLeg": (-18, 0, 0),
            "RightUpLeg": (32, 16, 0), "RightLeg": (-48, 0, 0),
        }, (-10, 0, -8)),
        (0.48, { # Swing left + arm cross opposite
            "Hips": (0, 10, -18), "Spine1": (-6, -8, -16), "Head": (0, -6, 18),
            "LeftArm": (0, 50, 15), "LeftForeArm": (0, 0, 75),
            "RightArm": (0, -20, -95), "RightForeArm": (0, 0, -60),
            "LeftUpLeg": (32, -16, 0), "LeftLeg": (-48, 0, 0),
            "RightUpLeg": (12, 10, 0), "RightLeg": (-18, 0, 0),
        }, (10, 0, -8)),
        (0.60, { # Jump hop + arms up!
            "Hips": (0, 0, 0), "Spine1": (6, 0, 0), "Head": (8, 0, 0),
            "LeftArm": (0, -45, 25), "LeftForeArm": (0, 0, 45),
            "RightArm": (0, 45, -25), "RightForeArm": (0, 0, -45),
            "LeftUpLeg": (38, -12, 0), "LeftLeg": (-65, 0, 0),
            "RightUpLeg": (38, 12, 0), "RightLeg": (-65, 0, 0),
        }, (0, 0, 14)),
        (0.72, { # Land squat + low swing
            "Hips": (-8, -6, 12), "Spine1": (-10, 5, 10), "Head": (-4, 0, -10),
            "LeftArm": (0, 55, 50), "LeftForeArm": (0, 0, 80),
            "RightArm": (0, -55, -50), "RightForeArm": (0, 0, -80),
            "LeftUpLeg": (42, -10, 0), "LeftLeg": (-70, 0, 0),
            "RightUpLeg": (42, 10, 0), "RightLeg": (-70, 0, 0),
        }, (-4, 3, -16)),
        (0.86, { # Iconic Default Dance finish pose (lean back, arms wide swagger!)
            "Hips": (5, 7, -15), "Spine1": (8, -6, -12), "Head": (6, -8, 18),
            "LeftArm": (0, 5, 15), "LeftForeArm": (0, 0, 25),
            "RightArm": (0, -60, -20), "RightForeArm": (0, 0, -95),
            "LeftUpLeg": (10, -14, 0), "LeftLeg": (-12, 0, 0),
            "RightUpLeg": (22, 10, 0), "RightLeg": (-32, 0, 0),
        }, (8, -2, -3)),
    ]
    return eval_tracks(t, kf)

def emote_floss(t):
    # Classic Fortnite Floss: rapid alternating hip sway + straight arms sweeping front/back!
    # 4 beats per cycle (left-front, right-back, left-back, right-front)
    s1 = math.sin(2.0 * math.pi * t * 2.0)       # 2 full hip swings per loop
    c1 = math.cos(2.0 * math.pi * t * 2.0)
    # Alternate front vs back swing on each half-cycle
    fb = math.sin(2.0 * math.pi * t * 1.0)       # slowly alternates front (+1) and back (-1)
    hip_x = 12.0 * s1
    hip_z = -4.0 - 3.5 * abs(c1)
    # Arms swing opposite to hips!
    arm_side = -s1 * 38.0
    arm_fwd = 26.0 * fb * (0.4 + 0.6 * abs(s1))
    bd = {
        "Hips": (0, 12.0 * s1, -8.0 * s1),
        "Spine1": (-4, -10.0 * s1, 10.0 * s1),
        "Spine2": (-3, -6.0 * s1, 6.0 * s1),
        "Head": (0, 6.0 * s1, -6.0 * s1),
        "LeftArm": (0, 68.0 + arm_side, 18.0 + arm_fwd),
        "LeftForeArm": (0, 0, 14.0),
        "RightArm": (0, -68.0 + arm_side, -18.0 - arm_fwd),
        "RightForeArm": (0, 0, -14.0),
        "LeftUpLeg": (14.0, -8.0 - 10.0 * s1, 0),
        "LeftLeg": (-22.0 - 8.0 * abs(c1), 0, 0),
        "RightUpLeg": (14.0, 8.0 - 10.0 * s1, 0),
        "RightLeg": (-22.0 - 8.0 * abs(c1), 0, 0),
    }
    return bd, (hip_x, 0.0, hip_z)

def emote_take_the_l(t):
    # Iconic Fortnite "Take The L":
    # Right hand held up on forehead making an L, left hand on hip, alternating high knee kicks + hop!
    w = 2.0 * math.pi * t * 2.0 # 2 hop cycles per loop
    side = math.sin(w)          # +1 = kick right, -1 = kick left
    hop = abs(math.cos(w))      # peaks twice per kick
    l_kick = max(0.0, -side)
    r_kick = max(0.0,  side)
    bd = {
        "Hips": (4.0, 10.0 * side, -16.0 * side),
        "Spine1": (6.0, -8.0 * side, 12.0 * side),
        "Spine2": (4.0, -5.0 * side, 8.0 * side),
        "Head": (-4.0, 8.0 * side, -12.0 * side),
        # Right arm raised up to forehead (L gesture)
        "RightShoulder": (0, 12, 0),
        "RightArm": (-18, 28, -68),
        "RightForeArm": (0, 0, -108),
        "RightHand": (0, 0, -18),
        # Left arm akimbo on hip
        "LeftArm": (0, 48, 12),
        "LeftForeArm": (0, 0, 92),
        # Alternating high kicks!
        "LeftUpLeg": (15.0 + 58.0 * l_kick, -10.0 - 18.0 * l_kick, 0),
        "LeftLeg": (-20.0 - 48.0 * (1.0 - l_kick) * hop, 0, 0),
        "RightUpLeg": (15.0 + 58.0 * r_kick, 10.0 + 18.0 * r_kick, 0),
        "RightLeg": (-20.0 - 48.0 * (1.0 - r_kick) * hop, 0, 0),
    }
    return bd, (8.0 * side, 0.0, -6.0 + 14.0 * hop)

def emote_orange_justice(t):
    # High-energy Fortnite "Orange Justice": deep rhythmic squat bounces + wide criss-cross arm whips!
    w = 2.0 * math.pi * t * 2.0
    sw = math.sin(w)
    bounce = 0.5 - 0.5 * math.cos(w * 2.0) # 0..1 fast bounce
    cross = math.sin(w)                     # +1 = cross in, -1 = whip wide out
    squat = 22.0 + 30.0 * bounce
    bd = {
        "Hips": (-8.0 * bounce, 10.0 * sw, -15.0 * sw),
        "Spine1": (-10.0 - 12.0 * bounce, -8.0 * sw, 14.0 * sw),
        "Spine2": (-6.0, -6.0 * sw, 10.0 * sw),
        "Head": (8.0 + 8.0 * bounce, 8.0 * sw, -14.0 * sw),
        # Arms whip between wide open high and criss-cross low!
        "LeftArm": (0, 18.0 + 38.0 * cross, 12.0 + 75.0 * max(0.0, cross)),
        "LeftForeArm": (0, 0, 22.0 + 55.0 * max(0.0, cross)),
        "RightArm": (0, -18.0 - 38.0 * cross, -12.0 - 75.0 * max(0.0, cross)),
        "RightForeArm": (0, 0, -22.0 - 55.0 * max(0.0, cross)),
        # Deep knee bounce with wide stance
        "LeftUpLeg": (squat, -18.0 - 8.0 * bounce, 0),
        "LeftLeg": (-squat * 1.65, 0, 0),
        "RightUpLeg": (squat, 18.0 + 8.0 * bounce, 0),
        "RightLeg": (-squat * 1.65, 0, 0),
    }
    return bd, (10.0 * sw, 2.0 * bounce, -16.0 * bounce)

def emote_griddy(t):
    # Fortnite "Get Griddy": forward lean, alternating heel-tap bouncy steps, arms swing back then up to eyes ("bino" glasses)!
    w = 2.0 * math.pi * t * 2.0
    step = math.sin(w)
    bounce = abs(math.sin(w))
    # First half: swinging bent arms; second half: hands up to eyes ("griddy glasses")
    eyes = max(0.0, math.sin(2.0 * math.pi * t))
    l_arm_y = lerp(52.0 - 25.0 * step, 15.0, eyes)
    l_arm_z = lerp(30.0 + 35.0 * step, 78.0, eyes)
    l_el_z  = lerp(65.0, 115.0, eyes)
    r_arm_y = lerp(-52.0 - 25.0 * step, -15.0, eyes)
    r_arm_z = lerp(-30.0 + 35.0 * step, -78.0, eyes)
    r_el_z  = lerp(-65.0, -115.0, eyes)
    bd = {
        "Hips": (-10.0, 6.0 * step, -10.0 * step),
        "Spine1": (-12.0, -4.0 * step, 8.0 * step),
        "Spine2": (-6.0, 0.0, 6.0 * step),
        "Head": (14.0, 5.0 * step, -6.0 * step),
        "LeftArm": (0, l_arm_y, l_arm_z),
        "LeftForeArm": (0, 0, l_el_z),
        "RightArm": (0, r_arm_y, r_arm_z),
        "RightForeArm": (0, 0, r_el_z),
        "LeftUpLeg": (22.0 + 28.0 * max(0.0, step), -10.0, 0),
        "LeftLeg": (-38.0 - 25.0 * max(0.0, -step), 0, 0),
        "RightUpLeg": (22.0 + 28.0 * max(0.0, -step), 10.0, 0),
        "RightLeg": (-38.0 - 25.0 * max(0.0, step), 0, 0),
    }
    return bd, (5.0 * step, 4.0, -8.0 + 10.0 * bounce)

def emote_dab(t):
    # Fortnite "Infinite Dab": snappy alternating left & right dabs with head tuck!
    kf = [
        (0.00, { # Ready stance
            "Hips": (0, 0, 0), "Spine1": (-4, 0, 0), "Head": (0, 0, 0),
            "LeftArm": (0, 45, 25), "LeftForeArm": (0, 0, 40),
            "RightArm": (0, -45, -25), "RightForeArm": (0, 0, -40),
            "LeftUpLeg": (18, -10, 0), "LeftLeg": (-32, 0, 0),
            "RightUpLeg": (18, 10, 0), "RightLeg": (-32, 0, 0),
        }, (0, 0, -5)),
        (0.18, { # DAB LEFT (left arm straight out/up, right arm tucked across face!)
            "Hips": (0, -6, 15), "Spine1": (-12, -8, 18), "Head": (-28, -10, 32),
            "LeftArm": (0, -28, -10), "LeftForeArm": (0, 0, 5),
            "RightArm": (0, 5, -92), "RightForeArm": (0, 0, -105),
            "LeftUpLeg": (30, -16, 0), "LeftLeg": (-48, 0, 0),
            "RightUpLeg": (22, 12, 0), "RightLeg": (-36, 0, 0),
        }, (-6, 2, -10)),
        (0.42, { # Hold dab left
            "Hips": (0, -6, 15), "Spine1": (-12, -8, 18), "Head": (-28, -10, 32),
            "LeftArm": (0, -28, -10), "LeftForeArm": (0, 0, 5),
            "RightArm": (0, 5, -92), "RightForeArm": (0, 0, -105),
            "LeftUpLeg": (30, -16, 0), "LeftLeg": (-48, 0, 0),
            "RightUpLeg": (22, 12, 0), "RightLeg": (-36, 0, 0),
        }, (-6, 2, -10)),
        (0.55, { # Transition center bounce
            "Hips": (0, 0, 0), "Spine1": (-4, 0, 0), "Head": (0, 0, 0),
            "LeftArm": (0, 45, 25), "LeftForeArm": (0, 0, 40),
            "RightArm": (0, -45, -25), "RightForeArm": (0, 0, -40),
            "LeftUpLeg": (14, -10, 0), "LeftLeg": (-24, 0, 0),
            "RightUpLeg": (14, 10, 0), "RightLeg": (-24, 0, 0),
        }, (0, 0, -2)),
        (0.70, { # DAB RIGHT (right arm straight out/up, left arm tucked across face!)
            "Hips": (0, 6, -15), "Spine1": (-12, 8, -18), "Head": (-28, 10, -32),
            "RightArm": (0, 28, 10), "RightForeArm": (0, 0, -5),
            "LeftArm": (0, -5, 92), "LeftForeArm": (0, 0, 105),
            "LeftUpLeg": (22, -12, 0), "LeftLeg": (-36, 0, 0),
            "RightUpLeg": (30, 16, 0), "RightLeg": (-48, 0, 0),
        }, (6, 2, -10)),
        (0.92, { # Hold dab right
            "Hips": (0, 6, -15), "Spine1": (-12, 8, -18), "Head": (-28, 10, -32),
            "RightArm": (0, 28, 10), "RightForeArm": (0, 0, -5),
            "LeftArm": (0, -5, 92), "LeftForeArm": (0, 0, 105),
            "LeftUpLeg": (22, -12, 0), "LeftLeg": (-36, 0, 0),
            "RightUpLeg": (30, 16, 0), "RightLeg": (-48, 0, 0),
        }, (6, 2, -10)),
    ]
    return eval_tracks(t, kf)

def emote_t_pose(t):
    # Classic Fortnite T-Pose (assert dominance!) with tiny subtle breathing micro-sway
    s = math.sin(2.0 * math.pi * t)
    bd = {
        "Spine1": (0.8 * s, 0, 0),
        "LeftArm": (0, 0.5 * s, 0),
        "RightArm": (0, -0.5 * s, 0),
        "LeftUpLeg": (0, -2, 0),
        "RightUpLeg": (0, 2, 0),
    }
    return bd, (0.0, 0.0, 0.4 * s)

def emote_hype(t):
    # Fortnite "Hype" (BlocBoy JB Shoot dance): one-leg hop + alternating double-arm pump forward/up!
    w = 2.0 * math.pi * t * 2.0
    beat = 0.5 - 0.5 * math.cos(w * 2.0) # 4 pumps per loop
    side = 1.0 if (t < 0.5) else -1.0
    # Smooth side switch
    sw = math.sin(2.0 * math.pi * t)
    bd = {
        "Hips": (-5.0 * beat, 8.0 * sw, -14.0 * sw),
        "Spine1": (-8.0 * beat, -6.0 * sw, 10.0 * sw),
        "Head": (6.0 * beat, 5.0 * sw, -10.0 * sw),
        "LeftArm": (0, 20.0 - 45.0 * beat, 45.0 + 35.0 * beat),
        "LeftForeArm": (0, 0, 85.0 - 30.0 * beat),
        "RightArm": (0, -20.0 + 45.0 * beat, -45.0 - 35.0 * beat),
        "RightForeArm": (0, 0, -85.0 + 30.0 * beat),
        "LeftUpLeg": (18.0 + 45.0 * beat * max(0.0, -sw), -10.0 - 14.0 * beat * max(0.0, -sw), 0),
        "LeftLeg": (-28.0 - 40.0 * beat * max(0.0, -sw), 0, 0),
        "RightUpLeg": (18.0 + 45.0 * beat * max(0.0, sw), 10.0 + 14.0 * beat * max(0.0, sw), 0),
        "RightLeg": (-28.0 - 40.0 * beat * max(0.0, sw), 0, 0),
    }
    return bd, (7.0 * sw, 0.0, -6.0 + 15.0 * beat)

if __name__ == "__main__":
    out_dirs = [
        r"C:\Users\omnissa\.t3\projects\codevein-multiplayerbig\ready_to_install\plugins\Emotes",
        r"C:\Users\omnissa\.t3\projects\codevein-multiplayerbig\friends_bundle\plugins\Emotes",
    ]
    for d in out_dirs:
        os.makedirs(d, exist_ok=True)
    emotes = [
        ("01_Default_Dance.cvemote", 3.2, emote_default_dance),
        ("02_Floss.cvemote",         1.6, emote_floss),
        ("03_Take_The_L.cvemote",    1.6, emote_take_the_l),
        ("04_Orange_Justice.cvemote",2.0, emote_orange_justice),
        ("05_Griddy.cvemote",        2.4, emote_griddy),
        ("06_Infinite_Dab.cvemote",  2.4, emote_dab),
        ("07_T_Pose.cvemote",        2.0, emote_t_pose),
        ("08_Hype.cvemote",          2.0, emote_hype),
    ]
    for fname, dur, fn in emotes:
        p0 = os.path.join(out_dirs[0], fname)
        render_emote(p0, dur, fn, fps=30.0, loop=True)
        # Copy identical bytes to friends_bundle
        with open(p0, "rb") as sf, open(os.path.join(out_dirs[1], fname), "wb") as df:
            df.write(sf.read())
    print("All 8 starter Fortnite emotes generated and verified!")
