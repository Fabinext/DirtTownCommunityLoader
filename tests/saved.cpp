// "In this save": the list of the player's machines and what Delete does, on a site made by hand in the layout of
// public 8bc760ee0dcf ({data, count, capacity} lists, a libstdc++ set, records of 0x3E8 bytes with texts in them).
#include "../src/kit_bring.cpp"
#include <cstdlib>
#include <map>

static bool g_host = true;
namespace cfg { bool ModderMode() { return false; } }
namespace ml { int PosSlot() { return 30; } bool SiteCountList() { return true; } void Toast(const char*) {} }
namespace net {
int Simulator(uintptr_t, uint64_t) { return 0; }
bool SimulatedHere(uintptr_t, uint64_t) { return true; }
uint32_t SpawnBesideRva() { return 0; }
bool Online(uintptr_t) { return false; }
bool IsHost(uintptr_t) { return g_host; }
}
using namespace kbr;
using kit::bring::Saved;
#define CHECK(x) do { if (!(x)) { printf("saved: line %d failed: %s\n", __LINE__, #x); exit(1); } } while (0)

namespace {
// ---- texts and records as the game has them: a short text lies in the object itself
struct Text { char* p; uint64_t n; char buf[16]; };
int g_texts = 0, g_records = 0;
void Make(Text* t, const char* s, size_t n) {
    t->n = n; t->p = n < 16 ? t->buf : (char*)malloc(n + 1);
    memcpy(t->p, s, n); t->p[n] = 0; g_texts++;
}
void Drop(Text* t) {
    CHECK(t->n < 16 ? t->p == t->buf : t->p != t->buf);    // a memmove would have left it pointing elsewhere
    CHECK(strlen(t->p) == t->n);
    if (t->p != t->buf) free(t->p);
    memset(t, 0xDD, sizeof *t); g_texts--;
}
const int kTexts[] = { 0x00, 0x20, 0x40, 0x60, 0x80 };
void DropFake(uintptr_t r) { CHECK(*(uint8_t*)(r + 0x3E7) == 0x55); for (int o : kTexts) Drop((Text*)(r + o)); memset((void*)r, 0xDD, kRecord); g_records--; }
void CopyFake(uintptr_t to, uintptr_t from) {
    CHECK(*(uint8_t*)(to + 0x3E7) == 0xDD && *(uint8_t*)(from + 0x3E7) == 0x55);   // onto a dropped one, from a whole one
    memcpy((void*)to, (void*)from, kRecord);
    for (int o : kTexts) Make((Text*)(to + o), ((Text*)(from + o))->p, ((Text*)(from + o))->n);
    g_records++;
}
struct Rec { const char *name, *item, *mod, *display, *modName; bool alone; };
alignas(32) uint8_t g_site[0x20000], g_mach[8][0x40], g_recs[16 * 0x3E8];
uintptr_t S0() { return (uintptr_t)g_site; }
template <class T> void Set(uint32_t at, T v) { memcpy(g_site + at, &v, sizeof v); }
void Keep(const std::vector<Rec>& v) {
    for (uint64_t i = 0; i < At<uint64_t>(S0() + 0x2C10); i++) DropFake((uintptr_t)g_recs + i * kRecord);
    memset(g_recs, 0xDD, sizeof g_recs);
    for (size_t i = 0; i < v.size(); i++) {
        uint8_t* r = g_recs + i * kRecord; memset(r, 0x11, kRecord);
        const char* t[] = { v[i].name, v[i].item, v[i].mod, v[i].display, v[i].modName };
        for (int k = 0; k < 5; k++) Make((Text*)(r + kTexts[k]), t[k], strlen(t[k]));
        r[0xA0] = v[i].alone; r[0x3E7] = 0x55; g_records++;
    }
    Set(0x2C08, (uintptr_t)g_recs); Set(0x2C10, (uint64_t)v.size()); Set(0x2C18, (uint64_t)16);
}
std::string KeptNames() { std::string s; for (uint64_t i = 0; i < At<uint64_t>(S0() + 0x2C10); i++) s += Str((uintptr_t)g_recs + i * kRecord) + " "; return s; }
// ---- the owned set: a tree of nodes {colour, up, left, right, text}
struct Node { uint64_t colour; Node *up, *left, *right; Text text; };
static_assert(sizeof(Node) == 0x40);
std::map<std::string, Node*> g_owned;
Node* Tree(std::vector<Node*>& v, size_t a, size_t b, Node* up) {
    if (a >= b) return nullptr;
    const size_t m = (a + b) / 2; Node* n = v[m];
    n->up = up; n->left = Tree(v, a, m, n); n->right = Tree(v, m + 1, b, n);
    return n;
}
void Rebuild() {
    std::vector<Node*> v; for (auto& p : g_owned) v.push_back(p.second);
    Node* head = (Node*)(g_site + kN8bc.owned + 8);
    head->up = Tree(v, 0, v.size(), head);
    head->left = v.empty() ? head : v.front(); head->right = v.empty() ? head : v.back();
}
void Owns(const char* s) { auto* n = (Node*)malloc(sizeof(Node)); Make(&n->text, s, strlen(s)); g_owned[s] = n; Rebuild(); *(uint64_t*)(g_site + kN8bc.owned + 0x28) = g_owned.size(); }
std::string OwnedAll() { std::string s; for (auto& n : OwnedNames(S0())) s += n + " "; return s; }
// ---- the station's catalog, the machines
struct Row { const char *id, *display, *lower; uint64_t type; };
Row g_rows[] = { { "dozer", "Dozer", nullptr, 0x100 }, { "truck", "Truck", nullptr, 0x100 },
                 { "my_crane", "My Crane", nullptr, 0x100 }, { "my_crane_2", "My Crane Two", nullptr, 0x100 }, { "bucket_xl_from_a_mod", "Big Bucket", nullptr, 0x101 } };
uint32_t g_rowCount = 5;
int g_on = -1; double g_fee = 0; GStr g_item[8];
uintptr_t g_list[8]; uint8_t g_state[8], g_owner[8]; bool g_spawnedNow[8]; const char* g_refuse = nullptr; int g_sent = -1; bool g_sticks = false;
void Machine(int i, const char* name, int state, int owner, bool spawned) {
    GStr g{ name, strlen(name) }; memcpy(g_mach[i] + 8, &g, sizeof g);
    g_list[i] = (uintptr_t)g_mach[i]; g_state[i] = (uint8_t)state; g_owner[i] = (uint8_t)owner; g_spawnedNow[i] = spawned; g_item[i] = g;
}
void Item(int i, const char* row) { g_item[i] = GStr{ row, strlen(row) }; }
std::vector<Saved> List() { std::vector<Saved> v; CHECK(kit::bring::SavedList(S0(), v)); return v; }
const Saved* Find(const std::vector<Saved>& v, Saved::Group g, const char* row, const char* name = nullptr) {
    for (auto& s : v) if (s.group == g && s.row == row && (!name || s.name == name)) return &s;
    return nullptr;
}
}

int main() {
    B = &kN8bc; g_ok = true; g_catStock = 2;
    CatalogGame = [](void* out) -> void* { auto& sp = *(uintptr_t(*)[2])out; sp[0] = (uintptr_t)g_rows; sp[1] = g_rowCount; return out; };
    SetFind = [](uintptr_t set, const char* p, uint64_t n) { auto it = g_owned.find(std::string(p, (size_t)n)); return it == g_owned.end() ? set + 8 : (uintptr_t)it->second; };
    Unlink = [](uintptr_t node, uintptr_t) { g_owned.erase(((Node*)node)->text.p); Rebuild(); return node; };
    StrDtor = [](uintptr_t t) { Drop((Text*)t); };
    Free = [](void* p, uint64_t n) { CHECK(n == 0x40); free(p); };
    FindMine = [](uintptr_t, int, const GStr*) { return -1; };
    SendCheck = [](uintptr_t, int, int i) { return g_on >= 0 && i != g_on && g_owner[i] != g_owner[g_on] ? "set down what it carries first" : g_refuse; };
    SendBackGame = [](uintptr_t, const GStr*, void*) { return -1; };
    SendOne = [](uintptr_t, int i, void*) { g_sent = i; if (!g_sticks) { g_list[i] = 0; g_spawnedNow[i] = false; g_owner[i] = 0; g_state[i] = 0; } return i; };
    Spawned = [](uintptr_t, uint64_t i) { return i < 8 && g_spawnedNow[i]; };
    RowOfGame = [](uintptr_t, uint64_t i) -> const GStr* { CHECK(i < 8 && g_list[i] && g_spawnedNow[i]); return &g_item[i]; };
    Coupled = [](uintptr_t, uint64_t i) { return g_on >= 0 && g_owner[i] == g_owner[g_on] ? g_on : -1; };
    Fee = [](uintptr_t, uint64_t, bool) { return g_fee; };
    DropRecord = DropFake; CopyRecord = CopyFake;
    for (auto [at, p] : { std::pair(kN8bc.mach, (uintptr_t)g_list), std::pair(kN8bc.state, (uintptr_t)g_state), std::pair(kN8bc.owner, (uintptr_t)g_owner) }) { Set(at, p); Set(at + 8, (uint64_t)8); }
    Set(kN8bc.seat, -1);
    Rebuild();

    Machine(0, "dozer", 2, 1, false);                     // the site's own: comes back, so not in the list
    Machine(1, "my_crane", 2, 1, true);
    Machine(2, "my_crane_3", 2, 1, true);                 // another one of it
    Machine(3, "my_crane_2", 2, 1, true);                 // a row of its own, not the second crane
    Machine(4, "truck_2", 2, 1, true);
    Machine(5, "my_crane_4", 2, 2, true);                 // another player's
    Machine(6, "my_crane_body", 2, 1, true);              // hangs on a machine: no row
    for (auto* o : { "dozer", "truck", "my_crane", "my_crane_2", "bucket_xl_from_a_mod", "gone_loader", "gone_truck", "zz_old" }) Owns(o);
    CHECK(OwnedNames(S0()).size() == 8);
    Keep({ { "gone_truck", "gone_truck", "haulers", "Old Hauler", "Haulers", false }, { "gone_truck_body", "", "", "", "", false }, { "gone_truck_load", "", "", "", "", false },
           { "gone_loader", "gone_loader", "a_mod_with_a_long_name", "Old Loader with a long name", "A mod with a long name", false },
           { "left_part", "", "", "", "", true }, { "lone", "", "", "", "", false } });

    auto l = List();
    CHECK(kit::bring::SavedOnSite() && l.size() == 4 + 1 + 5);
    CHECK(Find(l, Saved::OnSite, "my_crane", "my_crane") && Find(l, Saved::OnSite, "my_crane", "my_crane_3") && Find(l, Saved::OnSite, "my_crane_2", "my_crane_2") && Find(l, Saved::OnSite, "truck", "truck_2"));
    CHECK(Find(l, Saved::Depot, "bucket_xl_from_a_mod")->display == "Big Bucket");
    CHECK(!Find(l, Saved::Depot, "dozer") && !Find(l, Saved::Missing, "dozer"));
    auto* t = Find(l, Saved::Missing, "gone_truck");
    CHECK(t && t->kept && t->parts == 2 && t->display == "Old Hauler" && t->mod == "Haulers");
    CHECK(Find(l, Saved::Missing, "gone_loader")->parts == 0);
    CHECK(Find(l, Saved::Missing, "", "left_part")->parts == 0 && Find(l, Saved::Missing, "", "lone")->parts == 0);
    CHECK(Find(l, Saved::Missing, "zz_old") && !Find(l, Saved::Missing, "zz_old")->kept);
    for (size_t i = 1; i < l.size(); i++) CHECK(l[i - 1].group <= l[i].group);

    char why[128];
    // ---- on the site: just that one, and the row stays yours while another one stands there
    const Saved second = *Find(l, Saved::OnSite, "my_crane", "my_crane_3");
    g_refuse = "something is on it";
    CHECK(!kit::bring::SavedRemove(S0(), second, why, sizeof why) && strstr(why, "something is on it") && g_sent == -1);
    g_refuse = nullptr; g_sticks = true;
    CHECK(!kit::bring::SavedRemove(S0(), second, why, sizeof why) && g_owned.count("my_crane"));
    g_sticks = false;
    CHECK(kit::bring::SavedRemove(S0(), second, why, sizeof why) && g_sent == 2 && g_owned.count("my_crane"));
    CHECK(!kit::bring::SavedRemove(S0(), second, why, sizeof why));      // pressed twice
    l = List();
    const Saved first = *Find(l, Saved::OnSite, "my_crane", "my_crane");
    Machine(1, "truck_7", 2, 1, true);                                   // the number has another machine by now
    CHECK(!kit::bring::SavedRemove(S0(), first, why, sizeof why) && g_list[1]);
    Machine(1, "my_crane", 2, 1, true);
    g_list[5] = 0;                                                       // the other player took theirs away
    CHECK(kit::bring::SavedRemove(S0(), first, why, sizeof why) && !g_owned.count("my_crane") && g_owned.count("my_crane_2"));
    // the game's own row stays yours: the site's own dozer and a bought truck go by the same entry
    Machine(1, "dozer_2", 2, 1, true);
    l = List();
    CHECK(kit::bring::SavedRemove(S0(), *Find(l, Saved::OnSite, "dozer"), why, sizeof why) && g_sent == 1 && g_list[0] && g_owned.count("dozer"));
    CHECK(kit::bring::SavedRemove(S0(), *Find(l, Saved::OnSite, "truck"), why, sizeof why) && g_owned.count("truck"));
    // a second crane named like the row of the other crane: the game knows which row it is
    Owns("my_crane");
    Machine(5, "my_crane_4", 2, 2, true);
    Machine(1, "my_crane_2", 2, 1, true); Item(1, "my_crane");
    l = List();
    CHECK(Find(l, Saved::OnSite, "my_crane", "my_crane_2")->at == 1 && Find(l, Saved::OnSite, "my_crane_2", "my_crane_2")->at == 3);
    // another player's crane still stands there: the row stays
    Item(5, "my_crane");
    CHECK(kit::bring::SavedRemove(S0(), *Find(l, Saved::OnSite, "my_crane"), why, sizeof why) && g_owned.count("my_crane"));
    CHECK(!Find(List(), Saved::Depot, "my_crane"));
    g_list[5] = 0; g_spawnedNow[5] = false;
    CHECK(kit::bring::SavedRemove(S0(), *Find(List(), Saved::Depot, "my_crane"), why, sizeof why) && !g_owned.count("my_crane"));
    // what the question names
    l = List();
    char more[192];
    const Saved crane = *Find(l, Saved::OnSite, "my_crane_2");
    kit::bring::SavedAsk(S0(), crane, more, sizeof more); CHECK(!*more);
    g_on = 0; g_fee = 100;
    kit::bring::SavedAsk(S0(), crane, more, sizeof more); CHECK(!strcmp(more, "With Dozer on it (stays in your depot). The game takes $100 for the recovery."));
    g_on = -1; g_fee = 0;
    // a machine and its bucket, both nobody's so far: they go together
    Machine(1, "truck", 2, 0, true); Machine(2, "bucket_xl_from_a_mod", 2, 0, true); g_on = 2;
    l = List();
    const Saved both = *Find(l, Saved::OnSite, "truck");
    kit::bring::SavedAsk(S0(), both, more, sizeof more); CHECK(!strcmp(more, "With Big Bucket on it (stays in your depot). The station can still bring out a new one."));
    CHECK(kit::bring::SavedRemove(S0(), both, why, sizeof why) && g_sent == 1 && g_owner[2] == 1 && g_owned.count("truck"));
    g_list[2] = 0; g_spawnedNow[2] = false; g_owner[2] = 0;
    g_on = -1; g_fee = 0;
    g_host = false;
    CHECK(!kit::bring::SavedList(S0(), l) && l.empty() && !kit::bring::SavedRemove(S0(), first, why, sizeof why));
    g_host = true;
    // ---- sent back
    l = List();
    CHECK(kit::bring::SavedRemove(S0(), *Find(l, Saved::Depot, "bucket_xl_from_a_mod"), why, sizeof why) && !g_owned.count("bucket_xl_from_a_mod"));
    // ---- of a missing mod: the whole group and nothing beside it; its name goes with it
    const Saved truck = *Find(l, Saved::Missing, "gone_truck"), lone = *Find(l, Saved::Missing, "", "lone");
    CHECK(kit::bring::SavedRemove(S0(), truck, why, sizeof why));
    CHECK(KeptNames() == "gone_loader left_part lone " && !g_owned.count("gone_truck") && g_owned.count("gone_loader") && g_records == 3);
    CHECK(!kit::bring::SavedRemove(S0(), truck, why, sizeof why) && !kit::bring::SavedRemove(S0(), lone, why, sizeof why));   // the old numbers
    CHECK(KeptNames() == "gone_loader left_part lone ");
    l = List();
    CHECK(Find(l, Saved::Missing, "gone_loader")->display == "Old Loader with a long name");
    CHECK(kit::bring::SavedRemove(S0(), *Find(l, Saved::Missing, "", "lone"), why, sizeof why) && KeptNames() == "gone_loader left_part ");   // the last one
    // two of the same item: the name stays until the last is gone
    Keep({ { "gone_loader", "gone_loader", "m", "L", "M", false }, { "gone_loader_2", "gone_loader", "m", "L", "M", false } });
    l = List();
    CHECK(kit::bring::SavedRemove(S0(), *Find(l, Saved::Missing, "gone_loader", "gone_loader"), why, sizeof why) && KeptNames() == "gone_loader_2 " && g_owned.count("gone_loader"));
    l = List();
    CHECK(kit::bring::SavedRemove(S0(), *Find(l, Saved::Missing, "gone_loader"), why, sizeof why) && KeptNames().empty() && !g_owned.count("gone_loader") && g_records == 0);
    CHECK(kit::bring::SavedRemove(S0(), *Find(List(), Saved::Missing, "zz_old"), why, sizeof why));
    CHECK(OwnedAll() == "dozer my_crane_2 truck " && g_texts == 3);
    // ---- nonsense in the list, no catalog yet: nothing is listed rather than guessed
    Set(0x2C10, (uint64_t)99); CHECK(!Find(List(), Saved::Missing, ""));
    Set(0x2C10, (uint64_t)0); g_rowCount = 0; CHECK(!kit::bring::SavedList(S0(), l));
    g_rowCount = 5;
    // ---- an older build: nothing on the site is offered or taken out, the depot still works
    DropRecord = nullptr; SendOne = nullptr; Spawned = nullptr; RowOfGame = nullptr; Coupled = nullptr; Fee = nullptr;
    Owns("bucket_xl_from_a_mod");
    l = List(); g_sent = -1;
    CHECK(!kit::bring::SavedOnSite() && l.size() == 1 && l[0].group == Saved::Depot);
    CHECK(!kit::bring::SavedRemove(S0(), crane, why, sizeof why) && g_sent == -1 && g_owned.count("my_crane_2"));
    CHECK(kit::bring::SavedRemove(S0(), l[0], why, sizeof why) && OwnedAll() == "dozer my_crane_2 truck ");
    puts("PASS machines in the save: list, groups, delete, stale numbers, guest and other builds");
    return 0;
}
