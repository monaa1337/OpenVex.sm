#include "ActorUtils.h"

#include "../../SDK/GlobalInstance.h"
#include "../../SDK/World/Actor/Actor.h"
#include "../../SDK/World/Actor/LocalPlayer.h"
#include "../../SDK/World/Level/Level.h"

std::vector<Actor*> ActorUtils::getActorList(bool playerOnly) {
    LocalPlayer* player = GI::getLocalPlayer();
    if(!player || !player->level)
        return {};

    std::vector<Actor*> actors;
    for(Actor* actor : player->level->getRuntimeActorList()) {
        if(!actor)
            continue;
        if(playerOnly && !actor->isPlayer())
            continue;
        actors.push_back(actor);
    }
    return actors;
}
