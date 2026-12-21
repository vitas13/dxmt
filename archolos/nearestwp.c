#include <windows.h>
#include <stdio.h>
#include <string.h>

#define TARGET ((unsigned char *)0x007AD660)

#define TARGET_SIZE 0x8D
#define TARGET_HASH 0xd3953156e8feb58cull

static volatile LONG calls;

__attribute__((fastcall)) static void *
nearest_waypoint(void *net, const float *pos) {
    void **node = *(void ***)((char *)net + 0x30);
    void *best = NULL;
    float best_dist = 3.40282347e+38f;
    float px = pos[0], py = pos[1], pz = pos[2];
    calls++;
    while (node) {
        char *wp = (char *)node[1];
        node = (void **)node[2];
        float dx = *(float *)(wp + 0x44) - px;
        float dy = *(float *)(wp + 0x48) - py;
        float dz = *(float *)(wp + 0x4c) - pz;
        double d = (double)__builtin_fabsf(dz) + (double)__builtin_fabsf(dy) + (double)__builtin_fabsf(dx);
        if (d < (double)best_dist) {
            best_dist = (float)d;
            best = wp;
        }
    }
    return best;
}

static void
note(const char *text) {
    char path[MAX_PATH];
    DWORD n = GetModuleFileNameA(NULL, path, sizeof path);
    if (!n || n >= sizeof path - 24)
        return;
    char *slash = strrchr(path, '\\');
    if (!slash)
        return;
    strcpy(slash + 1, "ArcholosNearestWP.log");
    FILE *f = fopen(path, "a");
    if (!f)
        return;
    fprintf(f, "%s\n", text);
    fclose(f);
}

static void
apply(void) {
    if ((unsigned char *)GetModuleHandleA(NULL) != (unsigned char *)0x00400000) {
        note("NearestWaypoint: skipped, the game is not loaded at 0x400000");
        return;
    }
    MEMORY_BASIC_INFORMATION mbi;
    if (!VirtualQuery(TARGET, &mbi, sizeof mbi) || mbi.State != MEM_COMMIT ||
        (unsigned char *)mbi.BaseAddress + mbi.RegionSize < TARGET + TARGET_SIZE) {
        note("NearestWaypoint: skipped, the address is not mapped");
        return;
    }
    unsigned long long hash = 0xcbf29ce484222325ull;
    for (unsigned i = 0; i < TARGET_SIZE; i++) {
        hash ^= TARGET[i];
        hash *= 0x100000001b3ull;
    }
    if (hash != TARGET_HASH) {
        note("NearestWaypoint: skipped, the game's code differs from Gothic II 2.6 (fix) or is already hooked");
        return;
    }
    DWORD old = 0;
    if (!VirtualProtect(TARGET, 5, PAGE_EXECUTE_READWRITE, &old)) {
        note("NearestWaypoint: skipped, the code page cannot be made writable");
        return;
    }
    LONG rel = (LONG)((unsigned char *)nearest_waypoint - (TARGET + 5));
    TARGET[0] = 0xE9;
    memcpy(TARGET + 1, &rel, 4);
    VirtualProtect(TARGET, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), TARGET, 5);
    note("NearestWaypoint: applied (zCWayNet::GetNearestWaypoint on SSE2 instead of x87, same list walk)");
}

BOOL WINAPI
DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(instance);
        apply();
    } else if (reason == DLL_PROCESS_DETACH) {
        char line[96];
        snprintf(line, sizeof line, "NearestWaypoint: %ld calls in this session", (long)calls);
        note(line);
    }
    return TRUE;
}
