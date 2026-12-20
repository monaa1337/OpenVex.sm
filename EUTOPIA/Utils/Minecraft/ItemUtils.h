#pragma once
#include "../../SDK/GlobalInstance.h"
#include "../../SDK/World/Item/Item.h"
#include "../../SDK/World/Item/ItemStack.h"

class ItemUtils {
   public:
    static int getItemValue(ItemStack* item);
};
