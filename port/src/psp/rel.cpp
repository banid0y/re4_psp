// PSP port: static REL "linking". The game still reads each module's REL image out of its data archive (player,
// weapon, enemy, room files) and hands the header to DLL_Link; on the PSP every module is already linked into the
// program (port/tools/build.py), so the link only finds the module by its id and points the header's prolog /
// epilog / unresolved at the linked copies. The header comes from the disc (big-endian): the id is accepted in either
// byte order until the data converter writes little-endian archives.
#include "types.h"
#include <dolphin/os/OSModule.h>
#include "rel_table.h"

extern "C" void OSReport(const char *fmt, ...);

static u32 bswap(u32 v) { return (v >> 24) | ((v >> 8) & 0xFF00) | ((v << 8) & 0xFF0000) | (v << 24); }

static const Re4RelEntry *find(u32 id)
{
    for (const Re4RelEntry *e = re4_rel_table; e->name; e++) {
        if (e->id == id) {
            return e;
        }
    }
    return 0;
}

extern "C" int re4_rel_link(OSModuleHeader *m, void *bss)
{
    (void)bss;
    u32 id = m->info.id;
    const Re4RelEntry *e = find(id);
    if (!e) {
        e = find(bswap(id));
    }
    if (!e) {
        OSReport("re4_rel_link: unknown module id %u (0x%08x)\n", (unsigned)id, (unsigned)id);
        return 0;
    }
    m->info.id = e->id;
    m->prolog = (u32)e->prolog;
    m->epilog = (u32)e->epilog;
    m->unresolved = (u32)e->unresolved;
    m->bssSize = 0;  // the module's bss lives in the program
    OSReport("re4_rel_link: %s (id %u)\n", e->name, (unsigned)e->id);
    return 1;
}

// The PS2-only modules (Separate Ways enemies, Ada's weapons) have no REL image in their converted archive: a static header by name, 0 = not linked in.
extern "C" OSModuleHeader *re4_rel_stub(const char *name)
{
    static OSModuleHeader hdr[24];   // one per module, kept: the epilog is read from it at the release
    for (const Re4RelEntry *e = re4_rel_table; e->name; e++) {
        const char *a = e->name, *b = name;
        while (*a && *a == *b) a++, b++;
        if (*a == *b) {
            for (int i = 0; i < 24; i++) {
                OSModuleHeader *h = &hdr[i];
                if (h->info.id == 0 || h->info.id == (u32) e->id) {
                    __builtin_memset(h, 0, sizeof(*h));
                    h->info.id = e->id;
                    return h;
                }
            }
        }
    }
    OSReport("re4_rel_stub: no module %s\n", name);
    return 0;
}

extern "C" int re4_rel_unlink(OSModuleHeader *m)
{
    (void)m;
    return 1;
}
