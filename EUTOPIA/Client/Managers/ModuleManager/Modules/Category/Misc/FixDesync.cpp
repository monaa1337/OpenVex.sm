#include "FixDesync.h"

#include <algorithm>
#include <cctype>
#include <memory>
#include <string>

#include "../../../../../../SDK/GlobalInstance.h"
#include "../../../../../../SDK/NetWork/Packets/CommandRequestPacket.h"
#include "../../../../../../SDK/NetWork/Packets/TextPacket.h"

FixDesync::FixDesync()
    : Module("FixDesync", "Lobbies and rejoins your SM to fix desync", Category::MISC) {

    registerSetting(new BoolSetting("Auto SM", "Automatically find and join current SM",
                                    &autoSm, true));
    registerSetting(new SliderSetting<int>(
        "Delay", "Use this if you have ping or module doesnt send you to lobby", &delay, 1, -20,
        20));

    registerSetting(
        new SliderSetting<int>("SM First", "First part of SM number (1-12)", &smFirst, 0, 0, 12));

    registerSetting(
        new SliderSetting<int>("SM Second", "Second part of SM number (1-9)", &smSecond, 0, 0, 9));
}

std::string FixDesync::buildSMName() const {
    if(autoSm && !autoSmName.empty()) {
        return autoSmName;
    }

    if(smFirst == 0)
        return "sm" + std::to_string(smSecond);

    return "sm" + std::to_string(smFirst) + std::to_string(smSecond);
}

void FixDesync::sendCommand(const std::string& cmd) {
    auto client = GI::getClientInstance();
    if(!client || !client->packetSender)
        return;

    std::shared_ptr<Packet> packet = MinecraftPacket::createPacket(PacketID::CommandRequest);
    if(!packet)
        return;

    auto* pkt = reinterpret_cast<CommandRequestPacket*>(packet.get());
    pkt->mCommand = cmd;
    pkt->mInternalSource = false;
    pkt->mOrigin.mType = CommandOriginType::Player;
    pkt->mOrigin.mPlayerId = 0;
    pkt->mOrigin.mRequestId = "0";
    pkt->mOrigin.mUuid = mce::UUID();

    client->packetSender->sendToServer(packet.get());
}

void FixDesync::onEnable() {
    phaseTimer = 0;
    hasRun = false;

    if(autoSm) {
        phase = 1;
        autoSmName.clear();
        sendCommand("/server");
    } else {
        phase = 2;
    }
}

void FixDesync::onDisable() {
    phase = 0;
    phaseTimer = 0;
}

void FixDesync::onReceivePacket(Packet* packet, bool* cancel) {
    (void)cancel;

    if(!isEnabled() || packet == nullptr)
        return;

    if(phase != 1 || packet->getId() != PacketID::Text)
        return;

    auto* textPacket = reinterpret_cast<TextPacket*>(packet);
    if(!textPacket)
        return;

    std::string lowerMsg = textPacket->mMessage;
    for(char& c : lowerMsg) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }

    size_t pos = lowerMsg.find("sm");
    while(pos != std::string::npos) {
        size_t endPos = pos + 2;
        bool hasDigits = false;

        while(endPos < lowerMsg.length() &&
              std::isdigit(static_cast<unsigned char>(lowerMsg[endPos]))) {
            hasDigits = true;
            endPos++;
        }

        if(hasDigits) {
            autoSmName = lowerMsg.substr(pos, endPos - pos);

            phase = 2;
            phaseTimer = 0;
            break;
        }

        pos = lowerMsg.find("sm", pos + 2);
    }
}

void FixDesync::onNormalTick(LocalPlayer* localPlayer) {
    (void)localPlayer;

    if(phase == 0)
        return;

    const int serverWait = SERVER_WAIT + delay;
    const int serverLobbyDelay = SERVER_LOBBY_DELAY + delay;
    const int lobbyWait = LOBBY_WAIT + delay;
    const int transferWait = TRANSFER_WAIT + delay;

    phaseTimer++;

    if(phase == 1 && phaseTimer >= serverWait) {
        phase = 2;
        phaseTimer = 0;
    }

    if(phase == 2 && phaseTimer >= serverLobbyDelay) {
        sendCommand("/lobby");
        phase = 3;
        phaseTimer = 0;
    }

    if(phase == 3 && phaseTimer >= lobbyWait) {
        sendCommand("/transfer " + buildSMName());
        phase = 4;
        phaseTimer = 0;
    }

    if(phase == 4 && phaseTimer >= transferWait) {
        phase = 0;
        setEnabled(false);
    }
}

std::string FixDesync::getModeText() {
    const int serverWait = SERVER_WAIT + delay;
    const int serverLobbyDelay = SERVER_LOBBY_DELAY + delay;
    const int lobbyWait = LOBBY_WAIT + delay;

    if(phase == 1)
        return "Server " + std::to_string(std::max(0, serverWait - phaseTimer)) + "t";
    if(phase == 2)
        return "LobbyCmd " + std::to_string(std::max(0, serverLobbyDelay - phaseTimer)) + "t";
    if(phase == 3)
        return "Lobby " + std::to_string(std::max(0, lobbyWait - phaseTimer)) + "t";
    if(phase == 4)
        return "Joining " + buildSMName();
    return "";
}
