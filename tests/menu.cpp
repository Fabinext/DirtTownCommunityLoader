// The main menu's mod list: what became of each package in a mods folder, then the button and the sheet drawn in an
// ImGui frame of our own and clicked. "menu.exe <file.bmp>" also writes a picture of it.
#include "../src/kit_spawner.cpp"
#include <cstdlib>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;
static std::string g_text;
static void TestLog(const char* f, ...) {
    char b[2048]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a);
    g_text += b; g_text += '\n';
}
#define CHECK(x) do { if (!(x)) { printf("menu: line %d failed: %s\n%s", __LINE__, #x, g_text.c_str()); return 1; } } while (0)

static void Put(const fs::path& p, const char* t) { fs::create_directories(p.parent_path()); std::ofstream(p, std::ios::binary) << t; }
static const mods::Info* Find(const std::vector<mods::Info>& l, const char* id) { for (auto& i : l) if (i.id == id) return &i; return nullptr; }

static ImGuiContext* g_ctx;
static int g_w = 1920, g_h = 1080;
static bool g_menu = true;                                // false: in a site, the menu is not drawn
static bool g_f10 = false;                                // the spawner's sheet is out
static std::vector<kit::bring::Saved> g_fake; static std::string g_deleted; static bool g_fakeOk = true;
static bool FakeList(std::uintptr_t, std::vector<kit::bring::Saved>& o) { o = g_fake; return g_fakeOk; }
static void FakeAsk(std::uintptr_t, const kit::bring::Saved&, char* o, size_t n) { snprintf(o, n, "With Example Bucket on it. The game takes $100 for the recovery."); }
static bool FakeRemove(std::uintptr_t, const kit::bring::Saved& s, char* w, size_t n) {
    g_deleted += s.display + ";"; snprintf(w, n, "deleted from this save");
    g_fake.erase(std::find_if(g_fake.begin(), g_fake.end(), [&](auto& q) { return q.display == s.display; }));
    return true;
}
static void Textures() {                                  // what a renderer would do with the font's texture
    for (ImTextureData* t : ImGui::GetPlatformIO().Textures) {
        if (t->Status == ImTextureStatus_WantCreate || t->Status == ImTextureStatus_WantUpdates) { t->SetTexID((ImTextureID)(intptr_t)(t->UniqueID + 1)); t->SetStatus(ImTextureStatus_OK); }
        if (t->Status == ImTextureStatus_WantDestroy) { t->SetTexID(ImTextureID_Invalid); t->SetStatus(ImTextureStatus_Destroyed); }
    }
}
static void Step(float em, float mx, float my, bool down) {
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2((float)g_w, (float)g_h); io.DeltaTime = 1.0f / 60;
    io.AddMousePosEvent(mx, my); io.AddMouseButtonEvent(0, down);
    ImGui::NewFrame();
    ImGui::SetNextWindowPos(ImVec2(0, 0)); ImGui::SetNextWindowSize(io.DisplaySize);   // the game's own full-screen window
    ImGui::Begin("start screen", nullptr, (ImGuiWindowFlags)0x20bb); ImGui::End();
    if (g_menu) kit::spawner::MenuFrame(em);
    if (g_f10) {
        kit::spawner::g_k = em / 18.3f;
        const ImGuiStyle keep = ImGui::GetStyle(); kit::spawner::Style(ImGui::GetStyle(), kit::spawner::g_k);
        kit::spawner::Sheet(1);
        ImGui::GetStyle() = keep;
    }
    ImGui::Render();
    Textures();
}
static void Click(float em, ImVec2 p) { Step(em, p.x, p.y, false); Step(em, p.x, p.y, true); Step(em, p.x, p.y, false); Step(em, 5, 5, false); }
static ImGuiWindow* Win(const char* n) { ImGuiWindow* w = ImGui::FindWindowByName(n); return w && w->WasActive ? w : nullptr; }
static ImVec2 Mid(ImGuiWindow* w) { return ImVec2(w->Pos.x + w->Size.x / 2, w->Pos.y + w->Size.y / 2); }

static bool Picture(const char* file) {
    std::vector<float> px((size_t)g_w * g_h * 3);
    for (int y = 0; y < g_h; y++) for (int x = 0; x < g_w; x++) { float* c = &px[((size_t)y * g_w + x) * 3]; c[0] = 120; c[1] = 165; c[2] = 95; }
    for (ImDrawList* dl : ImGui::GetDrawData()->CmdLists) for (auto& cmd : dl->CmdBuffer) {
        ImTextureData* tex = nullptr;
        for (ImTextureData* t : ImGui::GetPlatformIO().Textures) if (t->GetTexID() == cmd.GetTexID()) tex = t;
        for (unsigned i = 0; i + 2 < cmd.ElemCount; i += 3) {
            const ImDrawVert* v[3];
            for (int j = 0; j < 3; j++) v[j] = &dl->VtxBuffer[dl->IdxBuffer[cmd.IdxOffset + i + j] + cmd.VtxOffset];
            const float area = (v[1]->pos.x - v[0]->pos.x) * (v[2]->pos.y - v[0]->pos.y) - (v[1]->pos.y - v[0]->pos.y) * (v[2]->pos.x - v[0]->pos.x);
            if (area == 0) continue;
            int x0 = g_w, x1 = 0, y0 = g_h, y1 = 0;
            for (auto* q : v) { x0 = std::min(x0, (int)std::floor(q->pos.x)); x1 = std::max(x1, (int)std::ceil(q->pos.x)); y0 = std::min(y0, (int)std::floor(q->pos.y)); y1 = std::max(y1, (int)std::ceil(q->pos.y)); }
            x0 = std::max(x0, std::max(0, (int)cmd.ClipRect.x)); y0 = std::max(y0, std::max(0, (int)cmd.ClipRect.y));
            x1 = std::min(x1, std::min(g_w, (int)cmd.ClipRect.z)); y1 = std::min(y1, std::min(g_h, (int)cmd.ClipRect.w));
            for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
                const float cx = x + 0.5f, cy = y + 0.5f; float b[3];
                for (int j = 0; j < 3; j++) {
                    const ImVec2 p = v[(j + 1) % 3]->pos, q = v[(j + 2) % 3]->pos;
                    b[j] = ((q.x - p.x) * (cy - p.y) - (q.y - p.y) * (cx - p.x)) / area;
                }
                auto top = [&](int j) { const ImVec2 p = v[(j + 1) % 3]->pos, q = v[(j + 2) % 3]->pos; const float s = area > 0 ? 1.f : -1.f;
                                        return s * (q.y - p.y) < 0 || (q.y == p.y && s * (q.x - p.x) > 0); };
                bool inside = true;
                for (int j = 0; j < 3; j++) inside &= b[j] > 0 || (b[j] == 0 && top(j));
                if (!inside) continue;
                float c[4] = {}, tu = 0, tv = 0;
                for (int j = 0; j < 3; j++) { for (int n = 0; n < 4; n++) c[n] += b[j] * ((v[j]->col >> (8 * n)) & 255); tu += b[j] * v[j]->uv.x; tv += b[j] * v[j]->uv.y; }
                float al = c[3] / 255;
                if (tex) {
                    const int tx = std::clamp((int)(tu * tex->Width), 0, tex->Width - 1), ty = std::clamp((int)(tv * tex->Height), 0, tex->Height - 1);
                    const unsigned char* s = (const unsigned char*)tex->GetPixelsAt(tx, ty);
                    al *= (tex->BytesPerPixel == 4 ? s[3] : s[0]) / 255.0f;
                }
                float* o = &px[((size_t)y * g_w + x) * 3];
                for (int n = 0; n < 3; n++) o[n] += (c[n] - o[n]) * al;
            }
        }
    }
    const int row = (g_w * 3 + 3) & ~3;
    std::vector<uint8_t> d(54 + (size_t)row * g_h);
    auto u32 = [&](int at, uint32_t v) { memcpy(&d[at], &v, 4); };
    d[0] = 'B'; d[1] = 'M'; u32(2, (uint32_t)d.size()); u32(10, 54); u32(14, 40); u32(18, g_w); u32(22, g_h); d[26] = 1; d[28] = 24;
    for (int y = 0; y < g_h; y++) for (int x = 0; x < g_w; x++) for (int n = 0; n < 3; n++)
        d[54 + (size_t)(g_h - 1 - y) * row + x * 3 + n] = (uint8_t)std::clamp(px[((size_t)y * g_w + x) * 3 + 2 - n] + 0.5f, 0.0f, 255.0f);
    std::ofstream f(file, std::ios::binary);
    f.write((const char*)d.data(), d.size());
    return f.good();
}

static int Run(const fs::path& root, const char* picture) {
    // ---- the list
    SetEnvironmentVariableW(L"APPDATA", (root / "app").c_str());           // never the player's real profile
    const fs::path m = root / "mods";
    Put(m / "good/mod.toml", "name = \"Vehicle Switch (Tab)\"\nversion = \"1.2.5\"\n");
    Put(m / "roads/mod.toml", "name = \"AutoDump Roads\"\nversion = \"0.6.0-roads.22\"\n");
    Put(m / "late/mod.toml", "name = \"Made for tomorrow\"\nversion = \"3.0\"\nloader = \"99.0\"\n");
    Put(m / "keen/mod.toml", "name = \"Road stakes\"\nloader = \"4.1\"\n");
    Put(m / "keen2/mod.toml", "name = \"Dozer sound\"\nloader = \"4.1.1\"\n");
    Put(m / "next/mod.toml", "name = \"Next one\"\nloader = \"4.2\"\n");
    Put(m / "ours/mod.toml", "name = \"Our next one\"\nloader = \"4.0.13\"\n");
    Put(m / "wrong/mod.toml", "name = \"Old cab\"\ngame = [\"123456789abc\"]\n");
    Put(m / "needy/mod.toml", "name = \"A trailer pack with quite a long name that does not fit on one line of the sheet at all\"\nversion = \"2.1\"\nrequires = [\"absent\"]\n");
    Put(m / "broken/mod.toml", "name = \"Broken\nversion =\n");
    Put(m / "switched/mod.toml", "enabled = false\nname = \"Autopilot\"\nversion = \"0.3\"\n");
    Put(m / "_parked/mod.toml", "name = \"Parked mod\"\n");
    Put(m / "_backup.zip", "");
    Put(m / "bad.zip", "not a zip");
    Put(m / "_notes/readme.txt", "no mod");
    Put(m / "dll/x.dll", "no code");
    Put(m / "OldMod/OldMod/override/props.toml", "x = 1");               // unzipped one folder too deep, no mod.toml
    Put(m / "wrap/good/mod.toml", "name = \"Old copy\"\n");               // the same id as the folder good
    Put(m / "_pack/inner/mod.toml", "name = \"Inner\"\n");
    Put(m / "selfish/mod.toml", "requires = [\"selfish\"]\n");
    Put(m / "child/mod.toml", "requires = [\"parked\", \"late\", \"selfish\"]\n");
    Put(m / "page/mod.toml", "name = \"Machine\"\nformat = 2\n");
    Put(m / fs::path(u8"gr\u00f6\u00dfe/mod.toml"), "name = \"Gr\xC3\xB6\xC3\x9F" "e\"\n");
    mods::Prepare(root, "4.0.12", TestLog);
    auto l = mods::List();
    using S = mods::State;
    CHECK(l.size() == 22 && !Find(l, "notes") && !Find(l, "wrap"));
    CHECK(Find(l, "good") && Find(l, "good")->state == S::Loaded && Find(l, "good")->name == "Vehicle Switch (Tab)" && Find(l, "good")->version == "1.2.5");
    CHECK(Find(l, "late")->state == S::NotLoaded && Find(l, "late")->note == "Needs loader 99.0 or newer");
    // made for the loader this one is based on: up to 4.1.x it runs, past that it is refused
    CHECK(Find(l, "keen")->state == S::Loaded && Find(l, "keen2")->state == S::Loaded && Find(l, "next")->state == S::NotLoaded && Find(l, "ours")->state == S::NotLoaded);
    CHECK(g_text.find("keen2: made for loader 4.1.1, runs on this one too") != std::string::npos);
    CHECK(Find(l, "wrong")->state == S::NotLoaded && Find(l, "wrong")->note.find("123456789abc") != std::string::npos);
    CHECK(Find(l, "needy")->state == S::NotLoaded && Find(l, "needy")->note.find("absent") != std::string::npos);
    CHECK(Find(l, "broken")->state == S::NotLoaded && Find(l, "bad.zip")->state == S::NotLoaded);
    CHECK(Find(l, "switched")->state == S::Off && Find(l, "parked")->state == S::Off && Find(l, "backup.zip") == nullptr && Find(l, "backup")->state == S::Off);
    CHECK(l.front().state == S::NotLoaded && l.back().state == S::Off);
    CHECK(g_text.find("mods: 6 loaded, 0 with the game's own mods, 12 not loaded, 4 turned off\n") != std::string::npos);
    CHECK(Find(l, "OldMod")->state == S::NotLoaded && Find(l, "OldMod")->note == "Unzipped too deep: move the folder OldMod/OldMod up into mods");
    CHECK(Find(l, "wrap/good")->state == S::NotLoaded && Find(l, "wrap/good")->note.rfind("Second copy", 0) == 0);
    CHECK(Find(l, "inner")->state == S::Off && Find(l, "inner")->name == "Inner");
    CHECK(Find(l, "selfish")->note == "Its mod.toml requires the mod itself");
    CHECK(Find(l, "child")->note == "Needs parked, which is turned off. Needs late, which did not load. Needs selfish, which did not load either");
    CHECK(Find(l, "page")->state == S::NotLoaded && Find(l, "page")->note.rfind("Wrong folder", 0) == 0);
    CHECK(Find(l, "gr\xC3\xB6\xC3\x9F" "e")->state == S::Loaded && Find(l, "gr\xC3\xB6\xC3\x9F" "e")->name == "Gr\xC3\xB6\xC3\x9F" "e");
    mods::NotLoaded(m / "dll", "x.dll did not load (Windows error 193)");
    l = mods::List();
    CHECK(Find(l, "dll")->state == S::NotLoaded && !l[12].note.empty() && l[13].state == S::Loaded);
    // ---- the button and the sheet
    g_ctx = ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr; io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    wchar_t win[MAX_PATH]; GetWindowsDirectoryW(win, MAX_PATH);
    for (auto [file, name] : { std::pair("arial.ttf", "Roboto-Regular.ttf"), std::pair("arialbd.ttf", "Roboto-Bold.ttf"), std::pair("ariblk.ttf", "Roboto-Black.ttf"),
                               std::pair("cour.ttf", "CourierPrime-Regular.ttf"), std::pair("courbd.ttf", "CourierPrime-Bold.ttf") }) {
        ImFontConfig c; snprintf(c.Name, sizeof c.Name, "%s", name);
        const std::string p = (fs::path(win) / "Fonts" / file).string();
        if (!fs::exists(p) || !io.Fonts->AddFontFromFileTTF(p.c_str(), 18, &c)) io.Fonts->AddFontDefault(&c);
    }
    kit::spawner::g_ib = (uint8_t*)&g_ctx; kit::spawner::kGImGui = 0; kit::spawner::g_on = true; kit::spawner::Log = TestLog;
    const float body = ImGui::GetStyle().WindowPadding.x;
    for (auto [w, h, scale] : { std::tuple(1920, 1080, 1.0f), std::tuple(1920, 1080, 1.25f), std::tuple(3840, 2160, 2.0f), std::tuple(1440, 1080, 1.0f), std::tuple(1280, 720, 1.0f), std::tuple(3440, 1440, 1.33f) }) {
        g_w = w; g_h = h; const float em = 18.3f * scale;
        Step(em, 5, 5, false); Step(em, 5, 5, false);
        ImGuiWindow* b = Win("##dtmodsbutton");
        CHECK(b && !Win("##dtmods"));
        CHECK(b->Pos.x >= 0 && b->Pos.y >= 0 && b->Pos.x + b->Size.x <= w && b->Pos.y + b->Size.y <= h);
        // never over the game's strip on the left or the job ticket on the right
        CHECK((b->Pos.x >= 480 * scale && b->Pos.x + b->Size.x <= w - 785 * scale) || b->Pos.y + b->Size.y <= h - 58 * scale);
        Click(em, Mid(b));
        CHECK(kit::spawner::g_modsOpen && Win("##dtmods"));
        ImGuiWindow* s = Win("##dtmods");
        CHECK(s->Pos.x >= 0 && s->Pos.x + s->Size.x <= w && s->Pos.y + s->Size.y <= b->Pos.y + 1);
        if (picture && w == 1920 && scale == 1.0f) CHECK(Picture(picture));
        Click(em, Mid(s));                                                   // a click on the paper changes nothing
        CHECK(kit::spawner::g_modsOpen);
        Click(em, Mid(b));
        CHECK(!kit::spawner::g_modsOpen);
        Click(em, Mid(b));
        CHECK(kit::spawner::g_modsOpen);
        Click(em, ImVec2(w - 20.0f, 20.0f));                                 // a click on the game's menu closes it
        CHECK(!kit::spawner::g_modsOpen);
        Click(em, Mid(b));
        const float k = scale;
        Click(em, ImVec2(s->Pos.x + s->Size.x - 26 * k - 11 * k, s->Pos.y + 20 * k + 19 * k));   // the red cross
        CHECK(!kit::spawner::g_modsOpen);
        CHECK(ImGui::GetStyle().WindowPadding.x == body && ImGui::GetStyle().Colors[ImGuiCol_WindowBg].w > 0.5f);   // the game's style is back
        CHECK(g_ctx->CurrentWindowStack.Size == 0 && g_ctx->StyleVarStack.Size == 0 && g_ctx->ColorStack.Size == 0);
    }
    // into a site and back: the menu starts without the list
    ImGuiWindow* b = Win("##dtmodsbutton");
    const float em = 18.3f * 1.33f;
    Click(em, Mid(b));
    CHECK(kit::spawner::g_modsOpen);
    g_menu = false; Step(em, 5, 5, false); Step(em, 5, 5, false); g_menu = true;
    Step(em, 5, 5, false); Step(em, 5, 5, false);
    CHECK(!kit::spawner::g_modsOpen && !Win("##dtmods") && Win("##dtmodsbutton"));
    // ---- F10, "In this save": Delete asks first, Keep keeps, Yes deletes just that one
    {
        using V = kit::bring::Saved;
        auto put = [](V::Group g, const char* row, const char* name, const char* show, const char* mod, int parts, double away, bool kept = false) {
            V v; v.group = g; v.row = row; v.name = name; v.display = show; v.mod = mod; v.parts = parts; v.away = away; v.kept = kept; v.at = g_fake.size(); g_fake.push_back(v); };
        put(V::OnSite, "my_crane", "my_crane", "Example Crane", "", 0, 12);
        put(V::OnSite, "my_crane", "my_crane_2", "Example Crane with a name that is far too long for the card", "", 0, 340);
        put(V::Depot, "my_dozer", "", "Example Dozer", "", 0, -1);
        put(V::Missing, "old_truck", "old_truck", "Old Hauler", "Example Haulers", 1, -1, true);
        put(V::Missing, "zz_old", "", "zz_old", "", 0, -1);
        kit::spawner::g_savedList = FakeList; kit::spawner::g_savedRemove = FakeRemove; kit::spawner::g_savedAsk = FakeAsk;
        g_menu = false; g_f10 = true; g_w = 1920; g_h = 1080;
        const float e = 18.3f, k = 1;
        kit::spawner::g_tab = 0;
        Step(e, 5, 5, false); Step(e, 5, 5, false);
        ImGuiWindow* f = Win("##dtspawner");
        CHECK(f);
        Click(e, ImVec2(f->Pos.x + f->Size.x - 60 * k, f->Pos.y + 118 * k));       // the fourth tab
        CHECK(kit::spawner::g_tab == 3 && kit::spawner::g_saved.size() == 5);
        ImGuiWindow* c = nullptr;
        for (ImGuiWindow* w : g_ctx->Windows) if (w->WasActive && strstr(w->Name, "##saved")) c = w;
        CHECK(c && c->Pos.y + c->Size.y <= f->Pos.y + f->Size.y);
        const ImVec2 first(c->Pos.x + c->WorkRect.GetWidth() - 40 * k, c->Pos.y + 22 * k + 17 * k);
        Click(e, first);
        CHECK(kit::spawner::g_asking && kit::spawner::g_ask.name == "my_crane" && g_deleted.empty());
        if (picture) CHECK(Picture((std::string(picture) + ".save.bmp").c_str()));
        Click(e, first);                                                           // Keep is where Delete was
        CHECK(!kit::spawner::g_asking && g_deleted.empty() && g_fake.size() == 5);
        Click(e, first);
        Click(e, ImVec2(first.x - 90 * k, first.y));                               // Yes, delete
        CHECK(g_deleted == "Example Crane;" && !kit::spawner::g_asking && g_fake.size() == 4);
        CHECK(strstr(kit::spawner::g_note, "Example Crane: deleted"));
        Click(e, first);                                                           // the next card asks, then the sheet is put away
        CHECK(kit::spawner::g_asking);
        g_f10 = false; Step(e, 5, 5, false); Step(e, 5, 5, false); g_f10 = true; Step(e, 5, 5, false);
        CHECK(!kit::spawner::g_asking && g_deleted == "Example Crane;");
        g_fakeOk = false; g_fake.clear(); kit::spawner::g_savedAt = 0; Step(e, 5, 5, false);
        g_fakeOk = true; kit::spawner::g_savedAt = 0; Step(e, 5, 5, false);
        for (auto [w, h] : { std::pair(1280, 720), std::pair(3840, 2160) }) { g_w = w; g_h = h; Step(18.3f * h / 1080, 5, 5, false); }
        CHECK(g_ctx->CurrentWindowStack.Size == 0 && g_ctx->ColorStack.Size == 0 && g_ctx->FontStack.Size == 0);
        g_f10 = false; g_menu = true; g_w = 3440; g_h = 1440;
        Step(em, 5, 5, false); Step(em, 5, 5, false);
        b = Win("##dtmodsbutton");
        CHECK(b);
    }
    // a fault in the middle of the sheet: the game's frame goes on as if nothing had been drawn
    Click(em, Mid(b));
    ImFont* mono = kit::spawner::fMono;
    kit::spawner::fMono = (ImFont*)8;
    Step(em, 5, 5, false);
    CHECK(g_text.find("mod list failed (code C0000005)") != std::string::npos);
    CHECK(g_ctx->CurrentWindowStack.Size == 0 && g_ctx->StyleVarStack.Size == 0 && g_ctx->ColorStack.Size == 0 && g_ctx->FontStack.Size == 0);
    CHECK(ImGui::GetStyle().WindowPadding.x == body && ImGui::GetStyle().Colors[ImGuiCol_WindowBg].w > 0.5f);
    kit::spawner::fMono = mono;
    Step(em, 5, 5, false); Step(em, 5, 5, false);
    CHECK(!Win("##dtmodsbutton") && Win("start screen"));
    ImGui::DestroyContext(g_ctx);
    puts("menu: ok");
    return 0;
}

int main(int argc, char** argv) {
    wchar_t tmp[MAX_PATH]; GetTempPathW(MAX_PATH, tmp);
    const fs::path root = fs::path(tmp) / ("dtloader-menu-" + std::to_string(GetCurrentProcessId()));
    std::error_code ec; fs::remove_all(root, ec);
    int r = 1;
    try { r = Run(root, argc > 1 ? argv[1] : nullptr); } catch (const std::exception& e) { printf("menu: %s\n", e.what()); }
    fs::remove_all(root, ec);
    return r;
}
