// Registers outfits for module composition (docs/index.md "Designer surface")
#include "outfits/sim/OutfitSystem.h"

#include "mealkit/core/Hash.h"
#include "mealkit/core/SystemRegistry.h"
#include "mealkit/core/TextFormat.h"

namespace outfits {

using mealkit::f32;
using mealkit::systems::Context;
using mealkit::systems::FileNames;
using mealkit::systems::kNoObject;
using mealkit::systems::SourceFile;

namespace {

inline constexpr mealkit::text::Format kFormat{"outfit", 1};

enum Event : u32 { kWorn, kRemoved, kUnlocked, kRefused };
enum Action : u32 { kWear, kRemove, kColor, kUnlock, kKeep, kDress };

} // namespace

bool read(Files& out, const std::vector<SourceFile>& files, FileNames& names, std::vector<std::string>& errors) {
    const size_t before = errors.size();
    out = {};
    for (const SourceFile& f : files) {
        std::vector<mealkit::text::Block> blocks;
        mealkit::text::readBlocks(f.text, kFormat, f.asset, "outfit", blocks, errors);
        for (const mealkit::text::Block& b : blocks) {
            const std::string where = f.asset + "(" + std::to_string(b.line) + "): ";
            if (out.find(b.name) != kNone) {
                errors.push_back(where + "another file has an outfit '" + b.name + "' too");
                continue;
            }
            if (out.book.items >= kMaxItems) {
                errors.push_back(where + "more than " + std::to_string(kMaxItems) + " outfits");
                continue;
            }
            Item item;
            item.key = mealkit::fnv1a(b.name.c_str());
            std::string title = b.name, slot;
            for (const auto& [key, value] : b.fields) {
                if (key == "title") title = value;
                else if (key == "slot") slot = value;
                else if (key == "locked" && (value == "yes" || value == "no")) item.locked = value == "yes";
                else if (key == "colors" && value.size() == 1 && value[0] >= '1' && value[0] <= '8') item.colors = static_cast<u32>(value[0] - '0');
                else errors.push_back(where + "can't read '" + key + " " + value + "'");
            }
            if (slot.empty()) {
                errors.push_back(where + "'" + b.name + "' needs a slot");
                continue;
            }
            u32 s = 0;
            while (s < out.slots.size() && out.slots[s] != slot) ++s;
            if (s == out.slots.size()) {
                if (s >= kMaxSlots) {
                    errors.push_back(where + "more than " + std::to_string(kMaxSlots) + " slots");
                    continue;
                }
                out.slots.push_back(slot);
            }
            item.slot = s;
            out.book.item[out.book.items++] = item;
            out.names.push_back(b.name);
            out.titles.push_back(title);
        }
    }
    out.book.slots = static_cast<u32>(out.slots.size());
    if (errors.size() != before) out = {};
    mealkit::Hasher h;
    for (const std::string& n : out.names) h.bytes(n.data(), n.size() + 1);
    for (u32 i = 0; i < out.book.items; ++i) h.bytes(&out.book.item[i].slot, sizeof(u32));
    out.numbering = static_cast<u32>(h.value ^ (h.value >> 32));
    names.with = out.names;
    names.events = out.names;
    return errors.size() == before;
}

namespace {

void attach(Context& c, Outfits& o, u32) {
    o = {};
    o.files = c.dataAs<Files>().numbering;
}

// Context::name: the item (wear, remove, color, unlock). keep and dress: the amount is the look, from 1.
bool act(Context& c, Outfits& o, u32 slot, u32 action, f32 amount) {
    const Files& files = c.dataAs<Files>();
    if (o.files != files.numbering) attach(c, o, slot);
    if (action == kKeep || action == kDress) {
        if (!(amount >= 1.0f && amount <= static_cast<f32>(kLooks))) return false;
        const u32 n = static_cast<u32>(amount) - 1;
        return action == kKeep ? saveLook(o.wardrobe, n) : wearLook(o.wardrobe, n);
    }
    const u32 i = c.name ? files.find(c.name) : kNone;
    if (i == kNone) return false;
    const auto tell = [&](u32 event) { c.emit(event, slot, kNoObject, 1.0f, files.names[i].c_str()); };
    switch (action) {
    case kWear: {
        const Result r = wear(o.wardrobe, files.book, i);
        if (r == Result::Same) return false;
        tell(r == Result::Ok ? kWorn : kRefused);
        return r == Result::Ok;
    }
    case kRemove:
        if (!takeOff(o.wardrobe, files.book, i)) return false;
        tell(kRemoved);
        return true;
    case kColor: return amount >= 1.0f && amount < 100.0f && setColor(o.wardrobe, files.book, i, static_cast<u32>(amount) - 1); // const-ok: above any colour
    case kUnlock:
        if (!unlock(o.wardrobe, files.book, i)) return false;
        tell(kUnlocked);
        return true;
    default: return false;
    }
}

} // namespace

MEALKIT_SYSTEM(outfits, "outfits") {
    system.component<Outfits>();
    system.files<Files, &read>("outfit", ".outfit");
    system.events = {"worn", "removed", "unlocked", "refused"};
    system.actions = {"wear", "remove", "color", "unlock", "keep", "dress"};
    system.named = {"wear", "remove", "color", "unlock"};
    system.onInit<Outfits, &attach>();
    system.onAct<Outfits, &act>();
}

} // namespace outfits
