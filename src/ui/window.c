#include "assert.h"
#include "buf/buf_helpers.h"
#include "editor.h"
#include "lib/safe_string.h"
#include "ui/winmodal.h"
#include "ui/wlayout.h"

/* Monotonic id source — ids are never reused, so a Buffer's stashed
 * cursor sets can detect that their window is gone. */
static int next_window_id = 0;

static int window_new_id(void) { return ++next_window_id; }

void windows_init(void) {
    arrput(E.windows, ((Window){0}));
    E.current_window = 0;
    E.window_layout = 0;
    E.windows[0].id = window_new_id();
    E.windows[0].top = 1;
    E.windows[0].left = 1;
    E.windows[0].height = E.screen_rows; /* content rows (set in ed_init) */
    E.windows[0].width = E.screen_cols;
    E.windows[0].buffer_index = E.current_buffer;
    E.windows[0].focus = 1;
    E.windows[0].is_quickfix = 0;
    E.windows[0].is_modal = 0;
    E.windows[0].visible = 1;
    E.windows[0].row_offset = 0;
    E.windows[0].col_offset = 0;
    E.windows[0].wrap = E.default_wrap;
    E.windows[0].cursor.x = 0;
    E.windows[0].cursor.y = 0;
    E.windows[0].gutter_mode = 0;
    E.windows[0].gutter_fixed_width = 0;
    E.windows[0].sel.type = SEL_NONE;
}

/* Update geometry for the single main window. (unused) */

Window *window_cur(void) {
    /* A focused modal takes priority; a nofocus modal (completion
     * menu) floats above the layout without capturing the cursor. */
    if (E.modal_window && E.modal_window->visible && E.modal_window->focus)
        return E.modal_window;

    if (arrlen(E.windows) == 0)
        return NULL;
    return &E.windows[E.current_window];
}

Window *window_find_by_id(int id) {
    if (id <= 0)
        return NULL;
    for (int i = 0; i < (int)arrlen(E.windows); i++) {
        if (E.windows[i].id == id)
            return &E.windows[i];
    }
    return NULL;
}

void win_attach_buf(Window *win, Buffer *buf) {
    if (!PTR_VALID(win) || !PTR_VALID(buf))
        return;
    /* Validate buf is actually from E.buffers array */
    if (buf < E.buffers || buf >= E.buffers + arrlen(E.buffers))
        return;
    int idx = (int)(buf - E.buffers);
    if (!BOUNDS_CHECK(idx, arrlen(E.buffers)))
        return; /* Extra safety check */
    /* The outgoing buffer's cursor set captures this window's position
     * before win->cursor is overwritten below. */
    if (BOUNDS_CHECK(win->buffer_index, arrlen(E.buffers)) && win->buffer_index != idx && win == window_cur())
        buf_cursor_sync_from_window(&E.buffers[win->buffer_index]);
    win->buffer_index = idx;
    buf_cursors_bind_window(buf, win);
    if (buf->cursor)
        win->cursor = *buf->cursor;
    if (win->focus) {
        E.current_buffer = idx;
    }
}

void win_clamp_cursor(Window *win, const Buffer *buf) {
    if (!win || !buf)
        return;
    if (buf->num_rows == 0) {
        win->cursor.y = 0;
        win->cursor.x = 0;
        return;
    }
    if (win->cursor.y >= buf->num_rows)
        win->cursor.y = buf->num_rows - 1;
    if (win->cursor.y < 0)
        win->cursor.y = 0;
    int len = (int)buf->rows[win->cursor.y].chars.len;
    if (win->cursor.x > len)
        win->cursor.x = len;
    if (win->cursor.x < 0)
        win->cursor.x = 0;
}

void windows_split_vertical(void) {
    WIN(win)
    int prev_idx = E.current_window;
    int new_idx = arrlen(E.windows);
    /* Copy before arrput: a realloc would invalidate `win` mid-append. */
    Window copy = *win;
    copy.id = window_new_id();
    arrput(E.windows, copy);

    E.windows[prev_idx].focus = 0;
    E.windows[new_idx].focus = 1;
    E.windows[new_idx].sel.type = SEL_NONE;
    E.current_window = new_idx;
    E.current_buffer = E.windows[new_idx].buffer_index;
    buf_cursors_bind_window(buf_cur(), &E.windows[new_idx]);

    if (!E.wlayout_root) {
        E.wlayout_root = wlayout_init_root(0);
    }
    WLayoutNode *leaf = wlayout_find_leaf_by_index(E.wlayout_root, new_idx == 0 ? 0 : E.current_window - 1);
    if (!leaf) {
        leaf = wlayout_find_leaf_by_index(E.wlayout_root, E.current_window);
    }
    if (!leaf) {
        leaf = E.wlayout_root;
    }
    WLayoutNode *base_leaf = wlayout_find_leaf_by_index(E.wlayout_root, prev_idx);
    if (!base_leaf)
        base_leaf = leaf;
    wlayout_split_leaf(base_leaf, WL_VERTICAL, new_idx);
}

void windows_split_horizontal(void) {
    WIN(win)
    int prev_idx = E.current_window;
    int new_idx = arrlen(E.windows);

    /* Copy before arrput: a realloc would invalidate `win` mid-append. */
    Window copy = *win;
    copy.id = window_new_id();
    arrput(E.windows, copy);
    E.windows[prev_idx].focus = 0;
    E.windows[new_idx].focus = 1;
    E.windows[new_idx].sel.type = SEL_NONE;
    E.current_window = new_idx;
    E.current_buffer = E.windows[new_idx].buffer_index;
    buf_cursors_bind_window(buf_cur(), &E.windows[new_idx]);
    if (!E.wlayout_root) {
        E.wlayout_root = wlayout_init_root(0);
    }

    WLayoutNode *base_leaf = wlayout_find_leaf_by_index(E.wlayout_root, prev_idx);
    if (!base_leaf)
        base_leaf = E.wlayout_root;
    wlayout_split_leaf(base_leaf, WL_HORIZONTAL, new_idx);
}

void windows_focus_next(void) {
    if (arrlen(E.windows) <= 1)
        return;
    E.windows[E.current_window].focus = 0;
    E.current_window = (E.current_window + 1) % arrlen(E.windows);
    E.windows[E.current_window].focus = 1;
    /* Sync current buffer with focused window */
    E.current_buffer = E.windows[E.current_window].buffer_index;
    buf_cursors_bind_window(buf_cur(), &E.windows[E.current_window]);
}

static void windows_focus_set(int idx) {
    if (!BOUNDS_CHECK(idx, arrlen(E.windows)))
        return;
    for (int i = 0; i < (int)arrlen(E.windows); i++) {
        E.windows[i].focus = 0;
    }
    E.current_window = idx;
    E.windows[idx].focus = 1;
    E.current_buffer = E.windows[idx].buffer_index;
    buf_cursors_bind_window(buf_cur(), &E.windows[idx]);
}

void windows_focus_index(int idx) { windows_focus_set(idx); }

/* Find neighbor window index in a given direction relative to current.
 * dir: 0=left, 1=right, 2=up, 3=down. Returns -1 if none. */
static int windows_find_neighbor(int dir) {
    if (arrlen(E.windows) <= 1)
        return -1;
    if (!BOUNDS_CHECK(E.current_window, arrlen(E.windows)))
        return -1;
    Window *cur = &E.windows[E.current_window];

    int cur_top = cur->top;
    int cur_left = cur->left;
    int cur_bottom = cur->top + cur->height - 1;
    int cur_right = cur->left + cur->width - 1;

    int best = -1;
    int best_metric = 0;

    for (int i = 0; i < (int)arrlen(E.windows); i++) {
        if (i == E.current_window)
            continue;
        Window *w = &E.windows[i];
        int w_top = w->top;
        int w_left = w->left;
        int w_bottom = w->top + w->height - 1;
        int w_right = w->left + w->width - 1;

        if (dir == 0) { /* left */
            /* Must be strictly left and vertically overlapping */
            if (w_right >= cur_left)
                continue;
            if (w_bottom < cur_top || w_top > cur_bottom)
                continue;
            int dist = cur_left - w_right;
            if (best < 0 || dist < best_metric) {
                best = i;
                best_metric = dist;
            }
        } else if (dir == 1) { /* right */
            if (w_left <= cur_right)
                continue;
            if (w_bottom < cur_top || w_top > cur_bottom)
                continue;
            int dist = w_left - cur_right;
            if (best < 0 || dist < best_metric) {
                best = i;
                best_metric = dist;
            }
        } else if (dir == 2) { /* up */
            if (w_bottom >= cur_top)
                continue;
            if (w_right < cur_left || w_left > cur_right)
                continue;
            int dist = cur_top - w_bottom;
            if (best < 0 || dist < best_metric) {
                best = i;
                best_metric = dist;
            }
        } else if (dir == 3) { /* down */
            if (w_top <= cur_bottom)
                continue;
            if (w_right < cur_left || w_left > cur_right)
                continue;
            int dist = w_top - cur_bottom;
            if (best < 0 || dist < best_metric) {
                best = i;
                best_metric = dist;
            }
        }
    }

    return best;
}

void windows_focus_left(void) {
    int idx = windows_find_neighbor(0);
    if (idx >= 0) {
        windows_focus_set(idx);
    } else {
        ed_set_status_message("no window left");
    }
}

void windows_focus_right(void) {
    int idx = windows_find_neighbor(1);
    if (idx >= 0) {
        windows_focus_set(idx);
    } else {
        ed_set_status_message("no window right");
    }
}

void windows_focus_up(void) {
    int idx = windows_find_neighbor(2);
    if (idx >= 0) {
        windows_focus_set(idx);
    } else {
        ed_set_status_message("no window up");
    }
}

void windows_focus_down(void) {
    int idx = windows_find_neighbor(3);
    if (idx >= 0) {
        windows_focus_set(idx);
    } else {
        ed_set_status_message("no window down");
    }
}

void windows_close_current(void) {
    if (winmodal_is_shown()) {
        Window *modal = winmodal_current();
        int idx = modal->focus ? modal->buffer_index : -1;
        winmodal_destroy(modal);
        /* An unnamed buffer that lived only in the modal (a popup) has
         * no window to come back to; buf_close keeps it if modified. */
        if (BOUNDS_CHECK(idx, arrlen(E.buffers)) && !E.buffers[idx].filename) {
            for (int i = 0; i < (int)arrlen(E.windows); i++)
                if (E.windows[i].buffer_index == idx)
                    return;
            buf_close(idx);
        }
        return;
    }
    if (arrlen(E.windows) <= 1) {
        ed_set_status_message("only one window");
        return;
    }
    int idx = E.current_window;
    /* Update layout tree first */
    if (E.wlayout_root) {
        E.wlayout_root = wlayout_close_leaf(E.wlayout_root, idx);
    }
    arrdel(E.windows, idx);
    if (E.wlayout_root)
        wlayout_reindex_after_close(E.wlayout_root, idx);
    if (E.current_window >= (int)arrlen(E.windows))
        E.current_window = arrlen(E.windows) - 1;
    /* Focus the resulting window */
    for (int i = 0; i < (int)arrlen(E.windows); i++)
        E.windows[i].focus = 0;
    if (E.current_window >= 0) {
        E.windows[E.current_window].focus = 1;
        E.current_buffer = E.windows[E.current_window].buffer_index;
        buf_cursors_bind_window(buf_cur(), &E.windows[E.current_window]);
    }
    ed_set_status_message("closed window (%d remaining)", arrlen(E.windows));
}
