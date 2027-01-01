#pragma once

#include "mealkit/core/Reflect.h"

// Outfits (docs/index.md): costumes by slot (hair, top, accessory...), colour variants, unlocks and saved looks. The list is the
// Book (from the .outfit files, not state). The state (Wardrobe) is integers only, so it hashes, snapshots and rolls back like
// any other field: one per player. Drawing what is worn is the game's job.
namespace outfits {

using mealkit::u32;
using mealkit::u64;
using mealkit::u8;

inline constexpr u32 kMaxItems = 64;
inline constexpr u32 kMaxSlots = 8;
inline constexpr u32 kLooks = 3;
inline constexpr u32 kNone = 0xFFFFFFFFu;

struct Item {
    u64 key = 0;     // of the name: finds it again in a save after the files changed
    u32 slot = 0;    // where it is worn
    u32 colors = 1;  // variants, from 1
    bool locked = false;
};

struct Book {
    Item item[kMaxItems];
    u32 items = 0;
    u32 slots = 0;
};

// What is worn: per slot an item number + 1 (0: nothing) and its colour
MEALKIT_STRUCT(Look) {
    MEALKIT_ARRAY(u32, kMaxSlots, item, "Item + 1 per slot");
    MEALKIT_ARRAY(u32, kMaxSlots, color, "Colour per slot");
};

MEALKIT_STRUCT(Wardrobe) {
    MEALKIT_FIELD(Look, worn, {}, "Worn");
    MEALKIT_ARRAY(Look, kLooks, look, "Saved looks");
    MEALKIT_FIELD(u64, unlocked, 0, "Unlocked, one bit per item");
};

MEALKIT_ENUM(Result, u8, Ok, Locked, Same, Unknown)

inline bool available(const Wardrobe& w, const Book& book, u32 i) { return i < book.items && (!book.item[i].locked || ((w.unlocked >> i) & 1u)); }

inline bool wearing(const Wardrobe& w, const Book& book, u32 i) { return i < book.items && w.worn.item[book.item[i].slot] == i + 1; }

// Puts it on, in place of what its slot had. The colour starts at the first.
inline Result wear(Wardrobe& w, const Book& book, u32 i) {
    if (i >= book.items) return Result::Unknown;
    if (!available(w, book, i)) return Result::Locked;
    const u32 slot = book.item[i].slot;
    if (w.worn.item[slot] == i + 1) return Result::Same;
    w.worn.item[slot] = i + 1;
    w.worn.color[slot] = 0;
    return Result::Ok;
}

inline bool takeOff(Wardrobe& w, const Book& book, u32 i) {
    if (!wearing(w, book, i)) return false;
    const u32 slot = book.item[i].slot;
    w.worn.item[slot] = 0;
    w.worn.color[slot] = 0;
    return true;
}

// Colour `color` of a worn item (from 0; past the last it starts again, so "next colour" is current + 1)
inline bool setColor(Wardrobe& w, const Book& book, u32 i, u32 color) {
    if (!wearing(w, book, i)) return false;
    const u32 slot = book.item[i].slot, value = color % book.item[i].colors;
    if (w.worn.color[slot] == value) return false;
    w.worn.color[slot] = value;
    return true;
}

inline bool unlock(Wardrobe& w, const Book& book, u32 i) {
    if (i >= book.items || available(w, book, i)) return false;
    w.unlocked |= u64{1} << i;
    return true;
}

inline bool saveLook(Wardrobe& w, u32 n) {
    if (n >= kLooks) return false;
    w.look[n] = w.worn;
    return true;
}

// Wears a saved look. False when nothing was saved there.
inline bool wearLook(Wardrobe& w, u32 n) {
    if (n >= kLooks) return false;
    bool any = false;
    for (u32 s = 0; s < kMaxSlots; ++s) any = any || w.look[n].item[s];
    if (any) w.worn = w.look[n];
    return any;
}

// ---------------------------------------------------------------- Keeping a wardrobe between matches

MEALKIT_STRUCT(Saved) {
    MEALKIT_ARRAY(u64, kMaxItems, unlocked, "Unlocked items");
    MEALKIT_ARRAY(u64, kMaxSlots, worn, "Worn items");
    MEALKIT_ARRAY(u32, kMaxSlots, color, "Their colours");
    MEALKIT_ARRAY(u64, kLooks * kMaxSlots, look, "Saved looks, slot by slot");
    MEALKIT_ARRAY(u32, kLooks * kMaxSlots, lookColor, "Their colours");
};

inline Saved save(const Wardrobe& w, const Book& book) {
    Saved out;
    const auto key = [&](u32 plus) -> u64 { return plus && plus <= book.items ? book.item[plus - 1].key : 0; };
    u32 n = 0;
    for (u32 i = 0; i < book.items; ++i)
        if ((w.unlocked >> i) & 1u) out.unlocked[n++] = book.item[i].key;
    for (u32 s = 0; s < kMaxSlots; ++s) {
        out.worn[s] = key(w.worn.item[s]);
        out.color[s] = w.worn.color[s];
        for (u32 l = 0; l < kLooks; ++l) {
            out.look[l * kMaxSlots + s] = key(w.look[l].item[s]);
            out.lookColor[l * kMaxSlots + s] = w.look[l].color[s];
        }
    }
    return out;
}

// Replaces the wardrobe. Items are found by name; a removed one is simply no longer there.
inline void load(Wardrobe& w, const Book& book, const Saved& saved) {
    w = {};
    const auto find = [&](u64 key) {
        for (u32 i = 0; key && i < book.items; ++i)
            if (book.item[i].key == key) return i;
        return kNone;
    };
    for (u32 n = 0; n < kMaxItems; ++n) {
        const u32 i = find(saved.unlocked[n]);
        if (i != kNone) w.unlocked |= u64{1} << i;
    }
    const auto put = [&](Look& look, u64 key, u32 color) {
        const u32 i = find(key);
        if (i == kNone || !available(w, book, i)) return;
        look.item[book.item[i].slot] = i + 1;
        look.color[book.item[i].slot] = color % book.item[i].colors;
    };
    for (u32 s = 0; s < kMaxSlots; ++s) {
        put(w.worn, saved.worn[s], saved.color[s]);
        for (u32 l = 0; l < kLooks; ++l) put(w.look[l], saved.look[l * kMaxSlots + s], saved.lookColor[l * kMaxSlots + s]);
    }
}

} // namespace outfits
