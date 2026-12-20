#include "HookAura.h"
#include "../../../../../../SDK/NetWork/Packets/LevelEventPacket.h"
#include "../../../../../../SDK/NetWork/Packets/MovePlayerPacket.h"
#include "../../../../../../SDK/NetWork/Packets/PlayerAuthInputPacket.h"
#include "../../../../../../Utils/Minecraft/InvUtil.h"
#include "../../../../../../Utils/Minecraft/TargetUtil.h"
#include "../../../../../../Utils/Minecraft/WorldUtil.h"
#include "../../../../../../Utils/DrawUtil.h"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <cstdlib>

namespace {
double nowMs() {
    using namespace std::chrono;
    return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
}
}

HookAura::HookAura() : Module("AuraHV1", "Made By Shiafin", Category::COMBAT) {
    registerSetting(new SliderSetting<float>("Range", "Attack range", &range, 18.0f, 3.0f, 500.0f));
    registerSetting(new SliderSetting<int>("Delay", "Ticks skipped between attack cycles", &delay, 0, 0, 20));
    registerSetting(new SliderSetting<float>("APS", "Attack cycles per second at 20 TPS", &aps, 15.0f, 1.0f, 5000.0f));
    registerSetting(new SliderSetting<int>("Hit Attempts", "Attempts per target", &hitAttempts, 1, 1, 20));
    registerSetting(new BoolSetting("Use Hook", "Extra single target hit", &useHook, true));
    registerSetting(new SliderSetting<float>("Hook Speed", "Extra hit frequency", &hookSpeed, 10.0f, 1.0f, 24.0f));
    registerSetting(new EnumSetting("Rotations", "Rot mode", {"None", "Normal", "Strafe", "Predict", "Rotate", "StrafeHvH"}, &rotMode, 1));
    registerSetting(new SliderSetting<int>("Rotation Speed", "Maximum degrees per tick", &rotationSpeed, 90, 10, 180));
    registerSetting(new SliderSetting<int>("Rotation Angle", "Rotate yaw divisions, zero disables snapping", &rotationAngle, 180, 0, 10000));
    registerSetting(new SliderSetting<float>("X Axis", "Strafe and StrafeHvH radius, Predict offset", &axis, 2.5f, 0.5f, 40.0f));
    registerSetting(new SliderSetting<float>("Predict", "Horizontal distance threshold", &predict, 0.0f, 0.0f, 15.0f));
    registerSetting(new BoolSetting("Smooth", "Limit angular steps", &smooth, false));
    registerSetting(new SliderSetting<float>("Smooth Speed", "Angular limit multiplier in tenths", &smoothSpeed, 10.0f, 1.0f, 50.0f));
    registerSetting(new BoolSetting("Boost", "One second attack speed boost", &boost, false));
    registerSetting(new SliderSetting<float>("Boost Amount", "Attack rate multiplier", &boostAmount, 2.0f, 1.0f, 10.0f));
    registerSetting(new SliderSetting<float>("Boost Delay", "Seconds between boost windows", &boostDelay, 5.0f, 0.1f, 60.0f));
    registerSetting(new BoolSetting("Flick Rots", "Rotate only on attack ticks", &flick, false));
    registerSetting(new BoolSetting("Force Crit", "Jump input during combat", &forceCrit, false));
    registerSetting(new BoolSetting("Packet Criticals", "Use critical movement offset", &shouldCriticals, false));
    registerSetting(new SliderSetting<float>("Critical Velocity", "Vertical offset", &criticalVelocity, 1.0f, -5.0f, 5.0f));
    registerSetting(new BoolSetting("Strike Mode", "Use absolute vertical offset", &strikeMode, false));
    registerSetting(new SliderSetting<int>("Max Targets", "Multi target limit", &maxTargets, 1, 1, 20));
    registerSetting(new SliderSetting<int>("HitChance", "Chance per attempt", &hitChance, 100, 0, 100));
    registerSetting(new BoolSetting("Randomize Rot", "Small random aim offsets", &randomize, false));
    registerSetting(new BoolSetting("Sprint Reset", "Clear sprint input once after attacking", &sprintReset, false));
    registerSetting(new BoolSetting("Auto Sprint", "Sprint while tracking", &autoSprint, false));
    registerSetting(new BoolSetting("Hurttime", "Skip hurt time above eight", &hurt, false));
    registerSetting(new EnumSetting("Weapon", "Auto switch to best weapon", {"None", "Switch", "Spoof"}, &weapon, 0));
    registerSetting(new BoolSetting("RainMode", "Equips trident in water or rain", &rainMode, false));
    registerSetting(new BoolSetting("EatStop", "Pause during item use", &eatStop, false));
    registerSetting(new BoolSetting("NoSwing", "Skip local swing", &noSwing, false));
    registerSetting(new BoolSetting("Target Visualize", "Draw a moving ring", &visual, false));
    registerSetting(new EnumSetting("Hit Type", "Attack selection", {"Single", "Multi"}, &hitType, 0));
    registerSetting(new EnumSetting("Aim Mode", "Target point", {"Head", "Body", "Feet", "Random"}, &aim, 1));
    registerSetting(new BoolSetting("Mobs", "Include mobs", &mobs, false));
}

std::string HookAura::getModeText() { return hitType ? "Multi" : "Single"; }

void HookAura::releaseInput(LocalPlayer* lp, bool movementOnly) {
    if (lp && (steering || sprintOwned)) {
        auto* in = lp->getMoveInputComponent();
        if (in && steering && in->mMoveVector.x == writtenInput.x &&
            in->mMoveVector.y == writtenInput.y)
            in->mMoveVector = previousInput;
        if (!movementOnly && sprintOwned && (!in || !in->mIsSprinting)) lp->setSprinting(false);
    }
    steering = false;
    if (!movementOnly) sprintOwned = false;
}

void HookAura::clearTarget() {
    locked = nullptr;
    active = shouldRot = didSprintReset = false;
    hookCounter = delayCounter = 0;
    boostStart = 0;
    std::lock_guard<std::mutex> guard(renderMutex);
    ring = false;
}

void HookAura::onDisable() {
    releaseInput(GI::getLocalPlayer());
    clearTarget();
    targets.clear();
    lastAttack = 0;
    isRaining = false;
}

void HookAura::onEnable() { onDisable(); }

float HookAura::wrapAngle(float angle) {
    return std::isfinite(angle) ? std::remainder(angle, 360.f) : 0.f;
}

Vec2<float> HookAura::getRotationsTo(Vec3<float> eye, Vec3<float> target) {
    float dx = target.x - eye.x;
    float dy = target.y - eye.y;
    float dz = target.z - eye.z;
    float dist = std::sqrt(dx * dx + dz * dz);

    float yaw = atan2f(dz, dx) * (180.0f / 3.14159265359f) - 90.0f;
    float pitch = -atan2f(dy, dist) * (180.0f / 3.14159265359f);

    return {wrapAngle(pitch), wrapAngle(yaw)};
}

Vec2<float> HookAura::smoothRotations(Vec2<float> current, Vec2<float> target, float speed) {
    float yawDiff = wrapAngle(target.y - current.y);
    float pitchDiff = wrapAngle(target.x - current.x);

    float yawChange = std::clamp(yawDiff, -speed, speed);
    float pitchChange = std::clamp(pitchDiff, -speed, speed);

    return {wrapAngle(current.x + pitchChange), wrapAngle(current.y + yawChange)};
}


bool HookAura::isUnderRain(LocalPlayer* localPlayer) {
    if(!localPlayer)
        return false;
    if(localPlayer->isInWater() || localPlayer->getStatusFlag(ActorFlags::Swimming) ||
       localPlayer->isInLiquid())
        return true;
    if(isRaining)
        return true;
    return false;
}

int HookAura::getTridentSlot() {
    auto player = GI::getLocalPlayer();
    if(!player)
        return -1;
    auto supplies = player->getsupplies();
    if(!supplies)
        return -1;
    auto container = supplies->getcontainer();
    if(!container)
        return -1;

    for(int i = 0; i < 9; i++) {
        auto item = container->getItem(i);
        if(!InvUtil::isVaildItem(item))
            continue;
        int itemId = InvUtil::getItemId(item);
        if(itemId == 579)
            return i;
        std::string name = InvUtil::getItemName(item);
        if(name.find("trident") != std::string::npos || name.find("Trident") != std::string::npos)
            return i;
    }

    for(int i = 9; i < 36; i++) {
        auto item = container->getItem(i);
        if(!InvUtil::isVaildItem(item))
            continue;
        int itemId = InvUtil::getItemId(item);
        if(itemId == 579)
            return i;
        std::string name = InvUtil::getItemName(item);
        if(name.find("trident") != std::string::npos || name.find("Trident") != std::string::npos)
            return i;
    }
    return -1;
}

int HookAura::getBestWeaponSlot(Actor*) {
    auto player = GI::getLocalPlayer();
    if(!player)
        return 0;

    if(rainMode && isUnderRain(player)) {
        int tridentSlot = getTridentSlot();
        if(tridentSlot != -1 && tridentSlot < 9)
            return tridentSlot;
    }

    auto supplies = player->getsupplies();
    if(!supplies)
        return 0;
    auto container = supplies->getcontainer();
    if(!container)
        return supplies->mSelectedSlot;

    int bestSlot = supplies->mSelectedSlot;
    int bestDamage = 0;

    for(int i = 0; i < 9; i++) {
        auto item = container->getItem(i);
        if(!InvUtil::isVaildItem(item))
            continue;

        int itemId = InvUtil::getItemId(item);
        int damage = 0;
        switch(itemId) {
            case 268:
                damage = 4;
                break;
            case 271:
                damage = 7;
                break;
            case 272:
                damage = 5;
                break;
            case 275:
                damage = 9;
                break;
            case 267:
                damage = 6;
                break;
            case 258:
                damage = 9;
                break;
            case 283:
                damage = 4;
                break;
            case 286:
                damage = 7;
                break;
            case 276:
                damage = 7;
                break;
            case 279:
                damage = 9;
                break;
            case 743:
                damage = 8;
                break;
            case 746:
                damage = 10;
                break;
            default:
                break;
        }

        if(damage == 0) {
            const std::string name = InvUtil::getItemName(item);

            if(name.find("sword") != std::string::npos || name.find("axe") != std::string::npos) {
                damage = 3;
            }
    }

        if(damage > bestDamage) {
            bestDamage = damage;
            bestSlot = i;
        }
    }
    return bestSlot;
}

void HookAura::track(LocalPlayer* lp, Actor* target) {
    auto eye = lp->getPos();
    auto pos = target->getPos();
    float height = 1.8f;
    if (auto* box = target->getAABBShapeComponent()) {
        height = std::clamp(box->mMax.y - box->mMin.y, .1f, 32.f);
        pos.y = box->mMin.y;
    } else pos.y -= 1.6f;
    {
        std::lock_guard<std::mutex> guard(renderMutex);
        ring = visual;
        center = pos;
        halfHeight = height * .5f;
        center.y += halfHeight;
    }
    if (rotMode == 0) return;
    const float fraction = aim == 0 ? .85f : aim == 1 ? .5f : aim == 2 ? .08f :
                           .15f + float(std::rand() % 101) * .007f;
    pos.y += height * fraction;
    float dx = pos.x - eye.x, dz = pos.z - eye.z;
    float distance = std::hypot(dx, dz);
    if (rotMode == 3 && distance < predict) {
        if (auto* r = target->getActorRotationComponent()) {
            const float angle = (r->mYaw - 60.f) * .01745329252f;
            pos.x -= std::cos(angle) * axis;
            pos.z -= std::sin(angle) * axis;
        }
    }
    const bool hvh = rotMode == 5;
    auto direct = getRotationsTo(eye, pos);
    auto desired = direct;
    if (hvh) {
        // Track the current hitbox, even when crossing the target in a single tick.
        lockPoint = pos;
        if (distance < .001f) desired.y = currentRot.y;
    }
    if (rotMode == 4 && rotationAngle > 0) {
        float step = 360.f / rotationAngle;
        desired.y = std::round(desired.y / step) * step;
    }
    float speed = float(rotationSpeed);
    auto next = smoothRotations(currentRot, desired, speed);
    if (smooth) {
        float yawLimit = 180.f * smoothSpeed / 10.f;
        float pitchLimit = 90.f * smoothSpeed / 10.f;
        next.y = currentRot.y + std::clamp(wrapAngle(next.y - currentRot.y), -yawLimit, yawLimit);
        next.x = currentRot.x + std::clamp(next.x - currentRot.x, -pitchLimit, pitchLimit);
    }
    if (hvh) {
        // Permit smoothing only within a narrow cone around the selected point.
        const float cone = (std::min)(1.5f, std::atan2(.06f, distance) * 57.29578f);
        next.y = desired.y + std::clamp(wrapAngle(next.y - desired.y), -cone, cone);
        next.x = desired.x + std::clamp(next.x - desired.x, -cone, cone);
    }
    currentRot = next;
    currentRot.y = wrapAngle(currentRot.y);
    rotAngle = currentRot;
    if (randomize) {
        rotAngle.y += (std::rand() % 100 - 50) * .01f;
        rotAngle.x += (std::rand() % 100 - 50) * .01f;
    }
    rotAngle.x = std::clamp(rotAngle.x, -90.f, 90.f);
    rotAngle.y = wrapAngle(rotAngle.y);

    // Keep the crosshair centered. Apply the radius to movement only.
    if (rotMode == 2 || hvh) {
        auto* in = lp->getMoveInputComponent();
        if (!in || in->mIsMoveLocked || in->mIsSneakDown) return;
        float radial = std::clamp((distance - axis) * .8f, -1.f, 1.f);
        float tangent = std::sqrt((std::max)(0.f, 1.f - radial * radial));
        float facing = rotAngle.y;
        if (flick) {
            if (auto* r = lp->getActorRotationComponent()) facing = r->mYaw;
        }
        float delta = wrapAngle(direct.y - facing) * .01745329252f;
        previousInput = in->mMoveVector;
        writtenInput = {tangent * std::cos(delta) - radial * std::sin(delta),
                        radial * std::cos(delta) + tangent * std::sin(delta)};
        in->mMoveVector = writtenInput;
        steering = true;
    }
}

void HookAura::onNormalTick(LocalPlayer* lp) {
    // Restore only the input vector previously written by this module.
    if (steering) releaseInput(lp, true);
    targets.clear();
    auto* level = lp ? GI::getLevel() : nullptr;
    if (lp && level && rainMode && isUnderRain(lp)) {
        int slot = getTridentSlot();
        if (auto* bag = lp->getsupplies()) {
            int old = bag->mSelectedSlot;
            if (slot >= 0 && slot != old) {
                if (slot < 9) bag->mSelectedSlot = slot;
                else InvUtil::moveItem(slot, old);
                InvUtil::sendMobEquipment(slot < 9 ? slot : old);
            }
        }
    }
    if (lp && level && lp->getStateVectorComponent() && lp->getgamemode() &&
        !(eatStop && lp->getItemUseDuration() > 0)) {
        auto here = lp->getPos();
        for (auto* a : level->getRuntimeActorList()) {
            if (!a || a == lp || !a->getStateVectorComponent() || !a->getAABBShapeComponent()) continue;
            float d = WorldUtil::distanceToEntity(here, a);
            if (d <= range && TargetUtil::isTargetValid(a, mobs, range))
                targets.push_back({a, d});
        }
    }
    if (targets.empty()) {
        releaseInput(lp);
        clearTarget();
        return;
    }
    const int count = hitType ? (std::min)(int(targets.size()), (std::max)(1, maxTargets)) : 1;
    std::partial_sort(targets.begin(), targets.begin() + count, targets.end(),
        [this](const Candidate& a, const Candidate& b) {
            if ((a.actor == locked) != (b.actor == locked)) return a.actor == locked;
            return a.distance < b.distance;
        });
    Actor* target = targets.front().actor;
    if (locked != target || !shouldRot) {
        if (auto* r = lp->getActorRotationComponent()) currentRot = {r->mPitch, r->mYaw};
    }
    locked = target;
    active = true;
    if (!autoSprint && sprintOwned) releaseInput(lp);
    if (autoSprint) {
        if (auto* in = lp->getMoveInputComponent()) {
            if (!in->mIsSneakDown && !in->mIsMoveLocked) {
                lp->setSprinting(true);
                sprintOwned = true;
            } else if (sprintOwned) releaseInput(lp);
        }
    }
    float timer = 1.f;
    if (auto* ci = GI::getClientInstance()) {
        auto* sim = ci->minecraftSim;
        if (sim && sim->getGameSimulation() && std::isfinite(sim->getSimSpeed()))
            timer = std::clamp(sim->getSimSpeed(), .05f, 10.f);
    }
    double now = nowMs();
    if (!boost) boostStart = 0;
    else if (!boostStart || now >= boostStart + 1000.) boostStart = now + boostDelay * 1000.;
    const double multiplier = boost && now >= boostStart ? boostAmount : 1.;
    const double interval = 1000. / ((std::max)(1.f, aps) * multiplier * timer);
    bool ready = delayCounter++ >= delay;
    if (ready) delayCounter = 0;
    ready = ready && now - lastAttack >= interval;
    shouldRot = rotMode != 0 && !flick;
    track(lp, target);
    if (!ready) return;
    auto* gm = lp->getgamemode();
    int restore = -1;
    if (weapon != 0) {
        if (auto* bag = lp->getsupplies()) {
            int old = bag->mSelectedSlot;
            int slot = getBestWeaponSlot(target);
            if (old != slot) bag->mSelectedSlot = slot;
            if (weapon == 2) {
                restore = old;
                InvUtil::sendMobEquipment(slot);
            }
        }
    }
    bool attacked = false;
    for (int i = 0; i < count; ++i) {
        auto* a = targets[i].actor;
        if (hurt) {
            auto* ht = a->getMobHurtTimeComponent();
            if (ht && ht->mHurtTime > 8) continue;
        }
        int attempts = hitAttempts;
        if (!hitType && useHook) {
            int period = hookSpeed > 10 ? (std::max)(1, 25 - int(hookSpeed)) : 5;
            if (++hookCounter >= period) { ++attempts; hookCounter = 0; }
        }
        for (int j = 0; j < attempts; ++j) {
            if (std::rand() % 100 >= hitChance) continue;
            if (!attacked) {
                shouldRot = rotMode != 0;
                didSprintReset = sprintReset;
                attacked = true;
                if (flick) onUpdateRotation(lp);
            }
            gm->attack(a);
            if (!noSwing) lp->swing();
        }
    }
    if (restore >= 0) {
        if (auto* bag = lp->getsupplies()) bag->mSelectedSlot = restore;
    }
    lastAttack = now;
}

void HookAura::onUpdateRotation(LocalPlayer* lp) {
    if (!lp || !shouldRot || !rotMode) return;
    if (rotMode == 5 && lp->getStateVectorComponent()) {
        // Refresh the bearing if local movement ran after the combat tick.
        auto eye = lp->getPos();
        auto fresh = getRotationsTo(eye, lockPoint);
        if (std::hypot(eye.x - lockPoint.x, eye.z - lockPoint.z) > .001f &&
            (std::abs(wrapAngle(fresh.y - rotAngle.y)) > 2.f ||
             std::abs(fresh.x - rotAngle.x) > 2.f))
            rotAngle = currentRot = fresh;
    }
    if (auto* r = lp->getActorRotationComponent()) {
        r->mPitch = r->mOldPitch = rotAngle.x;
        r->mYaw = r->mOldYaw = rotAngle.y;
    }
    if (rotMode == 2) return;
    if (auto* head = lp->getActorHeadRotationComponent()) head->mHeadRot = rotAngle.y;
    if (auto* body = lp->getMobBodyRotationComponent()) body->yBodyRot = rotAngle.y;
}

void HookAura::onSendPacket(Packet* packet) {
    if (!active || !packet) return;
    if (packet->getId() == PacketID::PlayerAuthInput) {
        auto* input = static_cast<PlayerAuthInputPacket*>(packet);
        if (shouldRot && rotMode) {
            input->mRot = rotAngle;
            input->mYHeadRot = rotAngle.y;
        }
        if (sprintReset && didSprintReset) {
            input->mInputData &= ~(AuthInputAction::SPRINT_DOWN | AuthInputAction::SPRINTING);
            didSprintReset = false;
        }
        if (forceCrit) {
            input->mInputData |= AuthInputAction::JUMP_DOWN;
            input->mInputData |= AuthInputAction::JUMPING;
        }
    }
    if ((shouldCriticals || forceCrit) && packet->getId() == PacketID::MovePlayer) {
        auto* movement = static_cast<MovePlayerPacket*>(packet);
        movement->mPos.y += strikeMode ? std::abs(criticalVelocity) : criticalVelocity;
    }
}

void HookAura::onLevelRender() {
    Vec3<float> point{};
    float amplitude;
    {
        std::lock_guard<std::mutex> guard(renderMutex);
        if (!ring) return;
        point = center;
        amplitude = halfHeight;
    }
    point.y += amplitude * float(std::sin(nowMs() * .00251327412));
    DrawUtil::drawCircle3d(point, .7f, UIColor(255, 210, 60, 255), 36);
}

void HookAura::onReceivePacket(Packet* packet, bool*) {
    if(!packet)
        return;

    if(packet->getId() == PacketID::LevelEvent) {
        auto* lep = reinterpret_cast<LevelEventPacket*>(packet);
        if(lep) {
            if(lep->mEventId == LevelEventPacket::EVENT_START_RAIN ||
               lep->mEventId == LevelEventPacket::EVENT_START_THUNDER) {
                isRaining = true;
            } else if(lep->mEventId == LevelEventPacket::EVENT_STOP_RAIN ||
                      lep->mEventId == LevelEventPacket::EVENT_STOP_THUNDER) {
                isRaining = false;
            }
        }
    }
}
