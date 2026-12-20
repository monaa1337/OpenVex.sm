#define NOMINMAX
#include "StashTP.h"

#include <algorithm>
#include <cmath>
#include <limits>

StashTP::StashTP()
    : Module("StashTP", "Teleports to nearest selected stash block", Category::WORLD) {
    registerSetting(
        new SliderSetting<int>("Range", "Search range for stash blocks", &range, 50, 1, 100));
    registerSetting(new BoolSetting("Hopper", "Find Hoppers", &hopperSetting, false));
    registerSetting(new BoolSetting("Enchanting Table", "Find Enchanting Tables",
                                    &enchantingTableSetting, false));
    registerSetting(new BoolSetting("Chest", "Find Chests", &chestSetting, false));
    registerSetting(new BoolSetting("Bookshelf", "Find Bookshelves", &bookshelfSetting, false));
    registerSetting(
        new BoolSetting("Trapped Chest", "Find Trapped Chests", &trappedChestSetting, false));
    registerSetting(
        new BoolSetting("Ender Chest", "Find Ender Chests", &enderChestSetting, false));
    registerSetting(new BoolSetting("Anvil", "Find Anvils", &anvilSetting, false));
    registerSetting(new BoolSetting("Furnace", "Find Furnaces", &furnaceSetting, false));
}

void StashTP::onEnable() {
    tpdone = false;
    works = false;

    LocalPlayer* localPlayer = GI::getLocalPlayer();
    if(!localPlayer || !localPlayer->level)
        return;

    BlockSource* region = GI::getRegion();
    if(!region)
        return;

    if(auto ci = GI::getClientInstance(); ci && ci->minecraftSim) {
        ci->minecraftSim->setSimTimer(10700.f);
        ci->minecraftSim->setSimSpeed(10700.f / 20.f);
    }

    Vec3<float> playerPos = localPlayer->getPos();
    closestDistance = std::numeric_limits<float>::max();
    goal = Vec3<float>(0.f, 0.f, 0.f);

    int minX = std::max(static_cast<int>(playerPos.x) - range, 0);
    int maxX = static_cast<int>(playerPos.x) + range;
    int minZ = std::max(static_cast<int>(playerPos.z) - range, 0);
    int maxZ = static_cast<int>(playerPos.z) + range;
    int minY = 0;
    int maxY = 128;

    auto selected = [&](int blockId) -> bool {
        if(blockId == 145)
            return hopperSetting;
        if(blockId == 116)
            return enchantingTableSetting;
        if(blockId == 54)
            return chestSetting;
        if(blockId == 47)
            return bookshelfSetting;
        if(blockId == 146)
            return trappedChestSetting;
        if(blockId == 130)
            return enderChestSetting;
        if(blockId == 149)
            return anvilSetting;
        if(blockId == 117)
            return furnaceSetting;
        return false;
    };

    for(int x = minX; x <= maxX; ++x) {
        for(int y = minY; y <= maxY; ++y) {
            for(int z = minZ; z <= maxZ; ++z) {
                BlockPos pos(x, y, z);
                Block* block = region->getBlock(pos);
                if(!block || !block->blockLegacy)
                    continue;

                int blockId = block->blockLegacy->blockId;
                if(!selected(blockId))
                    continue;

                float dist = playerPos.dist(Vec3<float>(x + 0.5f, y + 1.f, z + 0.5f));
                if(dist < closestDistance) {
                    closestDistance = dist;
                    goal = Vec3<float>(x + 0.5f, y + 1.f, z + 0.5f);
                }
            }
        }
    }

    if(closestDistance < std::numeric_limits<float>::max()) {
        works = true;
        char buf[160];
        snprintf(buf, sizeof(buf), "[StashTP] Found block at X%d Y%d Z%d", static_cast<int>(goal.x),
                 static_cast<int>(goal.y - 1.f), static_cast<int>(goal.z));
        GI::DisplayClientMessage("%s%s", MCTF::AQUA, buf);
    } else {
        GI::DisplayClientMessage("%s[StashTP] No stash blocks found in range", MCTF::RED);
        this->setEnabled(false);
    }
}

void StashTP::onNormalTick(LocalPlayer* localPlayer) {
    if(!localPlayer || !works || tpdone)
        return;

    Vec3<float> currentPos = localPlayer->getPos();
    float distance = currentPos.dist(goal);

    float lerpFactor = 0.2f;
    if(distance <= 13.0f)
        lerpFactor = 0.55f;
    else if(distance <= 20.0f)
        lerpFactor = 0.45f;
    else if(distance <= 100.0f)
        lerpFactor = 0.10f;
    else
        lerpFactor = 0.075f;

    if(distance <= 0.25f) {
        localPlayer->teleport(goal);
        tpdone = true;
        this->setEnabled(false);
    } else {
        Vec3<float> newPos = currentPos.lerpTo(goal, lerpFactor);
        localPlayer->teleport(newPos);
    }
}

void StashTP::onDisable() {
    tpdone = true;
    works = false;
    if(auto ci = GI::getClientInstance(); ci && ci->minecraftSim) {
        ci->minecraftSim->setSimTimer(20.f);
        ci->minecraftSim->setSimSpeed(1.f);
    }
    GI::DisplayClientMessage("%s[StashTP] Disabled", MCTF::WHITE);
}