#pragma once
#include "../FuncHook.h"

int lastSlot = 0;

class SendPacketHook : public FuncHook {
private:
	using func_t = void(__thiscall*)(PacketSender*, Packet*);
	static inline func_t oFunc;

	static void SendPacketCallback(PacketSender* _this, Packet* packet) {
		if (!packet) {
			oFunc(_this, packet);
			return;
		}

		static NoPacket* noPacketMod = ModuleManager::getModule<NoPacket>();
		static AntiHit* antiHit = ModuleManager::getModule<AntiHit>();

		if (noPacketMod && noPacketMod->isEnabled() && GI::getLocalPlayer() != nullptr)
			return;

		if (packet->getId() == PacketID::PlayerAuthInput) {
			if (antiHit && antiHit->isEnabled() && GI::getLocalPlayer() != nullptr)
				return;
			if (AntiHit::isTeleporting)
				return;
		}

		ModuleManager::onSendPacket(packet);

		oFunc(_this, packet);
	}
public:
	SendPacketHook() {
		OriginFunc = (void*)&oFunc;
		func = (void*)&SendPacketCallback;
	}
};