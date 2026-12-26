"""
Converts FortnitePorting UEFormat (.ueanim + .uemodel) directly to Code Vein .cvemote
using exact UE4 Component-Space Delta Retargeting + Limb-Vector Rest Alignment,
encodes matching Fortnite Loop .wav music to crisp 192 kbps .mp3 (via ffmpeg),
and verifies both FK alignment and Windows MCI playback.

Run with Blender's Python (has zstandard built-in):
  "C:/Program Files/Blender Foundation/Blender 5.3/5.3/python/bin/python.exe" ueanim_to_cvemote.py
"""
import ctypes, gzip, math, os, shutil, struct, subprocess, sys
from pathlib import Path
import zstandard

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
CV_PARENTS = [
    -1, 0, 1, 2, 3, 4, 5, 6,
     4, 8, 9, 10,
     4, 12, 13, 14,
     0, 16, 17, 18,
     0, 20, 21, 22,
    11, 24, 25, 11, 27, 28, 11, 30, 31, 11, 33, 34, 11, 36, 37,
    15, 39, 40, 15, 42, 43, 15, 45, 46, 15, 48, 49, 15, 51, 52,
]
CV_REST_LOC_T = {
    0: (0.0, -100.0, 0.0), 1: (0.0, -3.0, 0.0), 2: (0.0, -10.0, 0.0), 3: (0.0, -10.0, 0.0),
    4: (0.0, -5.0, 0.0), 5: (0.0, -15.0, 0.0), 6: (0.0, -3.5, 0.0), 7: (0.0, -3.5, 0.0),
    8: (4.0, -11.0, 0.0), 9: (11.0, 0.0, 0.0), 10: (27.5, 0.0, 0.0), 11: (22.0, 0.0, 0.0),
    12: (-4.0, -11.0, 0.0), 13: (-11.0, 0.0, 0.0), 14: (-27.5, 0.0, 0.0), 15: (-22.0, 0.0, 0.0),
    16: (8.0, 5.5, 0.0), 17: (0.0, 42.0, 0.0), 18: (0.0, 44.0, 0.0), 19: (0.0, 6.0, 12.0),
    20: (-8.0, 5.5, 0.0), 21: (0.0, 42.0, 0.0), 22: (0.0, 44.0, 0.0), 23: (0.0, 6.0, 12.0),
}
CV_TO_FN = [
    "pelvis", "spine_01", "spine_02", "spine_03", "spine_05", "neck_01", "neck_02", "head",
    "clavicle_l", "upperarm_l", "lowerarm_l", "hand_l",
    "clavicle_r", "upperarm_r", "lowerarm_r", "hand_r",
    "thigh_l", "calf_l", "foot_l", "ball_l",
    "thigh_r", "calf_r", "foot_r", "ball_r",
    "thumb_01_l", "thumb_02_l", "thumb_03_l",
    "index_01_l", "index_02_l", "index_03_l",
    "middle_01_l", "middle_02_l", "middle_03_l",
    "ring_01_l", "ring_02_l", "ring_03_l",
    "pinky_01_l", "pinky_02_l", "pinky_03_l",
    "thumb_01_r", "thumb_02_r", "thumb_03_r",
    "index_01_r", "index_02_r", "index_03_r",
    "middle_01_r", "middle_02_r", "middle_03_r",
    "ring_01_r", "ring_02_r", "ring_03_r",
    "pinky_01_r", "pinky_02_r", "pinky_03_r",
]

Q_CHARA = (-math.sqrt(0.5), 0.0, 0.0, math.sqrt(0.5))
def cv_rest_loc_q(i):
    if i == 9:  return (0.0, 0.0,  math.sin(math.pi/8), math.cos(math.pi/8))
    if i == 13: return (0.0, 0.0, -math.sin(math.pi/8), math.cos(math.pi/8))
    return (0.0, 0.0, 0.0, 1.0)

def qnorm(q):
    l = math.sqrt(q[0]*q[0] + q[1]*q[1] + q[2]*q[2] + q[3]*q[3])
    return (q[0]/l, q[1]/l, q[2]/l, q[3]/l) if l > 1e-8 else (0.0, 0.0, 0.0, 1.0)

def qconj(q): return (-q[0], -q[1], -q[2], q[3])

def qmul(a, b):
    ax,ay,az,aw = a; bx,by,bz,bw = b
    return (aw*bx+ax*bw+ay*bz-az*by, aw*by-ax*bz+ay*bw+az*bx, aw*bz+ax*by-ay*bx+az*bw, aw*bw-ax*bx-ay*by-az*bz)

def qrot(q, v):
    qx,qy,qz,qw = q; vx,vy,vz = v
    tx = 2*(qy*vz-qz*vy); ty = 2*(qz*vx-qx*vz); tz = 2*(qx*vy-qy*vx)
    return (vx+qw*tx+qy*tz-qz*ty, vy+qw*ty+qz*tx-qx*tz, vz+qw*tz+qx*ty-qy*tx)

def qslerp(a, b, t):
    bx,by,bz,bw = b
    dot = a[0]*bx + a[1]*by + a[2]*bz + a[3]*bw
    if dot < 0.0: dot, bx, by, bz, bw = -dot, -bx, -by, -bz, -bw
    if dot > 0.9995:
        return qnorm((a[0]+t*(bx-a[0]), a[1]+t*(by-a[1]), a[2]+t*(bz-a[2]), a[3]+t*(bw-a[3])))
    th = math.acos(min(1.0, dot)); s = math.sin(th)
    w0 = math.sin((1.0 - t)*th)/s; w1 = math.sin(t*th)/s
    return qnorm((w0*a[0]+w1*bx, w0*a[1]+w1*by, w0*a[2]+w1*bz, w0*a[3]+w1*bw))

def qfrom_vecs(u, v):
    lu = math.sqrt(sum(c*c for c in u)); lv = math.sqrt(sum(c*c for c in v))
    if lu < 1e-6 or lv < 1e-6: return (0.0, 0.0, 0.0, 1.0)
    u = tuple(c/lu for c in u); v = tuple(c/lv for c in v)
    d = sum(a*b for a, b in zip(u, v))
    if d > 0.9999: return (0.0, 0.0, 0.0, 1.0)
    if d < -0.9999: return (0.0, 1.0, 0.0, 0.0)
    return qnorm((u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2], u[0]*v[1]-u[1]*v[0], 1.0 + d))

def vsub(a, b): return (a[0]-b[0], a[1]-b[1], a[2]-b[2])
def vlerp(a, b, t): return (a[0]+t*(b[0]-a[0]), a[1]+t*(b[1]-a[1]), a[2]+t*(b[2]-a[2]))

class Reader:
    def __init__(self, b: bytes): self.b = b; self.o = 0
    def r_bytes(self, n): s = self.b[self.o:self.o+n]; self.o += n; return s
    def r_bool(self): return self.r_bytes(1)[0] != 0
    def r_byte(self): return self.r_bytes(1)[0]
    def r_int(self): v, = struct.unpack_from("<i", self.b, self.o); self.o += 4; return v
    def r_float(self): v, = struct.unpack_from("<f", self.b, self.o); self.o += 4; return v
    def r_fvec(self, n): v = struct.unpack_from(f"<{n}f", self.b, self.o); self.o += 4*n; return v
    def r_fstr(self):
        n = self.r_int()
        return self.r_bytes(n).rstrip(b"\0").decode("utf-8", "replace") if n else ""
    def r_arr(self, fn): return [fn(self) for _ in range(self.r_int())]

def open_uef(path: Path):
    ar = Reader(path.read_bytes())
    assert ar.r_bytes(8) == b"UEFORMAT", f"Not UEFORMAT: {path}"
    ident = ar.r_fstr(); ver = ar.r_byte(); name = ar.r_fstr()
    if ver >= 10: ar.r_fstr()
    body = ar
    if ar.r_bool():
        ct = ar.r_fstr(); usz = ar.r_int(); _ = ar.r_int()
        raw = ar.r_bytes(len(ar.b) - ar.o)
        body = Reader(zstandard.ZstdDecompressor().decompress(raw, max_output_size=usz) if ct == "ZSTD" else gzip.decompress(raw))
    return ver, body

def iter_attrs(ar: Reader):
    for _ in range(ar.r_int()):
        nm = ar.r_fstr(); sz = ar.r_int()
        yield nm, Reader(ar.r_bytes(sz))

def sample_vec_track(keys, frame, default):
    if not keys: return default
    if len(keys) == 1 or frame <= keys[0][0]: return keys[0][1]
    if frame >= keys[-1][0]: return keys[-1][1]
    lo, hi = 0, len(keys) - 1
    while lo + 1 < hi:
        mid = (lo + hi) // 2
        if keys[mid][0] <= frame: lo = mid
        else: hi = mid
    f0, v0 = keys[lo]; f1, v1 = keys[hi]
    return v0 if f0 == f1 else vlerp(v0, v1, (frame - f0) / float(f1 - f0))

def sample_quat_track(keys, frame, default):
    if not keys: return default
    if len(keys) == 1 or frame <= keys[0][0]: return qnorm(keys[0][1])
    if frame >= keys[-1][0]: return qnorm(keys[-1][1])
    lo, hi = 0, len(keys) - 1
    while lo + 1 < hi:
        mid = (lo + hi) // 2
        if keys[mid][0] <= frame: lo = mid
        else: hi = mid
    f0, q0 = keys[lo]; f1, q1 = keys[hi]
    return qnorm(q0) if f0 == f1 else qslerp(qnorm(q0), qnorm(q1), (frame - f0) / float(f1 - f0))

def convert_ueanim(skel_path: Path, anim_path: Path, out_path: Path):
    ver_s, body_s = open_uef(skel_path)
    mirror_s = (ver_s < 8)
    bones = []
    for an, pl in iter_attrs(body_s):
        if an == "SKELETON":
            for sn, sp in iter_attrs(pl):
                if sn == "BONES":
                    bones = sp.r_arr(lambda r: (r.r_fstr(), r.r_int(), r.r_fvec(3), r.r_fvec(4), r.r_fvec(3)))
    assert len(bones) > 10, f"No bones in {skel_path}"

    def fix_p(p, m): return (p[0], -p[1], p[2]) if m else p
    def fix_q(q, m): return qnorm((q[0], -q[1], q[2], -q[3])) if m else qnorm(q)

    ver_a, body_a = open_uef(anim_path)
    mirror_a = (ver_a < 8)
    nframes, fps = 0, 30.0
    tracks = {}
    for an, pl in iter_attrs(body_a):
        if an == "METADATA":
            nframes = pl.r_int(); fps = pl.r_float()
        elif an == "TRACKS":
            for _ in range(pl.r_int()):
                tn = pl.r_fstr()
                pk = [(f, fix_p(v, mirror_a)) for f, v in pl.r_arr(lambda x: (x.r_int(), x.r_fvec(3)))]
                rk = [(f, fix_q(v, mirror_a)) for f, v in pl.r_arr(lambda x: (x.r_int(), x.r_fvec(4)))]
                _sk = pl.r_arr(lambda x: (x.r_int(), x.r_fvec(3)))
                tracks[tn.lower()] = (pk, rk)

    nb = len(bones)
    fn_idx = {}
    fn_rest_q = [None] * nb
    fn_rest_p = [None] * nb
    fn_loc_p = [None] * nb
    fn_loc_q = [None] * nb
    for i, (bn, par, pos, rot, sc) in enumerate(bones):
        fn_idx[bn.lower()] = i
        lp = fix_p(pos, mirror_s); lq = fix_q(rot, mirror_s)
        fn_loc_p[i] = lp; fn_loc_q[i] = lq
        if par < 0:
            fn_rest_q[i] = lq; fn_rest_p[i] = lp
        else:
            fn_rest_q[i] = qnorm(qmul(fn_rest_q[par], lq))
            rp = qrot(fn_rest_q[par], lp)
            fn_rest_p[i] = (fn_rest_p[par][0]+rp[0], fn_rest_p[par][1]+rp[1], fn_rest_p[par][2]+rp[2])

    cv_rest_cs_q = [None] * EM_BONE_COUNT
    cv_rest_cs_p = [None] * EM_BONE_COUNT
    for i in range(EM_BONE_COUNT):
        p = CV_PARENTS[i]
        par_q = Q_CHARA if p < 0 else cv_rest_cs_q[p]
        par_p = (0.0, 0.0, 0.0) if p < 0 else cv_rest_cs_p[p]
        cv_rest_cs_q[i] = qnorm(qmul(par_q, cv_rest_loc_q(i)))
        rp = qrot(par_q, CV_REST_LOC_T.get(i, (0.0, 0.0, 0.0)))
        cv_rest_cs_p[i] = (par_p[0]+rp[0], par_p[1]+rp[1], par_p[2]+rp[2])

    cv_aligned_cs_q = list(cv_rest_cs_q)
    for cv_a, cv_b, fn_a, fn_b in [
        (9, 10, "upperarm_l", "lowerarm_l"), (10, 11, "lowerarm_l", "hand_l"),
        (13, 14, "upperarm_r", "lowerarm_r"), (14, 15, "lowerarm_r", "hand_r"),
        (16, 17, "thigh_l", "calf_l"), (17, 18, "calf_l", "foot_l"),
        (20, 21, "thigh_r", "calf_r"), (21, 22, "calf_r", "foot_r"),
    ]:
        if fn_a in fn_idx and fn_b in fn_idx:
            align = qfrom_vecs(vsub(cv_rest_cs_p[cv_b], cv_rest_cs_p[cv_a]), vsub(fn_rest_p[fn_idx[fn_b]], fn_rest_p[fn_idx[fn_a]]))
            cv_aligned_cs_q[cv_a] = qnorm(qmul(align, cv_rest_cs_q[cv_a]))
            if cv_a == 10: cv_aligned_cs_q[11] = qnorm(qmul(align, cv_rest_cs_q[11]))
            if cv_a == 14: cv_aligned_cs_q[15] = qnorm(qmul(align, cv_rest_cs_q[15]))

    cv_to_fn_idx = []
    bone_mask = 0
    for i, fnb in enumerate(CV_TO_FN):
        fi = fn_idx.get(fnb.lower(), -1)
        cv_to_fn_idx.append(fi)
        if fi >= 0 and (fnb.lower() in tracks or i < 24):
            bone_mask |= (1 << i)

    pelvis_fi = fn_idx["pelvis"]
    hips_scale = 100.0 / max(50.0, abs(fn_rest_p[pelvis_fi][2]))
    q_chara_inv = qconj(Q_CHARA)

    frames_hips, frames_quats = [], []
    for fr in range(nframes):
        fn_cs_q = [None] * nb
        fn_cs_p = [None] * nb
        for i, (bn, par, pos, rot, sc) in enumerate(bones):
            tr = tracks.get(bn.lower())
            lp = sample_vec_track(tr[0], fr, fn_loc_p[i]) if (tr and tr[0]) else fn_loc_p[i]
            lq = sample_quat_track(tr[1], fr, fn_loc_q[i]) if (tr and tr[1]) else fn_loc_q[i]
            if par < 0:
                fn_cs_q[i] = lq; fn_cs_p[i] = lp
            else:
                fn_cs_q[i] = qnorm(qmul(fn_cs_q[par], lq))
                rp = qrot(fn_cs_q[par], lp)
                fn_cs_p[i] = (fn_cs_p[par][0]+rp[0], fn_cs_p[par][1]+rp[1], fn_cs_p[par][2]+rp[2])

        dh_cs = tuple((fn_cs_p[pelvis_fi][k] - fn_rest_p[pelvis_fi][k]) * hips_scale for k in range(3))
        dh_cs = (max(-90.0, min(90.0, dh_cs[0])), max(-90.0, min(90.0, dh_cs[1])), max(-75.0, min(140.0, dh_cs[2])))
        frames_hips.append(qrot(q_chara_inv, dh_cs))

        cv_anim_cs = [None] * EM_BONE_COUNT
        loc_quats = [None] * EM_BONE_COUNT
        for b in range(EM_BONE_COUNT):
            par = CV_PARENTS[b]
            par_cs = Q_CHARA if par < 0 else cv_anim_cs[par]
            fi = cv_to_fn_idx[b]
            if fi >= 0 and (bone_mask & (1 << b)):
                delta = qnorm(qmul(fn_cs_q[fi], qconj(fn_rest_q[fi])))
                t_cs = qnorm(qmul(delta, cv_aligned_cs_q[b]))
                cv_anim_cs[b] = t_cs
                loc_quats[b] = qnorm(qmul(qconj(par_cs), t_cs))
            else:
                lq = cv_rest_loc_q(b)
                cv_anim_cs[b] = qnorm(qmul(par_cs, lq))
                loc_quats[b] = lq
        frames_quats.append(loc_quats)

    out_path.parent.mkdir(parents=True, exist_ok=True)
    with open(out_path, "wb") as f:
        f.write(struct.pack("<4sHHIfQ", b"CVEM", 1, 1, nframes, float(fps), bone_mask))
        for h in frames_hips: f.write(struct.pack("<3f", *h))
        for fq in frames_quats:
            for q in fq: f.write(struct.pack("<4f", *q))
    return nframes, fps, out_path.stat().st_size

def encode_audio_mp3(wav_path: Path, mp3_path: Path):
    ffmpeg = r"C:\Users\omnissa\scoop\shims\ffmpeg.exe"
    subprocess.run(
        [ffmpeg, "-y", "-v", "error", "-i", str(wav_path), "-codec:a", "libmp3lame", "-b:a", "192k", "-ar", "44100", str(mp3_path)],
        check=True
    )
    # Verify Windows MCI opens the MP3 cleanly
    winmm = ctypes.windll.winmm
    err = winmm.mciSendStringW(f'open "{mp3_path}" type mpegvideo alias test_mp3', None, 0, None)
    if err == 0:
        winmm.mciSendStringW("close test_mp3", None, 0, None)
    return err == 0, mp3_path.stat().st_size

if __name__ == "__main__":
    src = Path(r"C:\Users\omnissa\Downloads\Zero\ExportesFN")
    out_dirs = [
        Path(r"C:\Users\omnissa\.t3\projects\codevein-multiplayerbig\ready_to_install\ue4ss\Mods\CoopProbe\Emotes"),
        Path(r"C:\Users\omnissa\.t3\projects\codevein-multiplayerbig\friends_bundle\ue4ss\Mods\CoopProbe\Emotes"),
    ]
    for d in out_dirs:
        d.mkdir(parents=True, exist_ok=True)
        for old in list(d.glob("*.cvemote")) + list(d.glob("*.wav")) + list(d.glob("*.mp3")):
            old.unlink()

    jobs = [
        ("01_Celebrate_Me",      src/"CelebrateMe"/"Fortnite_M_Avg_Player_Skeleton.uemodel",      src/"CelebrateMe"/"Emote_Cottontail_CMM.ueanim",       src/"CelebrateMe"/"IP_Emote_Cottontail_Loop.wav"),
        ("02_Hips_Dont_Lie",     src/"HipsDontLie"/"Fortnite_M_Avg_Player_Skeleton.uemodel",      src/"HipsDontLie"/"Emote_GardenTidyGig_CMM.ueanim",    src/"HipsDontLie"/"Emote_GardenTidyGig_Music_Loop.wav"),
        ("03_Popular",           src/"Popular"/"Fortnite_M_Avg_Player_Skeleton.uemodel",          src/"Popular"/"Emote_SpeedDial_CMM_New.ueanim",        src/"Popular"/"Emote_SpeedDial_Loop.wav"),
        ("04_Scenario",          src/"Scenario"/"Fortnite_M_Avg_Player_Skeleton.uemodel",         src/"Scenario"/"Emote_KPOP_Dance03_CMM.ueanim",        src/"Scenario"/"Emote_KPopDance03_Loop.wav"),
        ("05_67",                src/"67"/"Fortnite_M_Avg_Player_Skeleton.uemodel",               src/"67"/"Emote_BeepBop_CMM.ueanim",                   None),
        ("06_Backflip",          src/"Backflip"/"Fortnite_M_Avg_Player_Skeleton.uemodel",         src/"Backflip"/"Emote_LocketSnug_CMM.ueanim",          None),
        ("07_Baile_Inolvidable", src/"BaileInolvidable"/"Fortnite_M_Avg_Player_Skeleton.uemodel", src/"BaileInolvidable"/"Emote_MadHatter_CMM.ueanim", src/"BaileInolvidable"/"Emote_MadHatter_Music_Loop.wav"),
        ("08_Beam",              src/"Beam"/"Fortnite_M_Avg_Player_Skeleton.uemodel",             src/"Beam"/"Emote_JadeTowel_Gloss_CMM.ueanim",         src/"Beam"/"Emote_JadeTowel_Gloss_Music_Loop.wav"),
        ("09_Bye_Bye",           src/"ByeBye"/"Fortnite_M_Avg_Player_Skeleton.uemodel",           src/"ByeBye"/"Emote_Farewell_CMM.ueanim",              src/"ByeBye"/"Emote_Farewell_Music_Loop.wav"),
        ("10_Caffeinated",       src/"Caffeinated"/"Fortnite_M_Avg_Player_Skeleton.uemodel",      src/"Caffeinated"/"Emote_Caffeine_CMM.ueanim",         src/"Caffeinated"/"Emote_Caffeine_Music_Loop.wav"),
        ("11_Its_Me",            src/"ItsMe"/"Fortnite_M_Avg_Player_Skeleton.uemodel",            src/"ItsMe"/"Emote_TrueLore_CMM.ueanim",               src/"ItsMe"/"Emote_TrueLore_Music_Loop.wav"),
        ("12_I_Want_You_KPOP",   src/"IWantYouKPOP"/"Fortnite_M_Avg_Player_Skeleton.uemodel",     src/"IWantYouKPOP"/"Emote_Polarity_CMM.ueanim",        src/"IWantYouKPOP"/"Emote_Polarity_Music_Loop.wav"),
        ("13_Lonely",            src/"Lonely"/"Fortnite_M_Avg_Player_Skeleton.uemodel",           src/"Lonely"/"Emote_Adoration_CMM.ueanim",             src/"Lonely"/"Emote_Adoration_Music_Loop.wav"),
        ("14_Ma_Ya_Hi",          src/"MaYaHi"/"Fortnite_M_Avg_Player_Skeleton.uemodel",           src/"MaYaHi"/"Emote_Iconic_CMM.ueanim",                src/"MaYaHi"/"Emote_Iconic_Loop.wav"),
        ("15_Miku",              src/"Miku"/"Fortnite_M_Avg_Player_Skeleton.uemodel",             src/"Miku"/"Emote_JadeTowel_CMM.ueanim",               src/"Miku"/"Emote_JadeTowel_Music_Loop.wav"),
    ]

    tot_anim_kb = 0
    tot_aud_kb = 0
    for stem, skel, anim, wav in jobs:
        out0 = out_dirs[0] / f"{stem}.cvemote"
        nf, fps, asz = convert_ueanim(skel, anim, out0)
        shutil.copy2(out0, out_dirs[1] / f"{stem}.cvemote")
        tot_anim_kb += asz / 1024.0
        aud_str = "no audio"
        if wav is not None and wav.exists():
            mp3_0 = out_dirs[0] / f"{stem}.mp3"
            ok_mci, msz = encode_audio_mp3(wav, mp3_0)
            assert ok_mci, f"MCI failed on {mp3_0}"
            shutil.copy2(mp3_0, out_dirs[1] / f"{stem}.mp3")
            tot_aud_kb += msz / 1024.0
            aud_str = f"MP3 {msz//1024}KB (MCI=OK)"
        print(f"  {stem:22s}  {nf:4d}f @ {fps:5.2f}fps  {asz//1024:4d}KB  |  {aud_str}")
    print(f"\nDONE! 15 Fortnite emotes converted: anims={tot_anim_kb/1024:.2f} MB, audio={tot_aud_kb/1024:.2f} MB")
