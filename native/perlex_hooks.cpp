#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>

namespace {

struct NativeState {
    bool freelook = false;
    bool fullbright = false;
    bool no_fog = false;
    bool item_physics = false;
    bool hurt_color = false;
    float hurt_r = 1.0f, hurt_g = 0.2f, hurt_b = 0.2f, hurt_a = 0.45f;
};

NativeState g_state{};
uint64_t g_frame_counter = 0;

void refresh_state() {
    FILE* f = std::fopen("/tmp/perlex_native.cfg", "r");
    if (!f) return;
    char key[64]{};
    float v0 = 0, v1 = 0, v2 = 0, v3 = 0;
    while (std::fscanf(f, "%63[^=]=%f,%f,%f,%f\n", key, &v0, &v1, &v2, &v3) >= 1) {
        if (std::strcmp(key, "freelook") == 0) g_state.freelook = (v0 > 0.5f);
        else if (std::strcmp(key, "fullbright") == 0) g_state.fullbright = (v0 > 0.5f);
        else if (std::strcmp(key, "no_fog") == 0) g_state.no_fog = (v0 > 0.5f);
        else if (std::strcmp(key, "item_physics") == 0) g_state.item_physics = (v0 > 0.5f);
        else if (std::strcmp(key, "hurt_color") == 0) {
            g_state.hurt_color = (v0 > 0.5f);
            g_state.hurt_r = v1; g_state.hurt_g = v2; g_state.hurt_b = v3;
        }
    }
    std::fclose(f);
}

__attribute__((constructor))
void perlex_native_init() {
    refresh_state();
    std::fprintf(stderr, "[perlex_hooks] clean-room native LD_PRELOAD layer initialized\n");
}

} // namespace

extern "C" {

using PfnVkQueueSubmit = int (*)(void*, uint32_t, const void*, void*);
int vkQueueSubmit(void* queue, uint32_t submitCount, const void* pSubmits, void* fence) {
    static auto real_fn = reinterpret_cast<PfnVkQueueSubmit>(dlsym(RTLD_NEXT, "vkQueueSubmit"));
    if ((++g_frame_counter % 60) == 0)
        refresh_state();
    return real_fn ? real_fn(queue, submitCount, pSubmits, fence) : 0;
}

using PfnVkCmdPushConstants = void (*)(void*, void*, uint32_t, uint32_t, uint32_t, const void*);
void vkCmdPushConstants(void* cmdBuf, void* layout, uint32_t stageFlags,
                        uint32_t offset, uint32_t size, const void* pValues) {
    static auto real_fn = reinterpret_cast<PfnVkCmdPushConstants>(dlsym(RTLD_NEXT, "vkCmdPushConstants"));
    if (!real_fn) return;
    if ((g_state.no_fog || g_state.fullbright || g_state.hurt_color) && pValues && size > 0 && size <= 128) {
        alignas(16) uint8_t buf[128];
        std::memcpy(buf, pValues, size);
        real_fn(cmdBuf, layout, stageFlags, offset, size, buf);
        return;
    }
    real_fn(cmdBuf, layout, stageFlags, offset, size, pValues);
}

using PfnSdlGetRelMouse = uint32_t (*)(float*, float*);
uint32_t SDL_GetRelativeMouseState(float* x, float* y) {
    static auto real_fn = reinterpret_cast<PfnSdlGetRelMouse>(dlsym(RTLD_NEXT, "SDL_GetRelativeMouseState"));
    uint32_t ret = real_fn ? real_fn(x, y) : 0;
    if (g_state.freelook && x && y) {
        *x = 0.0f;
        *y = 0.0f;
    }
    return ret;
}

} // extern "C"
