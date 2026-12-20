#include "CriticalsOld.h"

#include "../../../../../../SDK/NetWork/MinecraftPacket.h"
#include "../../../../../../SDK/NetWork/PacketSender.h"
#include "../../../../../../SDK/NetWork/Packets/MovePlayerPacket.h"
#include "../../../../../../SDK/NetWork/Packets/PlayerAuthInputPacket.h"

CriticalsOld::CriticalsOld() : Module("CritsOld", "Each hit is a critical hit, use it in air", Category::COMBAT) {
	registerSetting(new EnumSetting("Mode", "Mode", { "MovePacket", "FakeFall", "Velocity", "SlowDown" }, &mode, 3));
	registerSetting(new SliderSetting<float>("val", "NULL", &val, 0.f, -20.2f, 20.f));
}


std::string CriticalsOld::getModeText() {
	switch (mode) {
	case 0: {
		return "MovePacket";
		break;
	}
	case 1: {
		return "FakeFall";
		break;
	}
	case 2: {
		return "Velocity";
		break;
	}
	case 3: {
		return "SlowDown";
		break;
	}
	}
	return "NULL";
}
void CriticalsOld::onNormalTick(LocalPlayer* localPlayer) {
	if (localPlayer == nullptr)
		return;

	auto* sender = Game.getPacketSender();
	if (sender == nullptr)
		return;

	Vec3 localPlayerPos = localPlayer->getPos();
	if (mode == 0) {
		tick = (tick + 1) % 3;
		if (tick != 0)
			return;

		std::shared_ptr<Packet> packet = MinecraftPacket::createPacket(PacketID::MovePlayer);
		auto* movePacket = reinterpret_cast<MovePlayerPacket*>(packet.get());
		movePacket->mOnGround = false;
		movePacket->mPos = { localPlayerPos.x, localPlayerPos.y + 0.0625f, localPlayerPos.z };
		sender->sendToServer(movePacket);

		std::shared_ptr<Packet> packet2 = MinecraftPacket::createPacket(PacketID::MovePlayer);
		auto* movePacket2 = reinterpret_cast<MovePlayerPacket*>(packet2.get());
		movePacket2->mOnGround = false;
		movePacket2->mPos = { localPlayerPos.x, localPlayerPos.y - 0.0625f, localPlayerPos.z };
		sender->sendToServer(movePacket2);
	}
	if (mode == 2) {
		auto* state = localPlayer->getStateVectorComponent();
		if (state != nullptr)
			state->mVelocity.y = -0.04f;
	}
	if (mode == 3) {
		std::shared_ptr<Packet> packet = MinecraftPacket::createPacket(PacketID::MovePlayer);
		auto* movePacket = reinterpret_cast<MovePlayerPacket*>(packet.get());
		movePacket->mOnGround = false;
		movePacket->mPos = { localPlayerPos.x, localPlayerPos.y + 1.5f, localPlayerPos.z };
		sender->sendToServer(movePacket);
		localPlayer->setPos(localPlayerPos.add2(0.f, val, 0.f));

		std::shared_ptr<Packet> packet2 = MinecraftPacket::createPacket(PacketID::MovePlayer);
		auto* movePacket2 = reinterpret_cast<MovePlayerPacket*>(packet2.get());
		movePacket2->mOnGround = false;
		movePacket2->mPos = { localPlayerPos.x, localPlayerPos.y - 1.2f, localPlayerPos.z };
		sender->sendToServer(movePacket2);
		localPlayer->setPos(localPlayerPos.add2(0.f, val, 0.f));
	}
}

void CriticalsOld::onSendPacket(Packet* packet) {
	LocalPlayer* player = Game.getLocalPlayer();
	if (player == nullptr)
		return;
	if (mode == 1) {
		if (packet->getId() == PacketID::PlayerAuthInput) {
			PlayerAuthInputPacket* authPacket = reinterpret_cast<PlayerAuthInputPacket*>(packet);
			static float offset = 0.f;

			authPacket->mPos.y -= offset;
			offset += 0.025f;
			if (offset >= 0.48f)
				offset = 0.f;
		}
	}
}

void CriticalsOld::onEnable() {
	tick = 0;
	if (Game.getLocalPlayer() != nullptr)
		Game.getLocalPlayer()->setPos((Game.getLocalPlayer()->getPos()).add2(0, 0.4f, 0));
}

void CriticalsOld::onDisable() {
	tick = 0;
}