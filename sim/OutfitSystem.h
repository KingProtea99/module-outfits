#pragma once

#include "outfits/sim/Outfits.h"

#include "mealkit/core/Composition.h"

#include <string>
#include <string_view>
#include <vector>

// The registered system (sim/OutfitSystem.cpp, docs/index.md "Designer surface"): its items are the project's assets/outfit/*.outfit files
namespace outfits {

// What the files hold. View code reads it with runner.fileData<outfits::Files>("outfits")
struct Files {
    Book book;
    u32 numbering = 0;               // changes when items are numbered differently
    std::vector<std::string> names;
    std::vector<std::string> titles; // per item: a strings key or the text
    std::vector<std::string> slots;  // slot names, in the order first seen

    u32 find(std::string_view name) const {
        for (u32 i = 0; i < names.size(); ++i)
            if (names[i] == name) return i;
        return kNone;
    }
};

// Reads .outfit texts. Also usable without composition.
bool read(Files& out, const std::vector<mealkit::systems::SourceFile>& files, mealkit::systems::FileNames& names, std::vector<std::string>& errors);

// State of the registered system
MEALKIT_STRUCT(Outfits) {
    MEALKIT_FIELD(Wardrobe, wardrobe, {}, "Wardrobe");
    MEALKIT_FIELD(u32, files, 0, "Which outfit files the numbers belong to");
};

inline const Outfits* outfitsOf(const mealkit::systems::ComponentStore& parts, const char* kind = mealkit::systems::kMatchKind, u32 slot = 0) {
    return parts.find<Outfits>(kind, slot, "outfits");
}

} // namespace outfits
