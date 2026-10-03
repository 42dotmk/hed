/* lsp plugin: activates LSP integration.
 *
 * Owns the full lifecycle: lsp_init (server table reset), lsp_hooks_init
 * (buffer/keypress/mode hooks), and the :lsp_* command surface.
 *
 * Implementation lives next to this file in lsp_impl.c, lsp_hooks.c,
 * and cmd_lsp.c. */

#include "lsp.h"
#include "cmd_lsp.h"
#include "hed.h"
#include "lsp_hooks.h"

static void lsp_plugin_deinit(void) { lsp_shutdown(); }

static int lsp_plugin_init(void) {
    lsp_init();
    lsp_hooks_init();
    lsp_completion_source_register();

    /* cmd_quit exits the process directly, so plugin deinit never runs
     * there — atexit covers it. lsp_shutdown is idempotent. */
    atexit(lsp_shutdown);

    cmd("lsp_start", cmd_lsp_start, "spawn an LSP server (auto-detects from filetype)");
    cmd("lsp_connect", cmd_lsp_connect, "connect to a running LSP server");
    cmd("lsp_disconnect", cmd_lsp_disconnect, "disconnect LSP server");
    cmd("lsp_toggle", cmd_lsp_toggle, "start or stop the server for the buffer's filetype");
    cmd("lsp_status", cmd_lsp_status, "show LSP server status");
    cmd("lsp_autostart", cmd_lsp_autostart, "auto-start servers on buffer open (default off)");
    cmd("lsp_hover", cmd_lsp_hover, "LSP hover info");
    cmd("lsp_hover_close", cmd_lsp_hover_close, "close the hover popup");
    /* Insert-mode twins keep q / <Esc> working under the modeless
     * keymaps; the buffer is read-only, so nothing is lost. */
    cmapn_ft(LSP_HOVER_FT, "q", "lsp_hover_close", "close hover");
    cmapn_ft(LSP_HOVER_FT, "<Esc>", "lsp_hover_close", "close hover");
    cmapi_ft(LSP_HOVER_FT, "q", "lsp_hover_close", "close hover");
    cmapi_ft(LSP_HOVER_FT, "<Esc>", "lsp_hover_close", "close hover");
    cmd("lsp_definition", cmd_lsp_definition, "LSP goto definition");
    cmd("lsp_diagnostics", cmd_lsp_diagnostics, "list LSP diagnostics in quickfix");
    cmd("lsp_code_action", cmd_lsp_code_action, "pick a code action for the cursor/selection ([kind] filters)");
    cmd("lsp_rename", cmd_lsp_rename, "rename symbol under cursor [new_name]");
    cmd("lsp_format", cmd_lsp_format, "format document (or selection) via LSP");
    cmd("lsp_references", cmd_lsp_references, "references to symbol under cursor -> quickfix");

    return 0;
}

const Plugin plugin_lsp = {
    .name = "lsp",
    .desc = "LSP client integration",
    .init = lsp_plugin_init,
    .deinit = lsp_plugin_deinit,
};
