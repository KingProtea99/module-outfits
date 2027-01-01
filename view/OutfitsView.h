#pragma once

#include "outfits/sim/OutfitSystem.h"

#include <string>

// Wardrobe screen values (assets/ui/wardrobe.ui). Fill every frame with fill(); when a row is pressed, ask the simulation to
// wear item `index` (or take it off when it is worn).
namespace outfits {

MEALKIT_STRUCT(RowVm) {
    MEALKIT_FIELD(std::string, title, {}, "Item");
    MEALKIT_FIELD(std::string, slot, {}, "Where it is worn");
    MEALKIT_FIELD(u32, index, 0, "Item number");
    MEALKIT_FIELD(bool, worn, false, "Worn now");
    MEALKIT_FIELD(bool, locked, false, "Not unlocked yet");
};

MEALKIT_VIEWMODEL(WardrobeVm) {
    MEALKIT_FIELD(bool, open, false, "The screen is shown");
    MEALKIT_LIST(RowVm, rows, kMaxItems, "Items");
};

// The strings file line of a key when there is one, otherwise the text itself. `strings` has has(key) and get(key).
template <class Strings>
inline std::string textOf(const Strings& strings, const std::string& key) {
    if (strings.has(key)) return std::string(strings.get(key));
    return key;
}

template <class Strings>
inline void fill(WardrobeVm& vm, const Wardrobe& wardrobe, const Files& files, const Strings& strings) {
    vm.rowsCount = 0;
    for (u32 i = 0; i < files.book.items; ++i) {
        RowVm& row = vm.rows[vm.rowsCount++];
        row.title = textOf(strings, files.titles[i]);
        row.slot = textOf(strings, files.slots[files.book.item[i].slot]);
        row.index = i;
        row.worn = wearing(wardrobe, files.book, i);
        row.locked = !available(wardrobe, files.book, i);
    }
}

} // namespace outfits
