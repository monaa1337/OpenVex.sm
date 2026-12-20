#pragma once

#include <vector>

class Actor;

class ActorUtils {
   public:
    static std::vector<Actor*> getActorList(bool playerOnly);
};
