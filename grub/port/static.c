/* Static module platform for the Alpha EFI bring-up.
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include <grub/command.h>
#include <grub/dl.h>
#include <grub/misc.h>
grub_dl_t grub_dl_head;
void grub_register_exported_symbols(void) {}
#define BUILTINS(X) X(normal) X(fat) X(ls) X(cat) X(echo) X(sleep) X(test) X(boot) X(terminal)
#define DECL(name) extern void grub_##name##_init(void);
BUILTINS(DECL)
struct builtin {
    const char *name;
    void (*init)(void);
    struct grub_dl module;
    int loaded;
};
#define ITEM(name) {#name, grub_##name##_init, {0}, 0},
static struct builtin modules[] = {BUILTINS(ITEM)};
grub_dl_t grub_dl_load(const char *name)
{
    for (unsigned i = 0; i < ARRAY_SIZE(modules); i++) {
        struct builtin *b = &modules[i];
        if (grub_strcmp(name, b->name))
            continue;
        if (!b->loaded) {
            b->loaded = 1;
            b->module.name = (char *)b->name;
            b->module.ref_count = 1;
            b->init();
        }
        return &b->module;
    }
    grub_error(GRUB_ERR_BAD_MODULE, "module `%s' is not built in", name);
    return 0;
}
grub_dl_t grub_dl_load_file(const char *name)
{
    return grub_dl_load(name);
}
grub_dl_t grub_dl_load_core(void *address, grub_size_t size)
{
    (void)address;
    (void)size;
    return 0;
}
grub_dl_t grub_dl_load_core_noinit(void *address, grub_size_t size)
{
    return grub_dl_load_core(address, size);
}
int grub_dl_ref(grub_dl_t mod)
{
    return mod ? ++mod->ref_count : 0;
}
int grub_dl_unref(grub_dl_t mod)
{
    return mod ? --mod->ref_count : 0;
}
int grub_dl_ref_count(grub_dl_t mod)
{
    return mod ? mod->ref_count : 0;
}
int grub_dl_unload(grub_dl_t mod)
{
    (void)mod;
    return 0;
}

/* This static target currently has no message catalogs or network stack. */
void grub_gettext_reread_prefix(const char *val)
{
    (void)val;
}
grub_err_t grub_net_search_config_file(char *config)
{
    (void)config;
    return grub_error(GRUB_ERR_FILE_NOT_FOUND, "network configuration is unavailable");
}
