#include "ItemUtils.h"

int ItemUtils::getItemValue(ItemStack* item) {
    if(!item || !item->mItem)
        return -1;

    int value = 0;
    auto type = item->getItem()->getItemType();

    switch(type) {
        case SItemType::Helmet:
        case SItemType::Chestplate:
        case SItemType::Leggings:
        case SItemType::Boots:
            if(item->getItem()->getItemTier() < 4)
                break;
            value = item->getEnchantValue(Enchant::PROTECTION) +
                    item->getEnchantValue(Enchant::FIRE_PROTECTION);
            value += item->getItem()->getArmorTier();
            break;

        case SItemType::Sword:
            value = item->getEnchantValue(Enchant::SHARPNESS) + item->getItem()->getItemTier();
            break;

        case SItemType::Pickaxe:
        case SItemType::Axe:
        case SItemType::Shovel:
            value = item->getEnchantValue(Enchant::EFFICIENCY) + item->getItem()->getItemTier();
            break;

        default:
            break;
    }

    return value;
}
