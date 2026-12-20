#include "PacketReceiveHook.h"
#include "../../../../../SDK/NetWork/Packets/NetworkStackLatencyPacket.h"

std::unordered_map<PacketID, std::unique_ptr<FuncHook>> PacketReceiveHook::mDetours;
std::unordered_map<PacketID, std::unique_ptr<PacketReceiveHook::HookStorage>> PacketReceiveHook::mStorages;

void* PacketReceiveHook::onPacketReceive(void* _this, void* networkIdentifier, void* netEventCallback, std::shared_ptr<Packet> packet) {
    if(packet == nullptr)
        return nullptr;

    PacketID id = packet->getId();
    void* ofunc = getOriginal(id);

    if(ofunc == nullptr) {
        for(auto& [k, v] : mStorages) {
            if(v && v->original) { ofunc = v->original; break; }
        }
    }

    if(ofunc == nullptr)
        return nullptr;

    NetworkIdentifier = networkIdentifier;

    bool cancel = false;
    ModuleManager::onReceivePacket(packet.get(), &cancel);

    auto func = reinterpret_cast<packet_func_t>(ofunc);
    return func(_this, networkIdentifier, netEventCallback, packet);
}

void PacketReceiveHook::handlePacket(std::shared_ptr<Packet> packet) {
    if (!NetworkIdentifier || !packet) return;
    
    auto ci = GI::getClientInstance();
    if (!ci || !ci->getminecraftSim() || !ci->getminecraftSim()->getGameSession()) {
        return;
    }
    
    onPacketReceive(packet->getpacketHandler(), NetworkIdentifier, 
                ci->getminecraftSim()->getGameSession()->EventCallback(), packet);
}

void PacketReceiveHook::init() {
    static bool called = false;
    if (called) return;
    called = true;
    
    uint64_t start = TimerUtil::getCurrentMs();
    
    std::vector<PacketID> packetsToHook = {
        PacketID::SetActorMotion,
        PacketID::Text,
        PacketID::AddActor,
        PacketID::AddPlayer,
        PacketID::RemoveActor,
        PacketID::MoveActorAbsolute,
        PacketID::MovePlayer,
        PacketID::MoveActorDelta,
        PacketID::SetActorData,
        PacketID::Animate,
        PacketID::ActorEvent,
        PacketID::MobEffect,
        PacketID::UpdateAttributes,
        PacketID::MobEquipment,
        PacketID::MobArmorEquipment,
        PacketID::SetHealth,
        PacketID::HurtArmor,
        PacketID::LevelChunk,
        PacketID::SubChunk,
        PacketID::AddItemActor,
        PacketID::TakeItemActor,
        PacketID::SpawnExperienceOrb,
        PacketID::SetActorLink,
    };
    
    int hookedCount = 0;
    
    for (auto id : packetsToHook) {
        try {
            auto packet = MinecraftPacket::createPacket(id);
            if (!packet) continue;
            
            auto packetFunc = packet->packetHandler->getPacketHandler();
            if (!packetFunc) continue;

            auto storage = std::make_unique<HookStorage>();
            void* origPtr = &storage->original;

            storage->name = "PacketHook_" + std::to_string(static_cast<int>(id));

            auto hook = std::make_unique<FuncHook>();
            hook->name = storage->name.c_str();
            hook->address = packetFunc;
            hook->OriginFunc = origPtr;
            hook->func = (void*)&PacketReceiveHook::onPacketReceive;
            hook->onHookRequest();
            
            if (hook->enableHook()) {
                mStorages[id] = std::move(storage);
                mDetours[id] = std::move(hook);
                hookedCount++;
            }
        } catch (...) {
        }
    }
    
    uint64_t timeTaken = TimerUtil::getCurrentMs() - start;
    logF("Hooked %d packet types in %lldms", hookedCount, timeTaken);
}

void PacketReceiveHook::shutdown() {
    mDetours.clear();
    mStorages.clear();
}
