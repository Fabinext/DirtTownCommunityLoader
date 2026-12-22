// The event callback tables: 32 mods fit, the 33rd is turned away, every one is called, a dropped slot is reused.
#include "../src/ml_api.cpp"
#include <string>

static std::string g_text;
static int g_calls[ml::kMax + 1];
template <int N> static void OnTick(std::uintptr_t) { g_calls[N]++; }
template <int... N> static void Fill(void** f, std::integer_sequence<int, N...>) { ((f[N] = (void*)&OnTick<N>), ...); }
static void TestLog(const char* f, ...) {
    char b[1024]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a);
    g_text += b; g_text += '\n';
}
#define CHECK(x) do { if (!(x)) { printf("callbacks: line %d failed: %s\n%s", __LINE__, #x, g_text.c_str()); return 1; } } while (0)

int main() {
    ml::Log = TestLog;
    static_assert(ml::kMax == 32);
    void* f[ml::kMax + 1];
    Fill(f, std::make_integer_sequence<int, ml::kMax + 1>{});
    CHECK(!ml::ApiSubscribe("early", ML_TICK, f[0]));                       // the event is not in yet
    ml::SetAvailable(ML_TICK, true);
    ml::SetAvailable(ML_FRAME, true);
    ml::ReportCallbacks();
    CHECK(g_text.find("(32 at most per event): none\n") != std::string::npos);
    char mod[16];
    for (int i = 0; i < ml::kMax; i++) { snprintf(mod, sizeof mod, "mod%d", i); CHECK(ml::ApiSubscribe(mod, ML_TICK, f[i])); }
    CHECK(!ml::ApiSubscribe("late", ML_TICK, f[ml::kMax]));
    CHECK(g_text.find("late: no room for another tick callback (32 at most)") != std::string::npos);
    CHECK(ml::ApiSubscribe("other", ML_FRAME, f[0]));                       // a full event leaves the others alone
    ml::Tick(0);
    for (int i = 0; i < ml::kMax; i++) CHECK(g_calls[i] == 1);
    CHECK(!g_calls[ml::kMax]);
    ml::ReportCallbacks();
    CHECK(g_text.find("(32 at most per event): tick 32, frame 1\n") != std::string::npos);
    std::string why;
    CHECK(ml::DropModule(GetModuleHandleW(nullptr), &why));                 // hot reload: the slots are free again
    CHECK(ml::ApiSubscribe("late", ML_TICK, f[ml::kMax]));
    ml::Tick(0);
    CHECK(g_calls[ml::kMax] == 1 && g_calls[0] == 1);
    puts("callbacks: ok");
    return 0;
}
