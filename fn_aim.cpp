// fn_aim.cpp
// online: any detection = account ban, use an alt
// build: aarch64-linux-android21-clang++ -shared -fPIC -O2 -o libfn_aim.so fn_aim.cpp -llog

#include <jni.h>
#include <android/log.h>
#include <unistd.h>
#include <pthread.h>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include <atomic>
#include <mutex>
#include <chrono>

#define LOG_TAG "fn_aim"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

// ---------------------------------------------------------------------------
// config
// ---------------------------------------------------------------------------
struct Config {
    bool  enabled            = false;   // starts disabled
    float fov_deg            = 8.0f;
    float smooth_halflife_ms = 45.0f;
    float max_step_deg       = 2.5f;
};

static Config g_cfg;
static std::mutex g_cfg_mtx;

// ---------------------------------------------------------------------------
// offsets - all D until filled from your dump
// ---------------------------------------------------------------------------
namespace off {
    constexpr uintptr_t GWorld           = 0; // FILL
    constexpr uintptr_t GameInstance     = 0; // FILL
    constexpr uintptr_t LocalPlayers     = 0; // FILL
    constexpr uintptr_t PlayerController = 0; // FILL
    constexpr uintptr_t AcknowledgedPawn = 0; // FILL
    constexpr uintptr_t PlayerState      = 0; // FILL
    constexpr uintptr_t TeamIndex        = 0; // FILL
    constexpr uintptr_t RootComponent    = 0; // FILL
    constexpr uintptr_t RelativeLocation = 0; // FILL
    constexpr uintptr_t Mesh             = 0; // FILL
    constexpr uintptr_t BoneArray        = 0; // FILL
    constexpr uintptr_t GameState        = 0; // FILL
    constexpr uintptr_t PlayerArray      = 0; // FILL
}

// ---------------------------------------------------------------------------
// basic types
// ---------------------------------------------------------------------------
struct FVector {
    double x, y, z;
    FVector operator-(const FVector& o) const { return {x-o.x, y-o.y, z-o.z}; }
    double length_sq() const { return x*x + y*y + z*z; }
    double length() const { return std::sqrt(length_sq()); }
    FVector normalized() const {
        double l = length();
        if (l < 1e-8) return {0,0,0};
        return {x/l, y/l, z/l};
    }
};

struct FRotator { double pitch, yaw, roll; };

struct Entity {
    uintptr_t actor = 0;
    FVector   head{};
    int       team  = -1;
    bool      valid = false;
};

// ---------------------------------------------------------------------------
// helpers
// ---------------------------------------------------------------------------
template<typename T>
bool read(uintptr_t addr, T& out) {
    if (!addr) return false;
    // internal - direct read
    out = *reinterpret_cast<T*>(addr);
    return true;
}

static double normalize(double a) {
    while (a >  3.141592653589793) a -= 6.283185307179586;
    while (a < -3.141592653589793) a += 6.283185307179586;
    return a;
}

static FRotator look_at(const FVector& from, const FVector& to) {
    FVector d = (to - from).normalized();
    FRotator r;
    r.pitch = std::asin(std::clamp(d.z, -1.0, 1.0));
    r.yaw   = std::atan2(d.y, d.x);
    r.roll  = 0.0;
    return r;
}

// ---------------------------------------------------------------------------
// aim thread
// ---------------------------------------------------------------------------
static std::atomic<bool> g_running{false};
static pthread_t g_thread;

static void* aim_loop(void*) {
    LOGI("aim thread started");
    while (g_running) {
        Config cfg;
        {
            std::lock_guard<std::mutex> lk(g_cfg_mtx);
            cfg = g_cfg;
        }
        if (!cfg.enabled) {
            usleep(8000);
            continue;
        }

        // FILL the real chains here once offsets are known
        // for now the loop just idles so the library loads cleanly

        usleep(8000); // \~120 Hz
    }
    return nullptr;
}

// ---------------------------------------------------------------------------
// jni entry
// ---------------------------------------------------------------------------
extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void*) {
    LOGI("fn_aim loaded");
    g_running = true;
    pthread_create(&g_thread, nullptr, aim_loop, nullptr);
    return JNI_VERSION_1_6;
}

extern "C" JNIEXPORT void JNICALL JNI_OnUnload(JavaVM*, void*) {
    g_running = false;
    pthread_join(g_thread, nullptr);
}