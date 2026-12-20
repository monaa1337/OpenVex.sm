#include "AngelWings.h"

#include <DrawUtil.h>
#include <Windows.h>
#include <algorithm>
#include <cmath>

AngelWings::AngelWings()
    : Module("AngelWings", "Draws animated angel wings on your back", Category::RENDER) {
    registerSetting(new ColorSetting("Color", "Wing color", &color, UIColor(255, 255, 255, 220)));
    registerSetting(new SliderSetting<float>("Size", "Wing size", &size, 0.9f, 0.4f, 3.0f));
    registerSetting(new SliderSetting<float>("Speed", "Flap animation speed", &speed, 1.0f, 0.2f, 3.0f));
    registerSetting(new BoolSetting("Outline", "Draw feather outlines", &outline, false));
}

namespace {
struct WPoint {
    float x, y, z;
};

WPoint bezier(const WPoint& p0, const WPoint& p1, const WPoint& p2, const WPoint& p3, float t) {
    float u = 1.f - t;
    float b0 = u * u * u;
    float b1 = 3.f * u * u * t;
    float b2 = 3.f * u * t * t;
    float b3 = t * t * t;
    return {p0.x * b0 + p1.x * b1 + p2.x * b2 + p3.x * b3,
            p0.y * b0 + p1.y * b1 + p2.y * b2 + p3.y * b3,
            p0.z * b0 + p1.z * b1 + p2.z * b2 + p3.z * b3};
}

inline UIColor fadeColor(const UIColor& c, float mul) {
    int alpha = static_cast<int>(static_cast<float>(c.a) * mul);
    alpha = std::clamp(alpha, 0, 255);
    return UIColor(c.r, c.g, c.b, static_cast<uint8_t>(alpha));
}
}  // namespace

void AngelWings::onLevelRender() {
    LocalPlayer* lp = Game.getLocalPlayer();
    if(!lp || !lp->getStateVectorComponent())
        return;

    StateVectorComponent* sv = lp->getStateVectorComponent();
    if(!sv)
        return;

    // Interpolate position/rotation the same way the game's renderer does, so the wings stay
    // glued to the body while flying/moving instead of snapping behind it.
    static ULONGLONG lastTickMs = 0;
    static Vec3<float> lastSeenPos(0.f, 0.f, 0.f);
    static bool tickInit = false;

    const ULONGLONG nowMs = GetTickCount64();
    if(!tickInit || sv->mPos.x != lastSeenPos.x || sv->mPos.y != lastSeenPos.y ||
       sv->mPos.z != lastSeenPos.z) {
        lastTickMs = nowMs;
        lastSeenPos = sv->mPos;
        tickInit = true;
    }

    float partial = static_cast<float>(nowMs - lastTickMs) / 50.f;
    if(partial < 0.f)
        partial = 0.f;
    if(partial > 1.f)
        partial = 1.f;

    Vec3<float> feet;
    if(sv->mPosOld.dist(sv->mPos) > 2.f) {
        feet = sv->mPos;  // teleport / respawn: snap instead of lerping across the map
    } else {
        feet = sv->mPosOld.lerpTo(sv->mPos, partial);
    }

    // For the local player mPos can sit at eye height instead of the feet, which pushed the
    // wings way above the head. Remove that offset using the body's own hitbox so the wings
    // always anchor to the visible player model (no-op when mPos already is the feet).
    if(AABBShapeComponent* shape = lp->getAABBShapeComponent()) {
        float eyeOffset = sv->mPos.y - shape->mMin.y;
        if(eyeOffset > 0.f && eyeOffset < 2.5f)
            feet.y -= eyeOffset;
    }

    float yaw = 0.f;
    if(auto* rc = lp->getActorRotationComponent()) {
        float dy = rc->mYaw - rc->mOldYaw;
        while(dy > 180.f)
            dy -= 360.f;
        while(dy < -180.f)
            dy += 360.f;
        yaw = rc->mOldYaw + dy * partial;
    }

    const float yawRad = yaw * PI / 180.f;
    const float sx = sinf(yawRad);
    const float cx = cosf(yawRad);

    // Player basis: forward = (-sin, 0, cos), right = (-cos, 0, -sin), back = (sin, 0, -cos)
    const Vec3<float> right(-cx, 0.f, -sx);
    const Vec3<float> back(sx, 0.f, -cx);

    const float backOffset = 0.10f + 0.05f * size;
    const Vec3<float> center(feet.x + back.x * backOffset, feet.y + 0.98f + 0.03f * size,
                             feet.z + back.z * backOffset);

    const float time = static_cast<float>(GetTickCount64() % 3600000ULL) / 1000.f;
    const float phase = time * 2.0f * speed;

    // Global flap (rotate wing around local Z -> raises / lowers it) and sweep (pull tips back)
    const float theta = 0.10f + 0.42f * (0.5f + 0.5f * sinf(phase));
    const float phi = 0.16f * sinf(phase - 0.6f);
    const float ct = cosf(theta), st = sinf(theta);
    const float cph = cosf(phi), sph = sinf(phi);

    auto xform = [&](WPoint p) -> WPoint {
        float x1 = p.x * ct - p.y * st;
        float y1 = p.x * st + p.y * ct;
        float z1 = p.z;
        return {x1 * cph - z1 * sph, y1, x1 * sph + z1 * cph};
    };

    auto toWorld = [&](const WPoint& p, float side) -> Vec3<float> {
        float wx = p.x * side;
        return Vec3<float>(center.x + right.x * wx + back.x * p.z,
                           center.y + p.y,
                           center.z + right.z * wx + back.z * p.z);
    };

    auto pushVert = [&](const Vec3<float>& w, const UIColor& c) {
        DrawUtil::quad3dRenderList.emplace_back(
            Vec3<float>(w.x - DrawUtil::origin.x, w.y - DrawUtil::origin.y,
                        w.z - DrawUtil::origin.z),
            c);
    };

    // Wing arm curve (local, unit size): rises from the spine, arches over, droops at the tip
    const WPoint p0{0.05f, 0.12f, 0.00f};
    const WPoint p1{0.42f, 0.86f, 0.02f};
    const WPoint p2{1.15f, 0.96f, 0.06f};
    const WPoint p3{1.78f, 0.44f, 0.12f};

    auto emitFeather = [&](float t, float lenMul, float widMul, float alphaMul, float yLift,
                           float zLift) {
        WPoint arm = bezier(p0, p1, p2, p3, t);
        WPoint root{arm.x * size, (arm.y - 0.04f) * size + yLift, arm.z * size + zLift};

        // Fan direction: inner feathers hang down, outer feathers sweep outward
        float dx = 0.16f + 0.95f * t;
        float dy = -(0.95f - 0.35f * t);
        float dl = sqrtf(dx * dx + dy * dy);
        dx /= dl;
        dy /= dl;

        float profile = 0.55f + 0.90f * sinf(powf(t, 0.85f) * PI * 0.80f);
        float len = profile * lenMul * size;

        // Per-feather ripple (tip lags behind the flap)
        float rip = 0.10f * sinf(phase - t * 2.2f);
        float cr = cosf(rip), sr = sinf(rip);
        float rdx = dx * cr - dy * sr;
        float rdy = dx * sr + dy * cr;

        float wRoot = 0.045f * size * widMul;
        float wMid = 0.150f * size * widMul * (0.85f + 0.25f * t);
        float wTip = 0.008f * size * widMul;

        float px = -rdy, py = rdx;

        auto centerAt = [&](float s) -> WPoint {
            return WPoint{root.x + rdx * len * s, root.y + rdy * len * s,
                          root.z + 0.09f * size * s * (0.4f + 0.6f * s)};
        };

        auto emitSegment = [&](float s0, float w0, float a0, float s1, float w1, float a1) {
            WPoint c0 = centerAt(s0);
            WPoint c1 = centerAt(s1);

            WPoint A0{c0.x + px * w0, c0.y + py * w0, c0.z};
            WPoint B0{c0.x - px * w0, c0.y - py * w0, c0.z};
            WPoint A1{c1.x + px * w1, c1.y + py * w1, c1.z};
            WPoint B1{c1.x - px * w1, c1.y - py * w1, c1.z};

            A0 = xform(A0);
            B0 = xform(B0);
            A1 = xform(A1);
            B1 = xform(B1);

            UIColor ca0 = fadeColor(color, a0 * alphaMul);
            UIColor cb0 = fadeColor(color, a0 * alphaMul);
            UIColor ca1 = fadeColor(color, a1 * alphaMul);
            UIColor cb1 = fadeColor(color, a1 * alphaMul);

            for(int side = -1; side <= 1; side += 2) {
                Vec3<float> wA0 = toWorld(A0, static_cast<float>(side));
                Vec3<float> wB0 = toWorld(B0, static_cast<float>(side));
                Vec3<float> wA1 = toWorld(A1, static_cast<float>(side));
                Vec3<float> wB1 = toWorld(B1, static_cast<float>(side));

                if(side > 0) {
                    pushVert(wA0, ca0);
                    pushVert(wB0, cb0);
                    pushVert(wB1, cb1);
                    pushVert(wA1, ca1);
                } else {
                    pushVert(wA0, ca0);
                    pushVert(wA1, ca1);
                    pushVert(wB1, cb1);
                    pushVert(wB0, cb0);
                }
            }
        };

        // Root -> widest point -> pointed tip
        emitSegment(0.f, wRoot, 1.00f, 0.42f, wMid, 0.78f);
        emitSegment(0.42f, wMid, 0.78f, 1.f, wTip, 0.30f);

        if(outline) {
            WPoint wRootP = xform(root);
            WPoint wTipP = xform(centerAt(1.f));
            for(int side = -1; side <= 1; side += 2) {
                DrawUtil::drawLine3d(toWorld(wRootP, static_cast<float>(side)),
                                     toWorld(wTipP, static_cast<float>(side)), color);
            }
        }
    };

    // Leading-edge arm outline
    if(outline) {
        const int armSegs = 8;
        for(int side = -1; side <= 1; side += 2) {
            WPoint prev = xform(WPoint{p0.x * size, p0.y * size, p0.z * size});
            for(int i = 1; i <= armSegs; ++i) {
                float t = static_cast<float>(i) / static_cast<float>(armSegs);
                WPoint bp = bezier(p0, p1, p2, p3, t);
                WPoint cur = xform(WPoint{bp.x * size, bp.y * size, bp.z * size});
                DrawUtil::drawLine3d(toWorld(prev, static_cast<float>(side)),
                                     toWorld(cur, static_cast<float>(side)), color);
                prev = cur;
            }
        }
    }

    // Main flight feathers
    const int primaries = 9;
    for(int i = 0; i < primaries; ++i) {
        float t = 0.06f + 0.94f * (static_cast<float>(i) / static_cast<float>(primaries - 1));
        emitFeather(t, 1.0f, 1.0f, 1.0f, 0.f, 0.f);
    }

    // Short covert feathers layered on top for a fuller wing
    const int coverts = 5;
    float liftY = 0.07f * size;
    float liftZ = -0.03f * size;
    for(int i = 0; i < coverts; ++i) {
        float t = 0.10f + 0.52f * (static_cast<float>(i) / static_cast<float>(coverts - 1));
        emitFeather(t, 0.50f, 0.95f, 0.90f, liftY, liftZ);
    }
}
