#include <stdlib.h>
#include <string.h>
#include <port/runtime.h>

#define REL(n) extern void n##_ObjectSetup(void); \
    extern char __start_rel_data_##n[] __attribute__((weak)), __stop_rel_data_##n[] __attribute__((weak)), \
                __start_rel_bss_##n[] __attribute__((weak)), __stop_rel_bss_##n[] __attribute__((weak));
#include "xrel_list.h"
#undef REL

static struct Rel { const char *name; void (*setup)(void); char *d, *de, *b, *be; void *saved; } rels[] = {
#define REL(n) { #n, n##_ObjectSetup, __start_rel_data_##n, __stop_rel_data_##n, \
                 __start_rel_bss_##n, __stop_rel_bss_##n, NULL },
#include "xrel_list.h"
#undef REL
};

void (*xenon_rel_load(const char *file))(void)
{
    const char *base = strrchr(file, '/');
    base = base ? base + 1 : file;
    size_t len = strcspn(base, ".");
    for (size_t i = 0; i < sizeof(rels) / sizeof(rels[0]); i++) {
        struct Rel *r = &rels[i];
        if (strlen(r->name) != len || strncmp(r->name, base, len) != 0) continue;
        size_t n = r->de - r->d;
        if (r->saved) memcpy(r->d, r->saved, n);
        else if (n) {
            r->saved = malloc(n);
            if (!r->saved) return NULL;
            memcpy(r->saved, r->d, n);
        }
        if (r->be > r->b) memset(r->b, 0, r->be - r->b);
        partyboard_log_line("[PB] REL %s", r->name);
        return r->setup;
    }
    partyboard_log_line("[PB] REL unknown %s", base);
    return NULL;
}
