// Dressing a character: pieces by slot, colours, an unlock and saved looks.
#include "outfits/sim/Outfits.h"

#include "mealkit/editor/ModuleDemo.h"

namespace {

using mealkit::u32;
using namespace outfits;

enum Piece : u32 { kUniform, kHoodie, kRibbon, kEars, kGlasses, kPieces };
constexpr const char* kTitles[kPieces] = {"School uniform", "Hoodie", "Ribbon", "Cat ears", "Round glasses"};
constexpr ImU32 kColors[] = {IM_COL32(72, 96, 170, 255), IM_COL32(220, 96, 130, 255), IM_COL32(90, 170, 120, 255), IM_COL32(230, 170, 70, 255)};

Book demoBook() {
    Book book;
    book.slots = 3;
    book.items = kPieces;
    book.item[kUniform] = {1, 0, 4, false};
    book.item[kHoodie] = {2, 0, 4, false};
    book.item[kRibbon] = {3, 1, 4, false};
    book.item[kEars] = {4, 1, 1, true};
    book.item[kGlasses] = {5, 2, 1, false};
    return book;
}

} // namespace

MEALKIT_MODULE_DEMO(outfits_demo, "outfits", "Dress a character, change colours and save a look") {
    static mealkit::editor::ModuleDemo demo;
    static Book book = demoBook();
    static Wardrobe w;

    demo.begin(window, "Costumes by slot, with colours, unlocks and saved looks. The list is text files; what is worn is game state.");
    if (demo.restarted()) {
        w = {};
        wear(w, book, kUniform);
    }

    demo.beginMain();
    demo.section("Character");
    const auto c = demo.canvas("##mirror", 0.0f, ImGui::GetFontSize() * 17.0f);
    const float x = c.size.x * 0.5f, h = c.size.y;
    const u32 body = w.worn.item[0], hair = w.worn.item[1], face = w.worn.item[2];
    const ImU32 cloth = body ? kColors[(w.worn.color[0] + (body - 1 == kHoodie ? 1 : 0)) % 4] : IM_COL32(200, 200, 205, 255);
    c.draw->AddRectFilled(c(x - 34, h * 0.50f), c(x + 34, h * 0.78f), cloth, 14.0f);
    if (body == kHoodie + 1) c.draw->AddRectFilled(c(x - 20, h * 0.66f), c(x + 20, h * 0.72f), IM_COL32(0, 0, 0, 60), 6.0f);
    if (body == kUniform + 1) c.draw->AddTriangleFilled(c(x - 14, h * 0.50f), c(x + 14, h * 0.50f), c(x, h * 0.60f), IM_COL32(245, 245, 250, 255));
    c.draw->AddRectFilled(c(x - 20, h * 0.78f), c(x - 6, h * 0.94f), IM_COL32(70, 70, 90, 255), 5.0f);
    c.draw->AddRectFilled(c(x + 6, h * 0.78f), c(x + 20, h * 0.94f), IM_COL32(70, 70, 90, 255), 5.0f);
    c.draw->AddCircleFilled(c(x, h * 0.32f), 44.0f, IM_COL32(120, 78, 60, 255));
    c.draw->AddCircleFilled(c(x, h * 0.35f), 36.0f, IM_COL32(248, 218, 194, 255));
    c.draw->AddCircleFilled(c(x - 13, h * 0.35f), 5.0f, IM_COL32(60, 44, 80, 255));
    c.draw->AddCircleFilled(c(x + 13, h * 0.35f), 5.0f, IM_COL32(60, 44, 80, 255));
    if (face) {
        c.draw->AddCircle(c(x - 13, h * 0.35f), 11.0f, IM_COL32(40, 40, 50, 255), 0, 2.0f);
        c.draw->AddCircle(c(x + 13, h * 0.35f), 11.0f, IM_COL32(40, 40, 50, 255), 0, 2.0f);
    }
    if (hair == kRibbon + 1) {
        const ImU32 color = kColors[(w.worn.color[1] + 1) % 4];
        c.draw->AddTriangleFilled(c(x + 26, h * 0.20f), c(x + 58, h * 0.13f), c(x + 52, h * 0.28f), color);
        c.draw->AddTriangleFilled(c(x + 26, h * 0.20f), c(x + 12, h * 0.08f), c(x + 38, h * 0.08f), color);
    }
    if (hair == kEars + 1)
        for (const float side : {-1.0f, 1.0f})
            c.draw->AddTriangleFilled(c(x + side * 40, h * 0.24f), c(x + side * 32, h * 0.04f), c(x + side * 8, h * 0.16f), IM_COL32(150, 100, 80, 255));
    demo.endCanvas(c);
    demo.endMain();

    demo.beginSide();
    demo.section("Wardrobe");
    for (u32 i = 0; i < book.items; ++i) {
        char words[64];
        std::snprintf(words, sizeof(words), "%s%s###item%u", kTitles[i], wearing(w, book, i) ? "  (worn)" : !available(w, book, i) ? "  (locked)" : "", i);
        if (demo.button(words, -FLT_MIN)) {
            if (takeOff(w, book, i)) demo.event("took off %s", kTitles[i]);
            else if (wear(w, book, i) == Result::Ok) demo.event("put on %s", kTitles[i]);
            else demo.event("%s is locked", kTitles[i]);
        }
    }
    demo.section("Do something");
    if (demo.button("Next colour", -FLT_MIN) && w.worn.item[0] && setColor(w, book, w.worn.item[0] - 1, w.worn.color[0] + 1)) demo.event("new colour");
    if (demo.button("Unlock the cat ears", -FLT_MIN) && unlock(w, book, kEars)) demo.event("unlocked the cat ears");
    if (demo.button("Save this look", -FLT_MIN) && saveLook(w, 0)) demo.event("look saved");
    if (demo.button("Wear the saved look", -FLT_MIN) && wearLook(w, 0)) demo.event("saved look on");
    demo.endSide();

    demo.lookFor({{"Put on the Hoodie", "It takes the uniform's place: one piece per slot."}, {"Save, change, wear the saved look", "The whole outfit comes back."}});
    demo.events();
    demo.code("outfits::wear(slot.wardrobe, book, command.item); // from the player's confirmed command");
}
