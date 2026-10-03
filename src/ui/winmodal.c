#include "ui/winmodal.h"
#include "editor.h"
#include "lib/safe_string.h"
#include <stdlib.h>

Window *winmodal_create(int x, int y, int width, int height) {
    /* Allocate a new modal window */
    Window *modal = malloc(sizeof(Window));
    if (!modal)
        return NULL;

    /* Calculate centered position if requested */
    if (x == -1) {
        x = (E.screen_cols - width) / 2;
        if (x < 1)
            x = 1;
    }
    if (y == -1) {
        y = (E.screen_rows - height) / 2;
        if (y < 1)
            y = 1;
    }

    /* Ensure modal fits on screen */
    if (x + width > E.screen_cols)
        x = E.screen_cols - width;
    if (y + height > E.screen_rows)
        y = E.screen_rows - height;
    if (x < 1)
        x = 1;
    if (y < 1)
        y = 1;

    /* Initialize window fields */
    modal->id = 0; /* modals carry no per-(buffer,window) cursor set */
    modal->left = x;
    modal->top = y;
    modal->width = width;
    modal->height = height;
    modal->buffer_index = -1; /* No buffer attached by default */
    modal->focus = 0;
    modal->is_quickfix = 0;
    modal->is_modal = 1; /* Mark as modal */
    modal->visible = 0;  /* Hidden by default */
    modal->wrap = 0;
    modal->row_offset = 0;
    modal->col_offset = 0;
    modal->cursor.x = 0;
    modal->cursor.y = 0;
    modal->gutter_mode = 0;
    modal->gutter_fixed_width = 0;
    modal->sel.type = SEL_NONE;
    modal->sel.anchor_y = 0;
    modal->sel.anchor_x = 0;
    modal->sel.anchor_rx = 0;

    return modal;
}

Window *winmodal_create_anchored(int anchor_x, int anchor_y, int width, int height, WModalAnchor prefer) {
    /* win_draw_modal_border paints OUTSIDE the modal's rectangle (at
     * top-1 / bottom+1), so leave one extra row between the anchor and
     * the content — otherwise the border overwrites the anchor row,
     * i.e. the very line the user is typing on. */
    int below_y = anchor_y + 2;
    int space_below = E.screen_rows - below_y + 1; /* rows from below_y inclusive */
    int space_above = anchor_y - 2;                /* rows above anchor_y, sans border */

    int place_below;
    if (prefer == WMODAL_ABOVE) {
        place_below = (space_above < height && space_below > space_above);
    } else if (prefer == WMODAL_BELOW) {
        place_below = !(space_below < height && space_above > space_below);
    } else { /* WMODAL_AUTO */
        place_below = (space_below >= space_above);
    }

    int y;
    if (place_below) {
        y = below_y;
        int avail = E.screen_rows - y + 1;
        if (avail < 1) {
            y = E.screen_rows;
            avail = 1;
        }
        if (height > avail)
            height = avail;
    } else {
        if (height > space_above)
            height = space_above > 0 ? space_above : 1;
        y = anchor_y - 1 - height;
        if (y < 1)
            y = 1;
    }
    if (height < 1)
        height = 1;

    return winmodal_create(anchor_x, y, width, height);
}

void winmodal_show(Window *modal) {
    if (!modal || !modal->is_modal)
        return;

    /* Hide any currently shown modal */
    if (E.modal_window && E.modal_window != modal) {
        winmodal_hide(E.modal_window);
    }

    /* Show this modal */
    modal->visible = 1;
    modal->focus = 1;
    E.modal_window = modal;
}

void winmodal_show_nofocus(Window *modal) {
    if (!modal || !modal->is_modal)
        return;

    if (E.modal_window && E.modal_window != modal) {
        winmodal_hide(E.modal_window);
    }

    /* Visible but unfocused: window_cur() keeps returning the text
     * window, so editing and the hardware cursor stay in the buffer
     * while the popup floats above it. */
    modal->visible = 1;
    modal->focus = 0;
    E.modal_window = modal;
}

void winmodal_show_interactive(Window *modal) {
    if (!modal || !modal->is_modal)
        return;
    winmodal_show(modal);
    if (BOUNDS_CHECK(modal->buffer_index, arrlen(E.buffers)))
        E.current_buffer = modal->buffer_index;
}

void winmodal_hide(Window *modal) {
    if (!modal || !modal->is_modal)
        return;

    int had_focus = modal->visible && modal->focus;
    modal->visible = 0;
    modal->focus = 0;

    /* Clear the global modal reference if this was the current modal */
    if (E.modal_window == modal) {
        E.modal_window = NULL;
    }

    /* An interactive modal made its buffer current; the layout window
     * that regains focus takes the current buffer back. */
    if (had_focus && E.current_buffer == modal->buffer_index && arrlen(E.windows) > 0) {
        int idx = E.windows[E.current_window].buffer_index;
        if (BOUNDS_CHECK(idx, arrlen(E.buffers)))
            E.current_buffer = idx;
    }
}

void winmodal_destroy(Window *modal) {
    if (!modal)
        return;

    /* Hide the modal first */
    if (modal->visible) {
        winmodal_hide(modal);
    }

    /* Free the modal */
    free(modal);
}

int winmodal_is_shown(void) { return E.modal_window != NULL && E.modal_window->visible; }

Window *winmodal_current(void) {
    if (E.modal_window && E.modal_window->visible)
        return E.modal_window;
    return NULL;
}

Window *winmodal_from_current(void) {
    if (arrlen(E.windows) == 0 || winmodal_is_shown())
        return NULL;

    Window *modal = malloc(sizeof(Window));
    if (!modal)
        return NULL;

    /* Copy all window state */
    *modal = E.windows[E.current_window];
    modal->id = 0; /* modals carry no per-(buffer,window) cursor set */

    /* Resize modal to half screen size and center it */
    int width = E.screen_cols / 2;
    int height = E.screen_rows / 2;

    /* Ensure minimum size */
    if (width < 10)
        width = 10;
    if (height < 5)
        height = 5;

    modal->width = width;
    modal->height = height;

    modal->left = (E.screen_cols - width) / 2;
    if (modal->left < 1)
        modal->left = 1;

    modal->top = (E.screen_rows - height) / 2;
    if (modal->top < 1)
        modal->top = 1;

    /* Mark as modal */
    modal->is_modal = 1;
    modal->is_quickfix = 0;
    modal->visible = 0; /* Hidden by default, caller should show it */
    modal->focus = 0;

    /* The buffer moves into the modal, so its layout window goes away —
     * except the last one: the layout always keeps a window. */
    if (arrlen(E.windows) > 1)
        windows_close_current();

    return modal;
}

void winmodal_to_layout(Window *modal) {
    if (!modal || !modal->is_modal || arrlen(E.windows) == 0)
        return;

    Window state = *modal;
    winmodal_destroy(modal);
    if (!BOUNDS_CHECK(state.buffer_index, arrlen(E.buffers)))
        return;

    /* A modal made from the only window left that window showing the
     * buffer — reuse it. Anything else gets a split of its own. */
    if (E.windows[E.current_window].buffer_index != state.buffer_index) {
        windows_split_horizontal();
        win_attach_buf(&E.windows[E.current_window], &E.buffers[state.buffer_index]);
    }

    Window *win = &E.windows[E.current_window];
    win->cursor = state.cursor;
    win->row_offset = state.row_offset;
    win->col_offset = state.col_offset;
    win->wrap = state.wrap;
    win->sel = state.sel;
    win->gutter_mode = state.gutter_mode;
    win->gutter_fixed_width = state.gutter_fixed_width;
    E.current_buffer = state.buffer_index;
}
