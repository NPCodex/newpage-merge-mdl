// smdloader.cpp - PulseMDL
//
// See smdloader.h. Behavior port of the reference studiomdl SMD reader
// (Load_SMD/Grab_Triangles, Grab_Nodes/Grab_Animation/Build_Reference).
// Studied for behavior, re-typed clean.

#include "strcompat.h"

#include "smdloader.h"
#include "sourcevalidation.h"
#include "dependencies.h"

#include <algorithm>
#include <cerrno>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#include "math/math.h"
#include "meshedit.h"
#include "pulselimits.h"

namespace pm = pulse::math;
namespace lim = pulse::limits;

namespace pulse::source {

// reference normal_blend default = cos(DEG2RAD(2.0)); studiomdl's -a flag can
// change it, but the default is what decompiled assets are built with.
static const float kNormalBlend = std::cos(2.0f * pm::kDeg2Rad);

namespace {

// ---------------------------------------------------------------------------
// Line reader - the reference reads with fgets + GetLineInput, which skips only
// `//` comment lines and counts every physical line. We mirror both: lineNo
// advances on skipped comment lines too, so error line numbers match.
// ---------------------------------------------------------------------------
struct LineReader {
    std::vector<std::string> lines;
    std::string path;
    size_t idx = 0;
    int lineNo = 0;

    // Next non-comment line, or nullptr at EOF. Returns a pointer stable until
    // the next call is irrelevant - we return by value-ish const ref into the
    // vector, which never reallocates after load.
    const std::string* Next() {
        while (idx < lines.size()) {
            const std::string& l = lines[idx++];
            ++lineNo;
            if (l.size() >= 2 && l[0] == '/' && l[1] == '/')
                continue; // reference GetLineInput skips "//" lines
            return &l;
        }
        return nullptr;
    }
};

bool ReadAllLines(const std::string& path, LineReader& r, std::string* err) {
    r.path = path;
    pulse::dependencies::Note(path);
    std::ifstream f(path, std::ios::binary);
    if (!f) {
        if (err) *err = "cannot open \"" + path + "\"";
        return false;
    }
    // Read directly into the retained line list, avoiding several whole-file
    // copies for large SMD/VTA inputs. Preserve UTF-8 BOM and CRLF behavior.
    std::string line;
    bool first = true;
    while (std::getline(f, line)) {
        if (first && line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB && static_cast<unsigned char>(line[2]) == 0xBF)
            line.erase(0, 3);
        first = false;
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        r.lines.push_back(std::move(line));
        line.clear();
    }
    if (f.bad()) {
        if (err) *err = "failed while reading " + path;
        return false;
    }
    return true;
}

// A conversion must consume one complete token. strtof/strtol alone silently
// accept both missing fields and prefixes such as "0.5oops".
struct LineTokens {
    const char* p;
    const LineReader& reader;
    std::string* error;
    const char* context = "SMD triangle";
    bool hashComments = false; // VTA frame labels use `time N # name`
    void Space() { while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p; }
    bool Done() { Space(); return !*p || (p[0] == '/' && p[1] == '/') || (hashComments && *p == '#'); }
    bool Fail(const std::string& field) {
        if (error) *error = reader.path + ":" + std::to_string(reader.lineNo) +
            ": invalid or missing " + std::string(context) + " " + field;
        return false;
    }
    bool Boundary(const char* end) const {
        return !*end || *end == ' ' || *end == '\t' || *end == '\r' || *end == '\n' ||
            (end[0] == '/' && end[1] == '/') || (hashComments && *end == '#');
    }
    bool Keyword(const char* word) {
        Space(); const size_t n = std::strlen(word);
        if (_strnicmp(p, word, n) != 0 || !Boundary(p + n)) return false;
        p += n; return true;
    }
    bool Quoted(std::string& value, const std::string& field) {
        Space(); if (*p != '"') return Fail(field);
        const char* first = ++p;
        while (*p && *p != '"') ++p;
        if (*p != '"' || !Boundary(p + 1)) return Fail(field);
        value.assign(first, p++);
        return !value.empty() || Fail(field);
    }
    bool Integer(int& value, const std::string& field) {
        Space(); char* end = nullptr; errno = 0;
        const long result = std::strtol(p, &end, 10);
        if (end == p || !Boundary(end) || errno == ERANGE || result < INT_MIN || result > INT_MAX)
            return Fail(field);
        value = static_cast<int>(result); p = end; return true;
    }
    bool Float(float& value, const std::string& field) {
        Space(); char* end = nullptr; errno = 0;
        value = std::strtof(p, &end);
        // Finite underflow (subnormal or rounded zero) is legitimate; overflow
        // and explicit NaN/Inf are rejected by the finiteness check.
        if (end == p || !Boundary(end) || !std::isfinite(value)) return Fail(field);
        p = end; return true;
    }
};

// ---------------------------------------------------------------------------
// nodes (reference Grab_Nodes): lines `index "name" parent`. numbones is the
// highest index + 1; a gap keeps parent -1 (never created as a joint). No
// trailing "defaultRoot" - that is a DMX-loader autoskin artifact the SMD path
// does not have. Malformed records must not silently terminate the block.
// ---------------------------------------------------------------------------
bool GrabNodes(LineReader& r, Source& out, std::string* err) {
    std::vector<LocalBone> bones;
    int maxIndex = -1;

    for (;;) {
        const std::string* line = r.Next();
        if (!line) {
            if (err) *err = "unexpected EOF in nodes block";
            return false;
        }
        LineTokens tokens{line->c_str(), r, err, "SMD nodes"};
        if (tokens.Done()) continue;
        if (tokens.Keyword("end")) {
            if (!tokens.Done()) return tokens.Fail("trailing data");
            break;
        }
        int index = 0, parent = 0;
        std::string name;
        if (!tokens.Integer(index, "bone index") || !tokens.Quoted(name, "bone name") ||
            !tokens.Integer(parent, "parent index")) return false;
        if (!tokens.Done()) return tokens.Fail("trailing data");
        if (index < 0 || index >= lim::kMaxSrcBones) return tokens.Fail("bone index (out of range)");
        if (index >= static_cast<int>(bones.size())) bones.resize(index + 1);
        if (!bones[index].name.empty()) return tokens.Fail("duplicate bone index");
        bones[index].name = std::move(name);
        bones[index].parent = parent;
        maxIndex = std::max(maxIndex, index);
    }

    out.numbones = maxIndex + 1;
    if (out.numbones <= 0) {
        if (err) *err = "nodes block declared no bones";
        return false;
    }
    bones.resize(out.numbones);
    for (int i = 0; i < out.numbones; ++i) {
        const int parent = bones[i].parent;
        if (parent < -1 || parent >= out.numbones) {
            if (err) *err = "invalid parent index for SMD bone " + bones[i].name;
            return false;
        }
        if (parent >= i) {
            if (err) *err = "SMD bone parent must precede child: " + bones[i].name;
            return false;
        }
    }
    out.localBone = std::move(bones);
    return ValidateSourceBoneNames(out, err);
}

// ---------------------------------------------------------------------------
// skeleton (reference Grab_Animation, always into "BindPose"): `time N` blocks,
// each a set of `boneindex px py pz rx ry rz` lines. Positions are scaled;
// rotations are stored as the raw authored radian Euler (the reference's
// clip_rotations acts on a dead local copy - downstream code clips). A `time`
// block need only list changed bones; missing ones inherit the previous frame.
// Build_Reference then folds the frame-0 poses into boneToPose.
// ---------------------------------------------------------------------------
bool GrabAnimation(LineReader& r, float scale, Source& out, std::string* err) {
    const int numbones = out.numbones;

    std::vector<std::vector<SrcBonePose>> frames;
    std::vector<char> frameSet;
    int startframe = -1;
    int endframe = 0;
    int curT = -1; // current local frame index

    for (;;) {
        const std::string* line = r.Next();
        if (!line) {
            if (err) *err = "unexpected EOF in skeleton block";
            return false;
        }

        LineTokens tokens{line->c_str(), r, err, "SMD skeleton"};
        if (tokens.Done()) continue;
        if (tokens.Keyword("end")) {
            if (!tokens.Done()) return tokens.Fail("trailing data");
            break;
        }
        if (tokens.Keyword("time")) {
            int t = 0;
            if (!tokens.Integer(t, "frame time")) return false;
            if (!tokens.Done()) return tokens.Fail("trailing data");
            if (t < 0) return tokens.Fail("negative frame time");
            if (startframe == -1) startframe = t;
            if (t < startframe) return tokens.Fail("frame time went backwards");
            const int64_t offset = int64_t(t) - startframe;
            if (offset >= lim::kMaxAnimFrames) return tokens.Fail("frame count exceeds limit");
            endframe = std::max(endframe, t);
            const int tl = static_cast<int>(offset);
            curT = tl;
            if (tl >= static_cast<int>(frames.size())) {
                frames.resize(tl + 1);
                frameSet.resize(tl + 1, 0);
            }
            if (frameSet[tl]) continue; // reference allows filling an existing time
            frames[tl].assign(numbones, SrcBonePose{});
            frameSet[tl] = 1;
            if (tl > 0 && frameSet[tl - 1]) frames[tl] = frames[tl - 1];
            continue;
        }
        int index = 0;
        pm::Vector3 pos;
        pm::RadianEuler rot;
        if (!tokens.Integer(index, "bone index") ||
            !tokens.Float(pos.x, "position X") || !tokens.Float(pos.y, "position Y") || !tokens.Float(pos.z, "position Z") ||
            !tokens.Float(rot.x, "rotation X") || !tokens.Float(rot.y, "rotation Y") || !tokens.Float(rot.z, "rotation Z")) return false;
        if (!tokens.Done()) return tokens.Fail("trailing data");
        if (startframe < 0) return tokens.Fail("bone data before first time");
        if (index < 0 || index >= numbones) return tokens.Fail("bone index (out of range)");
        pos.x *= scale; pos.y *= scale; pos.z *= scale;
        if (!std::isfinite(pos.x) || !std::isfinite(pos.y) || !std::isfinite(pos.z))
            return tokens.Fail("non-finite scaled bone pose");
        frames[curT][index].pos = pos;
        frames[curT][index].rot = rot;
    }

    if (startframe < 0) {
        if (err) *err = "skeleton block has no frames";
        return false;
    }

    const int numframes = endframe - startframe + 1;
    for (int t = 0; t < numframes; ++t) {
        if (t >= static_cast<int>(frameSet.size()) || !frameSet[t]) {
            if (err) *err = "skeleton block is missing frame " + std::to_string(t + startframe);
            return false;
        }
    }

    SourceAnim anim;
    anim.name = "BindPose";
    anim.startframe = startframe;
    anim.endframe = endframe;
    anim.numframes = numframes;
    anim.frames = std::move(frames);
    anim.frames.resize(numframes); // drop any trailing gap slots
    out.anims.push_back(std::move(anim));

    // Build_Reference: source-local boneToPose from the BindPose frame 0.
    const SourceAnim& bp = out.anims.back();
    out.boneToPose.resize(numbones);
    for (int i = 0; i < numbones; ++i) {
        pm::matrix3x4 m;
        pm::AngleMatrix(bp.frames[0][i].rot, bp.frames[0][i].pos, m);
        const int parent = out.localBone[i].parent;
        if (parent == -1)
            out.boneToPose[i] = m;
        else
            out.boneToPose[i] = pm::ConcatTransforms(out.boneToPose[parent], m);
    }
    return true;
}

// ---------------------------------------------------------------------------
// triangles (reference Grab_Triangles/ParseFaceData/lookup_index). Unlike the
// DMX loader's exact-index unify, SMD merges corners that share (material, exact
// pos, exact uv0) AND whose normals dot above kNormalBlend AND whose bone
// weights match. `lastref` is set on every touch and drives the material sort.
// The post-unify sort/build mirrors the shared reference BuildIndividualMeshes.
// ---------------------------------------------------------------------------

// one unified vertex + its dedup-chain bookkeeping (reference v_unify_t +
// g_StudioMdlContext streams, folded together since SMD stores per unique vert)
struct UVert {
    pm::Vector3 pos;
    pm::Vector3 normal;
    pm::Vector2 tc;
    SrcBoneWeight bone;
    int m = 0;        // material
    int lastref = 0;  // reference v_unify_t.lastref (last g_numvlist that touched it)
    int next = -1;    // next unique vert in the same hash bucket
};

struct TriFace {
    int material = 0;
    int tag = 0;
    uint32_t a = 0, b = 0, c = 0; // unique-vert indices (model relative)
};

struct TriState {
    std::vector<UVert> verts;
    std::vector<TriFace> faces;
    // hash bucket head keyed by (material, pos bits, uv0 bits) - reference
    // SmdVertKey/s_smdVertMap; the chain walk does the fuzzy/weight compare.
    struct Key {
        int mat;
        uint32_t px, py, pz, u, v;
        bool operator==(const Key& o) const {
            return mat == o.mat && px == o.px && py == o.py && pz == o.pz && u == o.u && v == o.v;
        }
    };
    struct KeyHash {
        size_t operator()(const Key& k) const noexcept {
            uint64_t h = 14695981039346656037ULL;
            auto eat = [&](uint32_t x) { h = (h ^ static_cast<uint64_t>(x)) * 1099511628211ULL; };
            eat(static_cast<uint32_t>(k.mat));
            eat(k.px); eat(k.py); eat(k.pz); eat(k.u); eat(k.v);
            // Integer-grid float bits share low zero bits. MSVC masks hashes
            // into power-of-two buckets, so mix high bits down before lookup.
            h ^= h >> 30;
            h *= 0xbf58476d1ce4e5b9ULL;
            h ^= h >> 27;
            h *= 0x94d049bb133111ebULL;
            h ^= h >> 31;
            return static_cast<size_t>(h);
        }
    };
    std::unordered_map<Key, int, KeyHash> map;
};

uint32_t Bits(float f) {
    uint32_t u;
    std::memcpy(&u, &f, 4);
    return u;
}

// reference lookup_index: find-or-add a unique vertex.
int LookupIndex(TriState& st, int material, const pm::Vector3& pos, const pm::Vector3& normal,
                const pm::Vector2& tc, const SrcBoneWeight& bone) {
    TriState::Key key{material, Bits(pos.x), Bits(pos.y), Bits(pos.z), Bits(tc.x), Bits(tc.y)};
    const int numvlist = static_cast<int>(st.verts.size());

    auto it = st.map.find(key);
    if (it != st.map.end()) {
        for (int i = it->second; i >= 0; i = st.verts[i].next) {
            const UVert& u = st.verts[i];
            const float dot = u.normal.x * normal.x + u.normal.y * normal.y + u.normal.z * normal.z;
            if (dot <= kNormalBlend)
                continue;
            if (u.bone.numbones != bone.numbones)
                continue;
            bool same = true;
            for (int j = 0; j < bone.numbones; ++j)
                if (u.bone.bone[j] != bone.bone[j] || u.bone.weight[j] != bone.weight[j]) {
                    same = false;
                    break;
                }
            if (!same)
                continue;
            st.verts[i].lastref = numvlist; // reference: set on re-reference
            return i;
        }
    }

    // new vertex
    UVert nv;
    nv.pos = pos;
    nv.normal = normal;
    nv.tc = tc;
    nv.bone = bone;
    nv.m = material;
    nv.lastref = numvlist; // == this vertex's own index (pre-grow)
    if (it != st.map.end()) {
        nv.next = it->second; // prepend to the existing bucket chain
        st.verts.push_back(nv);
        it->second = numvlist;
    } else {
        nv.next = -1;
        st.verts.push_back(nv);
        st.map.emplace(key, numvlist);
    }
    return numvlist;
}

// reference ParseFaceData: read the 3 corner lines of one triangle. The unify
// itself is deferred to BuildUnifiedMeshes, which the FBX loader shares.
bool ParseFaceData(LineReader& r, int numbones, int version, float scale, int material,
                   TriInput& out, std::string* err) {
    for (int j = 0; j < 3; ++j) {
        const std::string* line = r.Next();
        if (!line) {
            if (err) *err = r.path + ":" + std::to_string(r.lineNo + 1) + ": unexpected EOF reading a triangle";
            return false;
        }
        LineTokens tokens{line->c_str(), r, err};
        int bone = 0;
        pm::Vector3 pos, nrm;
        pm::Vector2 tc;
        if (!tokens.Integer(bone, "bone index") ||
            !tokens.Float(pos.x, "position X") || !tokens.Float(pos.y, "position Y") || !tokens.Float(pos.z, "position Z") ||
            !tokens.Float(nrm.x, "normal X") || !tokens.Float(nrm.y, "normal Y") || !tokens.Float(nrm.z, "normal Z") ||
            !tokens.Float(tc.x, "UV U") || !tokens.Float(tc.y, "UV V")) return false;

        if (bone < 0 || bone >= numbones) {
            return tokens.Fail("bone index (bogus bone index, out of range)");
        }

        pos.x *= scale; pos.y *= scale; pos.z *= scale;
        if (!std::isfinite(pos.x) || !std::isfinite(pos.y) || !std::isfinite(pos.z) ||
            !std::isfinite(nrm.x) || !std::isfinite(nrm.y) || !std::isfinite(nrm.z) ||
            !std::isfinite(tc.x) || !std::isfinite(tc.y)) {
            return tokens.Fail("vertex (non-finite after scaling)");
        }


        int iCount = 0;
        int bones[lim::kMaxSrcBoneWeights];
        float weights[lim::kMaxSrcBoneWeights];

        // optional explicit bone weight list
        if (!tokens.Done()) {
            if (!tokens.Integer(iCount, "weight count")) return false;
            if (iCount < 0 || iCount > lim::kMaxSrcBoneWeights) {
                return tokens.Fail("weight count (must be 0.." + std::to_string(lim::kMaxSrcBoneWeights) + ")");
            }
            const int actual = iCount;
            for (int k = 0; k < actual; ++k) {
                if (!tokens.Integer(bones[k], "influence bone index") || !tokens.Float(weights[k], "influence weight")) return false;
                if (bones[k] < 0 || bones[k] >= numbones || !std::isfinite(weights[k]) || weights[k] < 0) {
                    return tokens.Fail("bone influence (out of range)");
                }
            }
            // SMD v3 extra texcoords: parsed to advance, ignored (single UV).
            if (version >= 3 && !tokens.Done()) {
                int extras = 0;
                if (!tokens.Integer(extras, "extra UV count")) return false;
                if (extras < 0 || extras > 8) return tokens.Fail("extra UV count (must be 0..8)");
                for (int k = 0; k < extras; ++k) {
                    float u, v;
                    if (!tokens.Float(u, "extra UV U") || !tokens.Float(v, "extra UV V")) return false;
                }
            }
        }
        if (!tokens.Done()) return tokens.Fail("trailing data");

        tc.y = 1.0f - tc.y; // invert V

        SrcBoneWeight bw;
        if (iCount == 0) {
            bw.numbones = 1;
            bw.bone[0] = static_cast<int>(bone);
            bw.weight[0] = 1.0f;
        } else {
            bw.numbones = SortAndBalanceBones(iCount, lim::kMaxSrcBoneWeights, bones, weights);
            for (int k = 0; k < bw.numbones; ++k) {
                bw.bone[k] = bones[k];
                bw.weight[k] = weights[k];
            }
        }

        out.v[j] = TriCorner{pos, nrm, tc, bw};
    }

    out.material = material;
    return true;
}

// strip trailing non-graph chars (reference isgraph trim of the texture line)
std::string TrimTextureName(const std::string& line) {
    int i = static_cast<int>(line.size()) - 1;
    while (i >= 0) {
        unsigned char ch = static_cast<unsigned char>(line[i]);
        if (ch > ' ' && ch != 127) break; // isgraph
        --i;
    }
    return line.substr(0, i + 1);
}

// qsort context (reference uses libc qsort with globals; match it for the same
// unstable ordering the DMX path relies on)
const std::vector<UVert>* g_sortVerts = nullptr;
const std::vector<TriFace>* g_sortFaces = nullptr;

int VlistCompare(const void* a, const void* b) {
    const UVert& u1 = (*g_sortVerts)[*static_cast<const int*>(a)];
    const UVert& u2 = (*g_sortVerts)[*static_cast<const int*>(b)];
    if (u1.m < u2.m) return -1;
    if (u1.m > u2.m) return 1;
    if (u1.lastref < u2.lastref) return -1;
    if (u1.lastref > u2.lastref) return 1;
    return 0;
}
int FaceCompare(const void* a, const void* b) {
    int i1 = *static_cast<const int*>(a), i2 = *static_cast<const int*>(b);
    if ((*g_sortFaces)[i1].material < (*g_sortFaces)[i2].material) return -1;
    if ((*g_sortFaces)[i1].material > (*g_sortFaces)[i2].material) return 1;
    if (i1 < i2) return -1;
    if (i1 > i2) return 1;
    return 0;
}

// same block terminator GrabTriangles uses
bool IsEndLine(const std::string& line) {
    return line.compare(0, 3, "end") == 0 &&
           (line.size() == 3 || line[3] == '\r' || line[3] == ' ');
}

// swallow a block an animation reference has no use for, so its contents are
// not read back as commands
void SkipBlock(LineReader& r) {
    for (;;) {
        const std::string* line = r.Next();
        if (!line || IsEndLine(*line))
            return;
    }
}

bool GrabTriangles(LineReader& r, int version, float scale, MaterialTable& mats,
                   const MeshFilter* filter, Source& out, std::string* err) {
    std::vector<TriInput> tris;

    for (;;) {
        const std::string* line = r.Next();
        if (!line)
            break; // reference: loop ends on EOF too
        if (IsEndLine(*line))
            break;

        std::string tex = TrimTextureName(*line);
        if (tex.empty()) {
            for (int k = 0; k < 3; ++k) r.Next(); // skip the 3 vertex lines
            continue;
        }
        if (_stricmp(tex.c_str(), "null.bmp") == 0 || _stricmp(tex.c_str(), "null.tga") == 0 ||
            _stricmp(tex.c_str(), "debug/debugempty") == 0) {
            for (int k = 0; k < 3; ++k) r.Next();
            continue;
        }
        // $removemeshword: skip this material's triangle (verts unify off faces).
        if (filter && filter->MaterialRemoved(tex)) {
            for (int k = 0; k < 3; ++k) r.Next();
            continue;
        }

        // reference LookupTexture(name, version==2): v1/v3 non-relative.
        const int texture = mats.LookupTexture(tex.c_str(), version == 2);
        const int material = mats.UseTextureAsMaterial(texture);

        TriInput f;
        if (!ParseFaceData(r, out.numbones, version, scale, material, f, err))
            return false;

        tris.push_back(f);
    }

    BuildUnifiedMeshes(tris, out);
    return true;
}

} // namespace

void BuildUnifiedMeshes(const std::vector<TriInput>& tris, Source& out,
                        std::vector<std::vector<int>>* srcToUnified) {
    TriState st;
    std::vector<std::pair<int, int>> srcPairs; // (srcVertex, creation-order unified)
    int maxSrc = -1;
    for (const TriInput& t : tris) {
        uint32_t idx[3];
        for (int j = 0; j < 3; ++j) {
            idx[j] = static_cast<uint32_t>(
                LookupIndex(st, t.material, t.v[j].position, t.v[j].normal, t.v[j].texcoord,
                            t.v[j].boneweight));
            // recorded per corner, not per new vertex: two source vertices that
            // unify into one must both reach it
            if (srcToUnified && t.v[j].srcVertex >= 0) {
                srcPairs.emplace_back(t.v[j].srcVertex, static_cast<int>(idx[j]));
                if (t.v[j].srcVertex > maxSrc) maxSrc = t.v[j].srcVertex;
            }
        }
        if (idx[0] == idx[1] || idx[1] == idx[2] || idx[0] == idx[2])
            continue; // degenerate - dropped only after the lookups, which set lastref
        st.faces.push_back(TriFace{t.material, t.tag, idx[0], idx[2], idx[1]}); // winding: a, c, b
    }

    // ---- sort + build (reference BuildIndividualMeshes) --------------------
    const int numvlist = static_cast<int>(st.verts.size());
    const int numfaces = static_cast<int>(st.faces.size());

    std::vector<int> v_listsort(numvlist), v_ilistsort(numvlist), facesort(numfaces);
    for (int i = 0; i < numvlist; ++i) v_listsort[i] = i;
    for (int i = 0; i < numfaces; ++i) facesort[i] = i;
    g_sortVerts = &st.verts;
    g_sortFaces = &st.faces;
    if (numvlist > 0) std::qsort(v_listsort.data(), numvlist, sizeof(int), VlistCompare);
    if (numfaces > 0) std::qsort(facesort.data(), numfaces, sizeof(int), FaceCompare);
    g_sortVerts = nullptr;
    g_sortFaces = nullptr;
    for (int i = 0; i < numvlist; ++i) v_ilistsort[v_listsort[i]] = i;

    // BuildUniqueVertexList
    out.vertex.resize(numvlist);
    for (int i = 0; i < numvlist; ++i) {
        const UVert& u = st.verts[v_listsort[i]];
        SrcVertex& v = out.vertex[i];
        v.position = u.pos;
        v.normal = u.normal;
        v.texcoord = u.tc;
        v.boneweight = u.bone;
        v.material = u.m;
    }

    // PointMeshesToVertexAndFaceData
    out.mesh.assign(lim::kMaxSkins, SrcMesh{});
    out.meshindex.assign(lim::kMaxSkins, 0);
    for (int m = 0; m < lim::kMaxSkins; ++m) {
        out.mesh[m].vertexoffset = numvlist;
        out.mesh[m].faceoffset = numfaces;
    }
    for (int i = 0; i < numvlist; ++i) {
        int m = out.vertex[i].material;
        out.mesh[m].numvertices++;
        if (out.mesh[m].vertexoffset > i) out.mesh[m].vertexoffset = i;
    }
    for (int i = 0; i < numfaces; ++i) {
        int m = st.faces[facesort[i]].material;
        out.mesh[m].numfaces++;
        if (out.mesh[m].faceoffset > i) out.mesh[m].faceoffset = i;
    }

    // BuildFaceList
    out.face.resize(numfaces);
    const bool hasTags = std::any_of(st.faces.begin(), st.faces.end(),
                                     [](const TriFace& f) { return f.tag != 0; });
    out.faceTag.assign(hasTags ? numfaces : 0, 0);
    out.nummeshes = 0;
    for (int m = 0; m < lim::kMaxSkins; ++m) {
        if (!out.mesh[m].numfaces)
            continue;
        out.meshindex[out.nummeshes++] = m;
        for (int i = out.mesh[m].faceoffset; i < out.mesh[m].numfaces + out.mesh[m].faceoffset;
             ++i) {
            const TriFace& sf = st.faces[facesort[i]];
            if (hasTags)
                out.faceTag[i] = static_cast<uint16_t>(sf.tag);
            out.face[i].a = static_cast<uint32_t>(v_ilistsort[sf.a] - out.mesh[m].vertexoffset);
            out.face[i].b = static_cast<uint32_t>(v_ilistsort[sf.b] - out.mesh[m].vertexoffset);
            out.face[i].c = static_cast<uint32_t>(v_ilistsort[sf.c] - out.mesh[m].vertexoffset);
        }
    }

    // creation-order unified indices -> sorted order, same remap faces take
    if (srcToUnified) {
        srcToUnified->assign(maxSrc + 1, {});
        for (const std::pair<int, int>& p : srcPairs) {
            if (p.second < 0 || p.second >= numvlist)
                continue;
            std::vector<int>& list = (*srcToUnified)[p.first];
            const int mapped = v_ilistsort[p.second];
            bool seen = false;
            for (int v : list)
                if (v == mapped) { seen = true; break; }
            if (!seen)
                list.push_back(mapped);
        }
    }

    CalcModelTangentSpaces(out);
}

bool LoadSmdSource(const std::string& path, Source& out, MaterialTable& mats, float scale,
                   std::string* err, bool /*morphSource*/, const MeshFilter* filter,
                   bool animOnly) {
    LineReader r;
    if (!ReadAllLines(path, r, err))
        return false;

    bool sawNodes = false;
    bool sawSkeleton = false;
    int version = 1; // reference Load_SMD default

    for (;;) {
        const std::string* line = r.Next();
        if (!line)
            break;

        char cmd[1024] = {0};
        int option = 0;
        const int numRead = std::sscanf(line->c_str(), "%1023s %d", cmd, &option);
        if (numRead <= 0)
            continue; // blank line

        if (_stricmp(cmd, "version") == 0) {
            LineTokens tokens{line->c_str(), r, err, "SMD version"};
            tokens.Keyword("version");
            if (!tokens.Integer(version, "number")) return false;
            if (!tokens.Done() || version < 1 || version > 3) return tokens.Fail("number (expected 1-3)");
        } else if (_stricmp(cmd, "nodes") == 0) {
            if (!GrabNodes(r, out, err))
                return false;
            sawNodes = true;
        } else if (_stricmp(cmd, "skeleton") == 0) {
            if (!sawNodes) {
                if (err) *err = "`skeleton` before `nodes` in SMD";
                return false;
            }
            if (!GrabAnimation(r, scale, out, err))
                return false;
            sawSkeleton = true;
        } else if (_stricmp(cmd, "triangles") == 0) {
            if (!sawNodes) {
                if (err) *err = "`triangles` before `nodes` in SMD";
                return false;
            }
            if (animOnly) {
                SkipBlock(r); // geometry is model data - see LoadDmxSource
                continue;
            }
            if (!GrabTriangles(r, version, scale, mats, filter, out, err))
                return false;
        } else if (_stricmp(cmd, "vertexanimation") == 0) {
            SkipBlock(r); // morphs arrive through $vta -> LoadVtaMorphs, not here
        } else if (cmd[0] == '/' || cmd[0] == ';' || cmd[0] == '#') {
            continue; // source comment (reference ProcessSourceComment is a no-op)
        } else {
            // reference only warns; we accept-and-ignore unknown commands to
            // stay tolerant of exporter noise, matching that leniency.
            continue;
        }
    }

    if (!sawNodes) {
        if (err) *err = "SMD has no `nodes` block";
        return false;
    }
    if (!sawSkeleton) {
        if (err) *err = "SMD has no `skeleton` block";
        return false;
    }
    return ValidateSourceAnimationNames(out, err);
}

// ---------------------------------------------------------------------------
// VTA morphs. Parse: reference Grab_Vertexanimation. The
// frames hold ABSOLUTE positions against the VTA's OWN vertex numbering, which
// is the pre-unify export order and so does not line up with the mesh's; frame 0
// is the basis and every model vertex is matched to it spatially (reference
// BuildModelToVAnimMap / RemapVertexAnimations).
// ---------------------------------------------------------------------------
namespace {

const float kMaxVAnimDist = 0.3873f; // reference MAX_VANIM_DIST

struct VtaVert {
    pm::Vector3 pos;
    pm::Vector3 normal;
};

struct VtaFrame {
    int time = 0;
    std::string comment; // whatever follows `#` on the `time` line - a HINT for
                         // the listing we print, never an identifier
    std::vector<std::pair<int, VtaVert>> verts;
};

std::string FrameComment(const std::string& line) {
    const size_t h = line.find('#');
    if (h == std::string::npos)
        return {};
    const size_t b = line.find_first_not_of(" \t", h + 1);
    if (b == std::string::npos)
        return {};
    const size_t e = line.find_last_not_of(" \t\r");
    return line.substr(b, e - b + 1);
}

bool GrabVertexAnimation(LineReader& r, float scale, std::vector<VtaFrame>& out, std::string* err) {
    for (;;) {
        const std::string* line = r.Next();
        if (!line) {
            if (err) *err = "unexpected EOF in vertexanimation block";
            return false;
        }

        LineTokens tokens{line->c_str(), r, err, "VTA vertexanimation", true};
        if (tokens.Done()) continue;
        if (tokens.Keyword("end")) {
            if (!tokens.Done()) return tokens.Fail("trailing data");
            return true;
        }
        if (tokens.Keyword("time")) {
            VtaFrame frame;
            if (!tokens.Integer(frame.time, "frame time")) return false;
            if (!tokens.Done()) return tokens.Fail("trailing data");
            if (frame.time < 0) return tokens.Fail("negative frame time");
            frame.comment = FrameComment(*line);
            out.push_back(std::move(frame));
            continue;
        }
        int index = 0;
        VtaVert v;
        if (!tokens.Integer(index, "vertex index") ||
            !tokens.Float(v.pos.x, "position X") || !tokens.Float(v.pos.y, "position Y") || !tokens.Float(v.pos.z, "position Z") ||
            !tokens.Float(v.normal.x, "normal X") || !tokens.Float(v.normal.y, "normal Y") || !tokens.Float(v.normal.z, "normal Z")) return false;
        if (!tokens.Done()) return tokens.Fail("trailing data");
        if (out.empty()) return tokens.Fail("vertex data before first time");
        if (index < 0 || index >= lim::kMaxVerts) return tokens.Fail("vertex index (out of range)");
        v.pos.x *= scale; v.pos.y *= scale; v.pos.z *= scale;
        if (!std::isfinite(v.pos.x) || !std::isfinite(v.pos.y) || !std::isfinite(v.pos.z))
            return tokens.Fail("non-finite scaled vertex");
        out.back().verts.push_back({index, v});
    }
}

// Nearest basis vertex per model vertex within kMaxVAnimDist; ties go to the
// bigger normal dot, then to the lower basis index. The reference walks a sphere
// tree with a shrinking radius - a uniform grid over the (much smaller) model
// vertex list is the same answer without the shrink's order sensitivity.
void BuildModelToVAnim(const Source& src, const std::vector<VtaVert>& base,
                       std::vector<int>& modelToVAnim) {
    modelToVAnim.assign(src.vertex.size(), -1);
    std::vector<float> bestDist(src.vertex.size(), 1e30f);
    std::vector<float> bestDot(src.vertex.size(), -1.0f);

    auto cell = [](float x) { return static_cast<int64_t>(std::floor(x / kMaxVAnimDist)); };
    // cell hash; distinct cells may collide, which only adds candidates the
    // distance test below rejects
    auto key = [](int64_t x, int64_t y, int64_t z) {
        return static_cast<uint64_t>(x) * 73856093ULL ^ static_cast<uint64_t>(y) * 19349663ULL ^
               static_cast<uint64_t>(z) * 83492791ULL;
    };

    std::unordered_map<uint64_t, std::vector<int>> grid;
    for (size_t i = 0; i < src.vertex.size(); ++i) {
        const pm::Vector3& p = src.vertex[i].position;
        grid[key(cell(p.x), cell(p.y), cell(p.z))].push_back(static_cast<int>(i));
    }

    const float maxSqr = kMaxVAnimDist * kMaxVAnimDist;
    for (size_t j = 0; j < base.size(); ++j) {
        const pm::Vector3& p = base[j].pos;
        const int64_t cx = cell(p.x), cy = cell(p.y), cz = cell(p.z);
        for (int64_t dx = -1; dx <= 1; ++dx)
            for (int64_t dy = -1; dy <= 1; ++dy)
                for (int64_t dz = -1; dz <= 1; ++dz) {
                    auto it = grid.find(key(cx + dx, cy + dy, cz + dz));
                    if (it == grid.end())
                        continue;
                    for (int m : it->second) {
                        const SrcVertex& mv = src.vertex[m];
                        const float ex = mv.position.x - p.x, ey = mv.position.y - p.y,
                                    ez = mv.position.z - p.z;
                        const float d = ex * ex + ey * ey + ez * ez;
                        if (d > maxSqr)
                            continue;
                        const float dot = mv.normal.x * base[j].normal.x +
                                          mv.normal.y * base[j].normal.y +
                                          mv.normal.z * base[j].normal.z;
                        if (d < bestDist[m] || (d == bestDist[m] && dot > bestDot[m])) {
                            bestDist[m] = d;
                            bestDot[m] = dot;
                            modelToVAnim[m] = static_cast<int>(j);
                        }
                    }
                }
    }
}

// reference ComputeVertexAnimationSpeed
void ComputeVertexAnimationSpeed(std::vector<SrcVertAnim>& vanims, float decay) {
    float maxLen = 0.0f;
    for (const SrcVertAnim& va : vanims) {
        const float s = std::sqrt(va.pos.x * va.pos.x + va.pos.y * va.pos.y + va.pos.z * va.pos.z);
        if (s > maxLen)
            maxLen = s;
    }
    if (maxLen == 0.0f)
        maxLen = 0.01f;
    for (SrcVertAnim& va : vanims) {
        if (decay == 0.0f) {
            va.speed = 1.0f;
            continue;
        }
        const float s = std::sqrt(va.pos.x * va.pos.x + va.pos.y * va.pos.y + va.pos.z * va.pos.z);
        const float t = s / (maxLen * decay);
        va.speed = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    }
}

// Everything $vta and $vca both need: the file's frames, the basis indexed by
// the VTA's own vertex numbering, and the basis -> mesh vertex fan-out.
struct VtaBind {
    std::vector<VtaFrame> frames;
    std::vector<VtaVert> base;
    std::unordered_map<int, std::vector<int>> vanimMap;
    int matched = 0; // mesh vertices that found a basis vertex

    const VtaFrame* Frame(int time) const {
        for (const VtaFrame& f : frames)
            if (f.time == time)
                return &f;
        return nullptr;
    }
};

bool BindVta(const std::string& path, const Source& mesh, float scale, VtaBind& bind,
             std::string* err) {
    LineReader r;
    if (!ReadAllLines(path, r, err))
        return false;

    bool sawBlock = false;
    for (;;) {
        const std::string* line = r.Next();
        if (!line)
            break;
        char cmd[1024] = {0};
        if (std::sscanf(line->c_str(), "%1023s", cmd) != 1)
            continue;
        if (_stricmp(cmd, "version") == 0) {
            LineTokens tokens{line->c_str(), r, err, "VTA version", true};
            tokens.Keyword("version");
            int version = 0;
            if (!tokens.Integer(version, "number")) return false;
            if (!tokens.Done() || version != 1) return tokens.Fail("number (expected 1)");
        } else if (_stricmp(cmd, "vertexanimation") == 0) {
            if (!GrabVertexAnimation(r, scale, bind.frames, err))
                return false;
            sawBlock = true;
        } else if (_stricmp(cmd, "nodes") == 0 || _stricmp(cmd, "skeleton") == 0 ||
                   _stricmp(cmd, "triangles") == 0) {
            SkipBlock(r); // the mesh already supplied the skeleton and geometry
        }
    }

    if (!sawBlock || bind.frames.empty()) {
        if (err) *err = "no `vertexanimation` block";
        return false;
    }
    const VtaFrame* basis = bind.Frame(0);
    if (!basis) {
        if (err) *err = "vertexanimation block has no `time 0` basis frame";
        return false;
    }
    for (const auto& e : basis->verts) {
        if (e.first >= static_cast<int>(bind.base.size()))
            bind.base.resize(e.first + 1);
        bind.base[e.first] = e.second;
    }

    std::vector<int> modelToVAnim;
    BuildModelToVAnim(mesh, bind.base, modelToVAnim);

    // invert: one basis vertex feeds every mesh vertex that matched it (a
    // material or UV seam duplicates the mesh vertex, not the basis one)
    for (size_t m = 0; m < modelToVAnim.size(); ++m)
        if (modelToVAnim[m] >= 0) {
            bind.vanimMap[modelToVAnim[m]].push_back(static_cast<int>(m));
            ++bind.matched;
        }
    return true;
}

// One frame -> one delta state + its flexkey. Returns the delta count.
int ImportFrame(const VtaBind& bind, const VtaFrame& frame, const std::string& name,
                float position, float decay, float split, Source& out) {
    SrcMorphAnim morph;
    morph.name = name;
    for (const auto& e : frame.verts) {
        if (e.first >= static_cast<int>(bind.base.size()))
            continue;
        auto it = bind.vanimMap.find(e.first);
        if (it == bind.vanimMap.end())
            continue; // basis vertex has no counterpart in this mesh
        const VtaVert& b = bind.base[e.first];
        const pm::Vector3 d{e.second.pos.x - b.pos.x, e.second.pos.y - b.pos.y,
                            e.second.pos.z - b.pos.z};
        const pm::Vector3 nd{e.second.normal.x - b.normal.x, e.second.normal.y - b.normal.y,
                             e.second.normal.z - b.normal.z};
        // reference float16-min cutoff
        if (d.x * d.x + d.y * d.y + d.z * d.z <= 0.001f * 0.001f &&
            nd.x * nd.x + nd.y * nd.y + nd.z * nd.z <= 0.001f)
            continue;
        for (int m : it->second) {
            float fade = 1.0f;
            if (split != 0.0f) {
                const float t = std::clamp(0.5f - 0.5f * (out.vertex[m].position.x / split),
                                           0.0f, 1.0f);
                fade = t * t * (3.0f - 2.0f * t);
                if (fade == 0.0f)
                    continue;
            }
            SrcVertAnim va;
            va.vertex = m;
            va.pos = {d.x * fade, d.y * fade, d.z * fade};
            va.normal = {nd.x * fade, nd.y * fade, nd.z * fade};
            va.side = 1.0f; // no painted balance; $morphsplitstereo supplies it
            morph.vanims.push_back(va);
        }
    }
    ComputeVertexAnimationSpeed(morph.vanims, decay);

    const int count = static_cast<int>(morph.vanims.size());
    SrcFlexKey key;
    key.name = morph.name;
    key.morphIndex = static_cast<int>(out.morphs.size());
    key.target1 = position;
    out.flexkeys.push_back(std::move(key));
    out.morphs.push_back(std::move(morph));
    return count;
}

} // namespace

bool LoadSyntheticVtaMorphs(const std::vector<SyntheticVtaFrame>& input, Source& out,
                            float scale, const std::vector<VtaFlexOption>& opts,
                            std::string* err) {
    VtaBind bind;
    const SyntheticVtaFrame* base=nullptr;
    for(const auto& frame:input)if(frame.time==0)base=&frame;
    if(!base||base->positions.empty()){if(err)*err="fakevta requires nonempty frame 0";return false;}
    for(const auto& frame:input){
        if(frame.positions.size()!=base->positions.size()||frame.normals.size()!=frame.positions.size()){
            if(err)*err="fakevta OBJ topology differs between frames";return false;
        }
        VtaFrame result;result.time=frame.time;
        for(size_t i=0;i<frame.positions.size();i++)result.verts.push_back({static_cast<int>(i),{{frame.positions[i].x*scale,frame.positions[i].y*scale,frame.positions[i].z*scale},frame.normals[i]}});
        bind.frames.push_back(std::move(result));
    }
    std::vector<VtaVert> basis;
    for(const auto& vertex:bind.Frame(0)->verts)basis.push_back(vertex.second);
    std::vector<int> mapping;
    BuildModelToVAnim(out,basis,mapping);
    bind.base=std::move(basis);
    for(size_t i=0;i<mapping.size();i++)if(mapping[i]>=0)bind.vanimMap[mapping[i]].push_back(static_cast<int>(i));
    for(const auto& opt:opts){
        const VtaFrame* frame=bind.Frame(opt.frame);
        if(opt.frame==0||!frame){if(err)*err="fakevta flex selects unavailable/non-delta frame";return false;}
        ImportFrame(bind, *frame, opt.name, opt.position, opt.decay, opt.split, out);
        out.flexkeys.back().inverted=opt.inverted;out.flexkeys.back().defaultPose=opt.defaultPose;
        for(auto& delta:out.morphs.back().vanims){delta.pos.x*=opt.strength;delta.pos.y*=opt.strength;delta.pos.z*=opt.strength;delta.normal.x*=opt.strength;delta.normal.y*=opt.strength;delta.normal.z*=opt.strength;}
        if(!opt.registerFlex)out.flexkeys.pop_back();
    }
    return true;
}

bool LoadVtaMorphs(const std::string& path, Source& out, float scale,
                   const std::vector<VtaFlexOption>& opts, std::string* err) {
    VtaBind bind;
    if (!BindVta(path, out, scale, bind, err))
        return false;

    std::printf("  vta %s: %d frames, %d/%d mesh verts matched\n", path.c_str(),
                static_cast<int>(bind.frames.size()), bind.matched,
                static_cast<int>(out.vertex.size()));
    for (const VtaFrame& f : bind.frames)
        std::printf("    frame %-4d %7d verts  %s\n", f.time, static_cast<int>(f.verts.size()),
                    f.comment.c_str());

    for (const VtaFlexOption& opt : opts) {
        if (opt.frame == 0) {
            if (err) *err = "flex \"" + opt.name + "\": frame 0 is the basis";
            return false;
        }
        // a flex naming a frame the file does not have just makes no deltas -
        // the reference leaves the empty flexkey to be pruned later
        const VtaFrame* frame = bind.Frame(opt.frame);
        if (!frame) {
            std::fprintf(stderr, "warning: flex \"%s\": no frame %d in %s - skipped\n",
                         opt.name.c_str(), opt.frame, path.c_str());
            continue;
        }
        const int deltas = ImportFrame(bind, *frame, opt.name, opt.position, opt.decay, opt.split, out);
        out.flexkeys.back().inverted = opt.inverted;
        out.flexkeys.back().defaultPose = opt.defaultPose;
        for (auto& va : out.morphs.back().vanims) {
            va.pos.x *= opt.strength; va.pos.y *= opt.strength; va.pos.z *= opt.strength;
            va.normal.x *= opt.strength; va.normal.y *= opt.strength; va.normal.z *= opt.strength;
        }
        if (!opt.registerFlex) out.flexkeys.pop_back();
        std::printf("    flex %-32s frame %-4d %6d deltas  position %.3f decay %.3f\n",
                    opt.name.c_str(), opt.frame, deltas, opt.position, opt.decay);
    }
    return true;
}

// reference Option_VertexCacheAnimationFile: the
// same file a $vta reads, played back rather than posed. Every non-basis frame
// becomes flexdesc "f<i>" and ONE NWAY controller sweeps the whole run over
// 0..1. Stock also emits a "default" flexkey on the basis; it is an empty morph
// that only exists to make its indices line up, so we leave it out.
bool LoadSyntheticVcaMorphs(const std::vector<SyntheticVtaFrame>& frames, Source& out,
                            float scale, const std::string& name, std::string* err) {
    if (!out.morphs.empty() || !out.flexkeys.empty()) {
        if(err)*err="the mesh already has morphs - a .vca must be its only flex source";
        return false;
    }
    std::vector<VtaFlexOption> opts;
    for (const auto& frame:frames) if(frame.time!=0) {
        VtaFlexOption option;option.name="f"+std::to_string(opts.size());
        option.frame=frame.time;option.decay=0;opts.push_back(option);
    }
    if(opts.empty()){if(err)*err="only the basis frame - nothing to play back";return false;}
    if(!LoadSyntheticVtaMorphs(frames,out,scale,opts,err))return false;
    ControllerRemap remap;remap.name=name;remap.type=RemapType::NWay;
    for(size_t i=0;i<opts.size();i++) {
        remap.rawControls.push_back(opts[i].name);
        out.combinationControls.push_back(CombinationControl{opts[i].name});
        CombinationRule rule;rule.flex=static_cast<int>(i);rule.combination.push_back(static_cast<int>(i));
        out.combinationRules.push_back(std::move(rule));
    }
    out.controllerRemaps.push_back(std::move(remap));return true;
}

bool LoadVcaMorphs(const std::string& path, Source& out, float scale, const std::string& name,
                   std::string* err) {
    if (!out.morphs.empty() || !out.flexkeys.empty()) {
        if (err) *err = "the mesh already has morphs - a .vca must be its only flex source";
        return false;
    }

    VtaBind bind;
    if (!BindVta(path, out, scale, bind, err))
        return false;

    // frame order as written, basis dropped; stock numbers f0.. over what is left
    std::vector<const VtaFrame*> anim;
    for (const VtaFrame& f : bind.frames)
        if (f.time != 0)
            anim.push_back(&f);
    if (anim.empty()) {
        if (err) *err = "only the basis frame - nothing to play back";
        return false;
    }

    int deltas = 0;
    for (size_t i = 0; i < anim.size(); ++i) {
        // decay 0 = flat per-vertex speed: a baked frame plays whole, it is not
        // a shape blended in by magnitude
        deltas += ImportFrame(bind, *anim[i], "f" + std::to_string(i), 1.0f, 0.0f, 0.0f, out);
    }

    // the NWAY rig: one raw control per frame, each driving its own flexkey, all
    // grouped under a single multi-controller
    ControllerRemap remap;
    remap.name = name;
    remap.type = RemapType::NWay;
    for (size_t i = 0; i < anim.size(); ++i) {
        const std::string raw = "f" + std::to_string(i);
        remap.rawControls.push_back(raw);
        out.combinationControls.push_back(CombinationControl{raw});
        CombinationRule rule;
        rule.flex = static_cast<int>(i); // index into out.flexkeys
        rule.combination.push_back(static_cast<int>(i));
        out.combinationRules.push_back(std::move(rule));
    }
    out.controllerRemaps.push_back(std::move(remap));

    std::printf("  vca %s -> \"%s\": %d frames, %d/%d mesh verts matched, %d deltas\n",
                path.c_str(), name.c_str(), static_cast<int>(anim.size()), bind.matched,
                static_cast<int>(out.vertex.size()), deltas);
    return true;
}

} // namespace pulse::source
