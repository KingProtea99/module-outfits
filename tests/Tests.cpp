// Outfits module tests: rules, loading and its problems, the registered system, the screen's values, the example.
#include "outfits/sim/OutfitSystem.h"
#include "outfits/view/OutfitsView.h"

#include "mealkit/core/Composition.h"
#include "mealkit/core/Hash.h"
#include "mealkit/platform/Paths.h"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <type_traits>

static int g_failed = 0;
#define CHECK(x)                                                                                                       \
    do {                                                                                                               \
        if (!(x)) {                                                                                                    \
            std::printf("%s(%d): FAIL %s\n", __FILE__, __LINE__, #x);                                                  \
            ++g_failed;                                                                                                \
        }                                                                                                              \
    } while (0)

using namespace outfits;
namespace sys = mealkit::systems;

static_assert(std::is_trivially_copyable_v<Wardrobe> && !mealkit::reflect::hasStringField<Wardrobe>());

struct NoStrings {
    bool has(const std::string&) const { return false; }
    std::string get(const std::string&) const { return {}; }
};

static std::string slurp(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::stringstream text;
    text << in.rdbuf();
    return text.str();
}

static void all() {
    Files files;
    sys::FileNames names;
    std::vector<std::string> errors;
    const char* bad = "@format outfit 1\noutfit a\n  colors 9\n  slot x\noutfit b\n";
    CHECK(!read(files, {{"outfit/bad.outfit", bad}}, names, errors) && files.book.items == 0 && errors.size() == 2);
    errors.clear();
    CHECK(read(files, {{"outfit/s.outfit", slurp(std::string(OUTFITS_MODULE_DIR) + "/docs/examples/school.outfit")}}, names, errors));
    CHECK(files.book.items == 5 && files.book.slots == 3 && files.find("ribbon") == 2);
    const Book& book = files.book;
    Wardrobe w;
    CHECK(wear(w, book, 0) == Result::Ok && wear(w, book, 0) == Result::Same && wear(w, book, 1) == Result::Ok && !wearing(w, book, 0));
    CHECK(wear(w, book, 3) == Result::Locked && wear(w, book, 99) == Result::Unknown && unlock(w, book, 3) && !unlock(w, book, 3) && wear(w, book, 3) == Result::Ok);
    CHECK(setColor(w, book, 1, 5) && w.worn.color[0] == 1 && !setColor(w, book, 0, 1));
    CHECK(!wearLook(w, 0) && saveLook(w, 0) && takeOff(w, book, 3) && !takeOff(w, book, 3) && wearLook(w, 0) && wearing(w, book, 3) && !saveLook(w, kLooks));
    Wardrobe back;
    load(back, book, save(w, book));
    CHECK(mealkit::reflect::hashOf(back) == mealkit::reflect::hashOf(w));
    WardrobeVm vm;
    fill(vm, w, files, NoStrings{});
    CHECK(vm.rowsCount == 5 && vm.rows[1].worn && !vm.rows[0].worn && !vm.rows[3].locked && vm.rows[2].slot == "hair");

    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / "mealkit_outfits_tests";
    fs::remove_all(dir);
    fs::create_directories(dir / "assets/outfit");
    std::ofstream(dir / "assets/outfit/a.outfit", std::ios::binary) << "@format outfit 1\noutfit cap\n  slot hair\n  colors 2\noutfit crown\n  slot hair\n  locked yes\n";
    const std::string before = mealkit::projectRoot();
    mealkit::setProjectRoot(dir.string());
    sys::Composition composition;
    errors.clear();
    CHECK(sys::parseComposition("@format compose 1\nkind Match\n  use outfits\norder\n  outfits\n", "game.compose", composition, errors));
    sys::Runner runner;
    sys::ComponentStore parts;
    CHECK(runner.setup(composition, {}, parts, errors));
    const auto act = [&](const char* action, float amount, const char* with) { return runner.actMatch(parts, "outfits", action, amount, 1, with); };
    runner.clearEvents();
    CHECK(act("wear", 1, "cap") && !act("wear", 1, "cap") && !act("wear", 1, "crown") && act("color", 2, "cap") && act("keep", 1, nullptr));
    CHECK(act("unlock", 1, "crown") && act("wear", 1, "crown") && act("dress", 1, nullptr) && !act("dress", 2, nullptr) && !act("keep", 9, nullptr));
    const Outfits* o = outfitsOf(parts);
    CHECK(o && o->wardrobe.worn.item[0] == 1 && o->wardrobe.worn.color[0] == 1 && runner.events().size() == 4);
    CHECK(act("remove", 1, "cap") && !act("remove", 1, "cap"));
    mealkit::setProjectRoot(before);
    fs::remove_all(dir);
}

int main() {
    all();
    if (g_failed) {
        std::printf("%d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("outfits tests passed\n");
    return 0;
}
