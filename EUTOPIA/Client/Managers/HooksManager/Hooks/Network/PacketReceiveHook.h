#pragma once
#include "../FuncHook.h"
#include <unordered_map>
#include <memory>

static inline void* NetworkIdentifier = nullptr;

class PacketReceiveHook {
private:
    static std::unordered_map<PacketID, std::unique_ptr<FuncHook>> mDetours;
    using packet_func_t = void*(__thiscall*)(void*, void*, void*, std::shared_ptr<Packet>);

    struct HookStorage {
        void* original = nullptr;
        std::string name;
    };
    static std::unordered_map<PacketID, std::unique_ptr<HookStorage>> mStorages;

public:
    static void* onPacketReceive(void* _this, void* networkIdentifier, void* netEventCallback, std::shared_ptr<Packet> packet);
    static void handlePacket(std::shared_ptr<Packet> packet);
    static void init();
    static void shutdown();

    static void* getOriginal(PacketID id) {
        auto it = mStorages.find(id);
        if(it != mStorages.end())
            return it->second->original;
        return nullptr;
    }
};
