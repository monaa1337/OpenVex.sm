#include "Spammer.h"
#include <../SDK/NetWork/Packets/TextPacket.h>
int length = 8;
Spammer::Spammer() : Module("Spammer", "Spams a message in a specified delay", Category::MISC) {
    registerSetting(
        new SliderSetting<int>("Delay", "Delay in seconds between messages", &delay, 1, 1, 20));
    registerSetting(
        new SliderSetting<int>("Length", "Random string length for bypass", &length, 1, 1, 20));
    registerSetting(new EnumSetting("Mode", "Spamming mode", {"Normal", "Bypass"}, &mode, 0));
}

Spammer::~Spammer() {}

std::string Spammer::getModeText() {
    if(mode == 1)
        return "Bypass";
    else
        return "Normal";
}

static inline std::string randomString(const int size) {
    std::string str("0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz");
    std::random_device rd;
    std::mt19937 generator(rd());
    std::shuffle(str.begin(), str.end(), generator);
    return str.substr(0, size);
}

void sendMessage(std::string str) {
    std::shared_ptr<Packet> packet = MinecraftPacket::createPacket(PacketID::Text);
    auto* pkt = reinterpret_cast<TextPacket*>(packet.get());

    pkt->mType = TextPacketType::Chat;
    pkt->mMessage = str;
    pkt->mPlatformId = "";
    pkt->mLocalize = false;
    pkt->mXuid = "";
    pkt->mAuthor = "";

    auto client = GI::getClientInstance();
    if(!client || !client->packetSender)
        return;

    client->packetSender->sendToServer(pkt);
}

void Spammer::onNormalTick(LocalPlayer* gm) {
    static int changer = 0;
    static const std::vector<std::string> messages = {
        "Vex.sm activated! Try harder, loser!",
        "You call that skill? Vex.sm is laughing!",
        "Vex.sm past you like you don't exist!",
        "Oh, did I just VEX over your tiny ego?",
        "Vex.sm mode ON! Say goodbye to your pride!",
        "Vex.sm: The reason you're losing!",
        "Step aside, weakling. Vex.sm coming through!",
        "Vex.sm is for winners, not crybabies!",
        "Get Vex'd or get wrecked!",
        "Vex.sm so fast, you're basically AFK!",
        "Vex.sm: Turning noobs into salt mines!",
        "Vex.sm circles around your so-called skills!",
        "Is that all you've got? Vex.sm thinks you're pathetic!",
        "Vex.sm up, or quit the game already!",
        "Vex.sm through your ego like it was never there!"};

    if(TimerUtil::hasTimeElapsed((float)delay * 1000)) {
        std::string spamMessage =
            mode == 1 ? (messages[changer] + " | " + randomString(length)) : messages[changer];
        sendMessage(spamMessage);
        changer = (changer + 1) % messages.size();
    }
}
