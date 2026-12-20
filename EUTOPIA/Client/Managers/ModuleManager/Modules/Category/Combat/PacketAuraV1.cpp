#include "PacketAuraV1.h"

#include <algorithm>
#include <memory>
#include <string>
#include <utility>

#include "../../../../../../SDK/GlobalInstance.h"
#include "../../../../../../SDK/NetWork/Packets/InventoryTranscationPacket.h"
#include "../../../../../../SDK/World/Inventory/Transcation/ItemUseOnActorInventoryTransaction.h"
#include "../../../../../../SDK/World/Item/NetworItemStackDescriptor.h"
#include "../../../../../../Utils/Minecraft/InvUtil.h"
#include "../../../../../../Utils/Minecraft/TargetUtil.h"
#include "../../../../../../Utils/Minecraft/WorldUtil.h"
#include "../../../../../../SDK/NetWork/MinecraftPacket.h"
#include <chrono>
#include <cmath>

PacketAuraV1::PacketAuraV1()
    : Module("AuraPV1", "Made By Shiafin", Category::COMBAT) {
    registerSetting(new SliderSetting<float>("Range", "Attack range in blocks", &range, 5.f, 1.f, 500.f));
    registerSetting(new SliderSetting<float>("CPS", "Attacks per second", &cps, 15.f, 1.f, 500.f));
    registerSetting(new SliderSetting<int>("Delay", "Ticks skipped between CPS checks", &delay, 0, 0, 20));
    registerSetting(new SliderSetting<int>("Hit Burst", "Hits per target each cycle", &hitBurst, 1, 1, 20));
    registerSetting(new EnumSetting("Rotation Mode", "Choose target tracking behavior",
                                    {"None", "Strafe", "Predict"}, &rotationMode, StrafeMode));
    registerSetting(new BoolSetting("Target Strafe", "Keep aim on the target while turning the body to its side", &strafe, false));
    registerSetting(new BoolSetting("UsePacket", "Use transactions instead of GameMode attacks", &usePacket, true));
    registerSetting(new SliderSetting<int>("Packet Amount", "Transactions per hit with UsePacket enabled", &packetAmount, 1, 1, 20));
    registerSetting(new EnumSetting("Switch", "Weapon selection", {"None", "Switch", "Spoof"}, &switchMode, 0));
    registerSetting(new BoolSetting("Hurttime", "Skip targets with hurt time above 8 ticks", &hurttime, false));
    registerSetting(new EnumSetting("Hit Mode", "Choose the nearest target or all eligible targets", {"Single", "Multi"}, &mode, 0));
    registerSetting(new BoolSetting("Mobs", "Include mobs", &includeMobs, false));
}

std::string PacketAuraV1::getModeText() { return mode == 0 ? "Single" : "Multi"; }

void PacketAuraV1::onEnable() {
    targets.clear();
    rotate = false;
    delayCounter = 0;
    lastAttackTime = 0;
}

void PacketAuraV1::releaseInput(LocalPlayer* lp) {
    if (!steering) return;
    steering = false;
    auto* in = lp ? lp->getMoveInputComponent() : nullptr;
    if (in && in->mMoveVector.x == writtenInput.x && in->mMoveVector.y == writtenInput.y)
        in->mMoveVector = previousInput;
}

void PacketAuraV1::onDisable() {
    releaseInput(GI::getLocalPlayer());
    onEnable();
}

bool PacketAuraV1::ready(std::uint64_t now) {
    if (delay > 0 && delayCounter++ < delay) return false;
    delayCounter = 0;
    const auto interval = static_cast<std::uint64_t>(1000.f / (std::max)(1.f, cps));
    if (now - lastAttackTime < interval) return false;
    lastAttackTime = now;
    return true;
}

int PacketAuraV1::getBestWeaponSlot(Actor*) noexcept {
    auto player = GI::getLocalPlayer();
    if(!player)
        return 0;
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

        std::string name = InvUtil::getItemName(item);
        if(name.find("sword") != std::string::npos || name.find("axe") != std::string::npos) {
            if(damage == 0)
                damage = 3;
        }

        if(damage > bestDamage) {
            bestDamage = damage;
            bestSlot = i;
        }
    }
    return bestSlot;
}

bool PacketAuraV1::sendAttackPacket(Actor* target, LocalPlayer* localPlayer) {
    auto* sender = GI::getPacketSender();
    auto* rt = target->getRuntimeIDComponent();
    auto* bag = localPlayer->getsupplies();
    if (!sender || !rt || !bag || !bag->getcontainer()) return false;
    const int slot = bag->mSelectedSlot;
    if (slot < 0 || slot >= 9) return false;
    auto pkt = MinecraftPacket::createPacket<InventoryTransactionPacket>();
    if (!pkt) return false;
    auto tx = std::make_unique<ItemUseOnActorInventoryTransaction>();
    tx->mActorId = rt->mRuntimeID;
    tx->mActionType = ItemUseOnActorInventoryTransaction::ActionType::Attack;
    if (auto* item = bag->getcontainer()->getItem(slot))
        tx->mItemInHand = NetworkItemStackDescriptor(*item);
    tx->mSlot = slot;
    tx->mPlayerPos = localPlayer->getPos();
    tx->mClickPos = Vec3<float>(.1f, .5f, .1f);
    pkt->mTransaction = std::move(tx);
    sender->send(pkt.get());
    return true;
}

void PacketAuraV1::updateAim(LocalPlayer* lp, Actor* target) {
    if (rotationMode == NoneMode) return;
    constexpr float axis = 2.5f;
    auto eye = lp->getRenderPositionComponent() ? lp->getEyePos() : lp->getPos();
    auto point = target->getRenderPositionComponent() ? target->getEyePos() : target->getPos();
    auto local = lp->getPos();
    float distance = std::hypot(point.x - local.x, point.z - local.z);
    // Use Range as the prediction threshold without adding another slider.
    if (rotationMode == PredictMode && distance < range) {
        if (auto* r = target->getActorRotationComponent()) {
            float angle = (r->mYaw - 60.f) * .01745329252f;
            point.x -= std::cos(angle) * axis;
            point.z -= std::sin(angle) * axis;
        }
    }
    if (eye.dist(point) < .001f) return;
    look = eye.CalcAngle(point);
    bodyLook = look;
    if (strafe) {
        auto pos = lp->getPos();
        float side = std::atan2(point.z - pos.z, point.x - pos.x) + 1.570796327f;
        point.x += 2.5f * std::cos(side);
        point.z += 2.5f * std::sin(side);
        bodyLook = eye.CalcAngle(point);
    }
    rotate = std::isfinite(look.x) && std::isfinite(look.y) && std::isfinite(bodyLook.y);
    if (!rotate || rotationMode != StrafeMode) return;
    auto* in = lp->getMoveInputComponent();
    if (!in || in->mIsMoveLocked || in->mIsSneakDown) return;
    const float radial = std::clamp((distance - axis) * .8f, -1.f, 1.f);
    const float tangent = std::sqrt((std::max)(0.f, 1.f - radial * radial));
    previousInput = in->mMoveVector;
    writtenInput = {tangent, radial};
    in->mMoveVector = writtenInput;
    steering = true;
}

void PacketAuraV1::onUpdateRotation(LocalPlayer* lp) {
    if (!lp || !rotate || rotationMode == NoneMode) return;
    auto* rot = lp->getActorRotationComponent();
    if (!rot) return;
    rot->mPitch = look.x;
    rot->mYaw = look.y;
    if (auto* head = lp->getActorHeadRotationComponent()) head->mHeadRot = bodyLook.y;
    if (auto* body = lp->getMobBodyRotationComponent()) body->yBodyRot = bodyLook.y;
}

void PacketAuraV1::onNormalTick(LocalPlayer* lp) {
    releaseInput(lp);
    targets.clear();
    rotate = false;
    if (!lp || !lp->getStateVectorComponent()) return;
    auto* level = GI::getLevel();
    if (!level) return;
    auto origin = lp->getPos();
    for (auto* a : level->getRuntimeActorList()) {
        if (!a || a == lp || !a->getStateVectorComponent() || !a->getAABBShapeComponent()) continue;
        if (!TargetUtil::isTargetValid(a, includeMobs, range)) continue;
        float distance = WorldUtil::distanceToEntity(origin, a);
        if (!std::isfinite(distance) || distance > range) continue;
        targets.push_back({a, distance});
    }
    if (targets.empty()) return;
    auto nearest = std::min_element(targets.begin(), targets.end(),
        [](const Candidate& a, const Candidate& b) { return a.distance < b.distance; });
    std::iter_swap(targets.begin(), nearest);
    updateAim(lp, targets.front().actor);

    using namespace std::chrono;
    auto now = duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
    if (!ready(now)) return;
    auto* gm = usePacket ? nullptr : lp->getgamemode();
    if (!usePacket && !gm) return;
    int restore = -1;
    bool started = false;
    for (const auto& entry : targets) {
        auto* target = entry.actor;
        if (hurttime) {
            auto* ht = target->getMobHurtTimeComponent();
            if (ht && ht->mHurtTime > 8) {
                if (mode == 0) break;
                continue;
            }
        }
        if (!started && switchMode != 0) {
            if (auto* bag = lp->getsupplies()) {
                int old = bag->mSelectedSlot;
                int best = getBestWeaponSlot(target);
                if (best != old && best >= 0 && best < 9) {
                    bag->mSelectedSlot = best;
                    if (switchMode == 2) {
                        restore = old;
                        InvUtil::sendMobEquipment(best);
                    }
                }
            }
        }
        started = true;
        for (int b = 0; b < hitBurst; ++b) {
            bool sent = false;
            if (usePacket) {
                for (int n = 0; n < packetAmount; ++n) {
                    if (!sendAttackPacket(target, lp)) break;
                    sent = true;
                }
            } else {
                gm->attack(target);
                sent = true;
            }
            if (!sent) break;
            lp->swing();
        }
        if (mode == 0) break;
    }
    if (restore >= 0) {
        if (auto* bag = lp->getsupplies()) bag->mSelectedSlot = restore;
        InvUtil::sendMobEquipment(restore);
    }
}
