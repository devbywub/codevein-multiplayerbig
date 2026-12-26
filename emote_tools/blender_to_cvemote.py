"""
Blender headless converter: FBX / GLB / BVH / Mixamo / FortnitePorting -> Code Vein .cvemote
Usage:
  blender --background --python blender_to_cvemote.py -- input_dance.fbx output_dance.cvemote [fps]
"""
import bpy, sys, math, struct
from mathutils import Quaternion, Vector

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
PARENTS = [
    -1, 0, 1, 2, 3, 4, 5, 6,
     4, 8, 9, 10,
     4, 12, 13, 14,
     0, 16, 17, 18,
     0, 20, 21, 22,
    11, 24, 25, 11, 27, 28, 11, 30, 31, 11, 33, 34, 11, 36, 37,
    15, 39, 40, 15, 42, 43, 15, 45, 46, 15, 48, 49, 15, 51, 52,
]
ALIASES = {
    "pelvis": 0, "hips": 0, "spine_01": 1, "spine": 1, "spine_02": 2, "spine1": 2,
    "spine_03": 3, "spine2": 3, "spine_04": 4, "spine_05": 4, "spine3": 4,
    "neck_01": 5, "neck": 5, "neck_02": 6, "neck1": 6, "head": 7,
    "clavicle_l": 8, "leftshoulder": 8, "upperarm_l": 9, "leftarm": 9,
    "lowerarm_l": 10, "leftforearm": 10, "hand_l": 11, "lefthand": 11,
    "clavicle_r": 12, "rightshoulder": 12, "upperarm_r": 13, "rightarm": 13,
    "lowerarm_r": 14, "rightforearm": 14, "hand_r": 15, "righthand": 15,
    "thigh_l": 16, "leftupleg": 16, "calf_l": 17, "leftleg": 17, "foot_l": 18, "leftfoot": 18, "ball_l": 19, "lefttoebase": 19,
    "thigh_r": 20, "rightupleg": 20, "calf_r": 21, "rightleg": 21, "foot_r": 22, "rightfoot": 22, "ball_r": 23, "righttoebase": 23,
}

def map_name(raw):
    s = raw.lower()
    for pref in ("mixamorig:", "mixamorig_", "bip01_", "bip001_"):
        if s.startswith(pref): s = s[len(pref):]
    if s in ALIASES: return ALIASES[s]
    for i, cv in enumerate(CV_BONES):
        if s == cv.lower(): return i
    return -1

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
if len(argv) < 2:
    print("Usage: blender --background --python blender_to_cvemote.py -- <input.fbx|.glb|.bvh> <out.cvemote> [fps]")
    sys.exit(1)

inp, outp = argv[0], argv[1]
fps = float(argv[2]) if len(argv) >= 3 else 30.0

bpy.ops.wm.read_factory_settings(use_empty=True)
ext = inp.lower().rsplit(".", 1)[-1]
if ext == "fbx": bpy.ops.import_scene.fbx(filepath=inp)
elif ext in ("glb", "gltf"): bpy.ops.import_scene.gltf(filepath=inp)
elif ext == "bvh": bpy.ops.import_anim.bvh(filepath=inp)
else: raise RuntimeError("Unsupported format: " + ext)

arm = next((o for o in bpy.context.scene.objects if o.type == "ARMATURE"), None)
if not arm or not arm.animation_data or not arm.animation_data.action:
    raise RuntimeError("No animated armature found in " + inp)

f_start, f_end = arm.animation_data.action.frame_range
f0, f1 = int(round(f_start)), int(round(f_end))
nf = max(1, f1 - f0 + 1)

# Map bones
cv_to_pb = {}
mask = 0
for pb in arm.pose.bones:
    ci = map_name(pb.name)
    if ci >= 0 and ci not in cv_to_pb:
        cv_to_pb[ci] = pb
        mask |= (1 << ci)
if 0 not in cv_to_pb:
    raise RuntimeError("Could not find pelvis/Hips bone in armature!")

# Code Vein Basic_Skeleton CS rest rotations (Blender uses (w,x,y,z) Quaternions)
# In UE4 CS (+X=Left, +Y=Fwd, +Z=Up); Blender default FBX/GLTF faces -Y with +X=Left, +Z=Up -> rotate 180 deg around Z!
# Measure rest facing from foot->toe or assume +Y/-Y automatically
Q_CHARA = Quaternion((math.sqrt(0.5), -math.sqrt(0.5), 0.0, 0.0))
def cv_rest_q(i):
    if i == 9:  return Quaternion((math.cos(math.pi/8), 0.0, 0.0,  math.sin(math.pi/8)))
    if i == 13: return Quaternion((math.cos(math.pi/8), 0.0, 0.0, -math.sin(math.pi/8)))
    return Quaternion((1.0, 0.0, 0.0, 0.0))

cv_rest_cs = [None] * EM_BONE_COUNT
for i in range(EM_BONE_COUNT):
    p = PARENTS[i]
    cv_rest_cs[i] = ((Q_CHARA if p < 0 else cv_rest_cs[p]) @ cv_rest_q(i)).normalized()

# Convert Blender world matrix -> UE4 CS (+X=Left, +Y=Forward, +Z=Up)
# Check whether rest LeftUpLeg is at +X or -X
bl_to_ue = Quaternion((1.0, 0.0, 0.0, 0.0))
if 16 in cv_to_pb and 20 in cv_to_pb:
    lx = (arm.matrix_world @ cv_to_pb[16].bone.head_local).x
    rx = (arm.matrix_world @ cv_to_pb[20].bone.head_local).x
    if lx < rx:
        bl_to_ue = Quaternion((0.0, 0.0, 0.0, 1.0)) # 180 deg around Z

def bone_cs_rest(pb):
    m = arm.matrix_world @ pb.bone.matrix_local
    return (bl_to_ue @ m.to_quaternion()).normalized(), bl_to_ue @ (m.translation * 100.0)

s_rest_q = {ci: bone_cs_rest(pb)[0] for ci, pb in cv_to_pb.items()}
s_rest_p = {ci: bone_cs_rest(pb)[1] for ci, pb in cv_to_pb.items()}
hips_z = abs(s_rest_p[0].z)
hips_scale = (100.0 / hips_z) if 30.0 < hips_z < 200.0 else 1.0

frames_q, frames_h = [], []
for fr in range(f0, f1 + 1):
    bpy.context.scene.frame_set(fr)
    bpy.context.view_layer.update()
    anim_cs = [None] * EM_BONE_COUNT
    loc_q = []
    # Hips delta
    hm = arm.matrix_world @ cv_to_pb[0].matrix
    hp = bl_to_ue @ (hm.translation * 100.0)
    dh_cs = (hp - s_rest_p[0]) * hips_scale
    dh_loc = Q_CHARA.conjugated() @ dh_cs
    frames_h.append((max(-65.0, min(65.0, dh_loc.x)), max(-65.0, min(65.0, dh_loc.y)), max(-65.0, min(65.0, dh_loc.z))))
    for b in range(EM_BONE_COUNT):
        p = PARENTS[b]
        par_cs = Q_CHARA if p < 0 else anim_cs[p]
        if b in cv_to_pb:
            pm = arm.matrix_world @ cv_to_pb[b].matrix
            sq = (bl_to_ue @ pm.to_quaternion()).normalized()
            delta = (sq @ s_rest_q[b].conjugated()).normalized()
            t_cs = (delta @ cv_rest_cs[b]).normalized()
            anim_cs[b] = t_cs
            lq = (par_cs.conjugated() @ t_cs).normalized()
        else:
            lq = cv_rest_q(b)
            anim_cs[b] = (par_cs @ lq).normalized()
        loc_q.append((lq.x, lq.y, lq.z, lq.w))
    frames_q.append(loc_q)

with open(outp, "wb") as f:
    f.write(struct.pack("<4sHHIfQ", b"CVEM", 1, 1, nf, float(fps), mask))
    for h in frames_h: f.write(struct.pack("<3f", *h))
    for fq in frames_q:
        for q in fq: f.write(struct.pack("<4f", *q))
print(f"Converted {inp} -> {outp} ({nf} frames @ {fps} fps)")
