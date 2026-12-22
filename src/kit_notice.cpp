// The loader on the main menu: a slip of the game's paper at the top when the game starts ("Dirt Town Community Loader
// 4.0.10 loaded - 12 mods"), and a button at the foot that opens the list of the mods (kit_spawner.cpp MenuFrame).
//
// Both are drawn from the foot line's ImDrawList::AddText call (0x128FECC), so they show on the main menu only, in
// the game's ImGui frame (the context and allocator kit_spawner.cpp attached). Other mods' notes go below the slip:
// they ask ModLoaderNoticeBottom() (exported by version.dll) where to start; the trainer does.
#include "kit_notice.h"
#include "mod_dirs.h"
#include "kit_spawner.h"
#include "imgui.h"
#include "imgui_internal.h"
#include <windows.h>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace {
using AddTextFn = void (*)(void*, void*, float, const float*, std::uint32_t, const char*, const char*, float, const float*);
std::uint32_t kGImGui = 0x27AF508, kAddText = 0x18514F0;           // 9b728dc85f75; SetBuild for the light hooks
constexpr ULONGLONG kLife = 7000;         // the slip's time on screen, ms
constexpr ULONGLONG kWait = 90000;        // how long other mods keep its place before the menu first shows
constexpr ImU32 kInk = IM_COL32(42, 35, 22, 255);
constexpr ImU32 kPaperTop = IM_COL32(240, 224, 166, 255), kPaperBot = IM_COL32(222, 202, 130, 255);

kit::notice::LogFn Log = [](const char*, ...) {};
std::uint8_t* g_ib = nullptr;
AddTextFn AddTextGame = nullptr;
char g_top[128];
ULONGLONG g_loadedAt = 0, g_shownAt = 0;
volatile float g_bottom = 0;
ImFont* g_bold = nullptr;
bool g_fontsDone = false;

ImU32 Alpha(ImU32 c, float a) { return (c & 0x00FFFFFF) | (ImU32(((c >> 24) & 0xFF) * a) << 24); }

// the number the button shows too: what loaded or went to the game's own mods
void SlipText() {
    int n = 0;
    for (auto& m : mods::List()) n += m.state == mods::State::Loaded || m.state == mods::State::ModsPage;
    snprintf(g_top, sizeof g_top, "Dirt Town Community Loader %s loaded \xC2\xB7 %d mod%s", mods::LoaderVersion(), n, n == 1 ? "" : "s");
}

void Top() {
    ULONGLONG now = GetTickCount64();
    if (!g_shownAt) { g_shownAt = now; SlipText(); }     // again: a plugin may have failed since
    double age = double(now - g_shownAt) / 1000.0, life = kLife / 1000.0;
    if (age >= life) { g_bottom = 0; return; }
    ImGuiIO& io = ImGui::GetIO();
    float k = io.DisplaySize.y > 0 ? io.DisplaySize.y / 1080.0f : 1.0f;
    float a = float(age < 0.15 ? age / 0.15 : age > life - 0.4 ? (life - age) / 0.4 : 1.0);
    ImFont* f = g_bold ? g_bold : ImGui::GetFont();
    float size = std::floor(18.0f * k);
    ImVec2 ts = f->CalcTextSizeA(size, FLT_MAX, 0.0f, g_top);
    float w = std::floor(ts.x + 36 * k), h = std::floor(ts.y + 18 * k), x = std::floor((io.DisplaySize.x - w) * 0.5f);
    float y0 = std::floor(16 * k), y = std::floor(y0 - (1 - a) * 8 * k);   // drops in from above, goes back up
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    for (int i = 3; i >= 1; --i)                          // the sheet's soft shadow, as the trainer draws it
        dl->AddRectFilled(ImVec2(x - i + 3, y - i + 5), ImVec2(x + w + i + 3, y + h + i + 5), IM_COL32(0, 0, 0, int(20 * a)), 3.0f);
    dl->AddRectFilledMultiColor(ImVec2(x, y), ImVec2(x + w, y + h), Alpha(kPaperTop, a), Alpha(kPaperTop, a), Alpha(kPaperBot, a), Alpha(kPaperBot, a));
    dl->AddText(f, size, ImVec2(x + 18 * k, y + 9 * k), Alpha(kInk, a), g_top);
    g_bottom = y0 + h + 10 * k;                           // other notes start here (steady while this one fades)
}

void Footer(float size) {
    ImGuiContext* ctx = *(ImGuiContext**)(g_ib + kGImGui);
    if (!ctx || !ctx->WithinFrameScope) return;
    ImGui::SetCurrentContext(ctx);
    if (!g_fontsDone) {                                   // the game's Roboto Bold, by the file name it gave it
        g_fontsDone = true;
        for (ImFont* f : ImGui::GetIO().Fonts->Fonts)
            for (ImFontConfig* c : f->Sources)
                if (!g_bold && c && !_strnicmp(c->Name, "Roboto-Bold", 11)) g_bold = f;
    }
    Top();
    kit::spawner::MenuFrame(size / 0.75f);                // the foot line is written at 0.75 of the menu's letter size
}
}  // namespace

void kit::notice::SetBuild(std::uint32_t gimgui, std::uint32_t addText) { kGImGui = gimgui; kAddText = addText; }

bool kit::notice::Init(std::uint8_t* ib, LogFn log) {
    if (log) Log = log;
    g_ib = ib;
    AddTextGame = (AddTextFn)(ib + kAddText);
    g_loadedAt = GetTickCount64();
    SlipText();
    Log("kit: on the main menu: \"%s\" at the top for a moment, the button \"Loader mods\" at its foot", g_top);
    return true;
}

extern "C" void KitFooterText(void* dl, void* font, float size, const float* pos, std::uint32_t col, const char* b, const char* e,
                              float wrap, const float* clip) {
    AddTextGame(dl, font, size, pos, col, b, e, wrap, clip);
    if (!g_ib) return;
    __try { Footer(size); } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

// > 0: start below this y (pixels); -1: the loader's slip is coming (the menu is not up yet): keep one slip's room
// at the top; 0: nothing of the loader's at the top
extern "C" float ModLoaderNoticeBottom() {
    if (!g_ib) return 0;
    if (!g_shownAt) return GetTickCount64() - g_loadedAt < kWait ? -1.0f : 0.0f;
    return GetTickCount64() - g_shownAt < kLife ? g_bottom : 0.0f;
}

extern "C" const char* ModLoaderVersion() { return mods::LoaderVersion(); }
