#include "lsp_hooks.h"
#include "hed.h"
#include "lsp.h"

static void lsp_hook_buffer_open(HookBufferEvent *event) {
    if (event)
        lsp_on_buffer_open(event->buf);
}

static void lsp_hook_buffer_close(HookBufferEvent *event) {
    if (event)
        lsp_on_buffer_close(event->buf);
}

static void lsp_hook_buffer_save(HookBufferEvent *event) {
    if (event)
        lsp_on_buffer_save(event->buf);
}

/* Sync when leaving INSERT mode — batches all edits into one didChange
 * (requests made mid-insert sync on demand via lsp_sync_document). */
static void lsp_hook_mode_change(const HookModeEvent *event) {
    if (!event)
        return;
    if (event->old_mode == MODE_INSERT && event->new_mode == MODE_NORMAL) {
        Buffer *buf = buf_cur();
        if (buf)
            lsp_sync_document(buf);
    }
}

void lsp_hooks_init(void) {
    /* Mode -1: `:e`, `:w`, `:bd` run in command mode, and edits applied
     * from a server response open files in whatever mode the user is
     * in — a MODE_NORMAL filter would silently skip the didOpen. */
    hook_register_buffer(HOOK_BUFFER_OPEN, -1, "*", lsp_hook_buffer_open);
    hook_register_buffer(HOOK_BUFFER_CLOSE, -1, "*", lsp_hook_buffer_close);
    hook_register_buffer(HOOK_BUFFER_SAVE, -1, "*", lsp_hook_buffer_save);
    hook_register_mode(HOOK_MODE_CHANGE, lsp_hook_mode_change);
}
