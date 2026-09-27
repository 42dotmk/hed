/* mail plugin: hml-backed mail reader.
 *
 * :mail               open mail list (default query: tag:inbox)
 * :mail-chat [on|off] chat-style thread view (c in a thread toggles)
 * :mail-refresh       clear filter and reload
 * :mail-filter [q]    filter by extra query terms (prompt if no args)
 * :mail-query [q]     replace the base query entirely
 * :mail-sync          run the sync command + hml new, then reload
 * :mail-tags          open the sidebar on the tag list
 *
 * Inside a mail list buffer:
 *   <CR>  open the selected thread
 *   /     open filter prompt
 *   r     refresh (clear filter)
 *   R     sync (sync command + hml new)
 *   b     mailbox sidebar (views / tags / folders)
 *   t     same, cursor on the tag list
 *
 * Override base query or sync command in config.c:
 *   mail_set_query("tag:inbox AND NOT tag:muted");
 *   mail_set_sync_cmd("mbsync -a");                 default: hml recv */

#include "mail.h"
#include "hed.h"
#include "mail_internal.h"
#include <stdlib.h>
#include <string.h>

static void cmd_mail(const char *args) {
    (void)args;
    mail_open_list();
    ed_render_frame();
}

static void cmd_mail_refresh(const char *args) {
    (void)args;
    mail_set_filter("");
    mail_open_list();
    ed_render_frame();
}
static void cmd_mail_filter(const char *args) {
    if (args && *args) {
        mail_set_filter(args);
        mail_open_list();
    } else {
        mail_filter_prompt();
    }
}

static void cmd_mail_query(const char *args) {
    if (args && *args) {
        mail_set_query(args);
        mail_set_filter("");
        mail_open_list();
    } else {
        ed_set_status_message("mail-query: %s", mail_get_query());
    }
}

static void cmd_mail_sync(const char *args) {
    (void)args;
    mail_sync();
}

static void cmd_mail_tag(const char *args) { mail_apply_tags(args); }

static void cmd_mail_tag_all(const char *args) { mail_apply_tags_query(args); }

static void cmd_mail_compose(const char *args) {
    (void)args;
    mail_compose();
}

static void cmd_mail_send(const char *args) {
    (void)args;
    mail_send_current();
}

static void cmd_mail_mailbox(const char *args) {
    if (args && *args) {
        mail_set_mailbox(args);
        mail_open_list();
    } else {
        const char *m = mail_get_mailbox();
        ed_set_status_message("mail-mailbox: %s", m && *m ? m : "(all)");
    }
}

static void cmd_mail_mailboxes(const char *args) {
    (void)args;
    mail_open_mailboxes();
    ed_render_frame();
}

static void cmd_mail_tags(const char *args) {
    (void)args;
    mail_open_tags();
    ed_render_frame();
}

/* Filetype-scoped commands backing the buffer-local keys. */
static void cmd_mail_open_entry(const char *args) {
    (void)args;
    mail_handle_enter();
}
static void cmd_mail_read(const char *args) {
    (void)args;
    mail_apply_tags("-unread");
    buf_move_cursor_key(KEY_ARROW_DOWN);
}
static void cmd_mail_select_mailbox(const char *args) {
    (void)args;
    mail_handle_mailbox_enter();
}

static void cmd_mail_delete(const char *args) {
    (void)args;
    mail_apply_tags("+deleted -unread -inbox");
}

static void cmd_mail_reply(const char *args) {
    (void)args;
    mail_reply(0);
}
static void cmd_mail_reply_all(const char *args) {
    (void)args;
    mail_reply(1);
}
static void cmd_mail_forward(const char *args) {
    (void)args;
    mail_forward();
}
static void cmd_mail_forward_eml(const char *args) {
    (void)args;
    mail_forward_eml();
}
static void cmd_mail_open_html(const char *args) {
    (void)args;
    mail_open_html();
}

static void cmd_mail_attach(const char *args) {
    /* Forms:
     *   :mail-attach                  → open (multi fzf if >1) from the
     *                                   message under the cursor
     *   :mail-attach all              → same, over the whole thread
     *   :mail-attach <n>              → open attachment n (1-based, as
     *                                   numbered in the Attachments: line)
     *   :mail-attach save [dir]       → save (multi fzf if >1) to dir
     *                                   (default ~/Downloads)
     *   :mail-attach save all [dir]   → same, over the whole thread
     *   :mail-attach save <n> [dir]   → save attachment n to dir
     */
    int id = MAIL_ATT_CURSOR;
    const char *dest = NULL;
    int saving = 0;

    char verb[16];
    const char *p = args_skip_ws(args_next_token(args, verb, sizeof(verb)));

    if (strcmp(verb, "save") == 0) {
        saving = 1;
        /* Optional id (digits) or "all", then optional dir. */
        if (*p >= '0' && *p <= '9') {
            char num[16];
            p = args_skip_ws(args_next_token(p, num, sizeof(num)));
            id = atoi(num);
        } else if (strncmp(p, "all", 3) == 0 && (p[3] == '\0' || p[3] == ' ')) {
            p = args_skip_ws(p + 3);
            id = MAIL_ATT_ALL;
        }
        dest = *p ? p : "~/Downloads";
    } else if (strcmp(verb, "all") == 0) {
        id = MAIL_ATT_ALL;
    } else if (verb[0]) {
        id = atoi(verb);
    }

    mail_attach_action(id, saving ? dest : NULL);
}

static void cmd_mail_attach_add(const char *args) {
    const char *p = args ? args : "";
    while (*p == ' ')
        p++;
    mail_attach_add(*p ? p : NULL);
}

static void cmd_mail_chat(const char *args) { mail_chat_view(args); }

static void cmd_mail_headers(const char *args) { mail_headers_view(args); }

static void cmd_mail_quote(const char *args) { mail_quote_cmd(args); }

static void cmd_mail_reply_inline(const char *args) {
    (void)args;
    mail_reply_inline();
}
static void cmd_mail_reply_inline_send(const char *args) {
    (void)args;
    mail_reply_inline_send();
}
static void cmd_mail_reply_inline_cancel(const char *args) {
    (void)args;
    mail_reply_inline_cancel();
}

static void cmd_mail_thread_refresh(const char *args) {
    (void)args;
    mail_thread_refresh();
    ed_render_frame();
}

static void cmd_mail_next(const char *args) {
    (void)args;
    mail_next_message();
}
static void cmd_mail_prev(const char *args) {
    (void)args;
    mail_prev_message();
}

/* Intercept "open this path" for the mail URI schemes: mailto: routes
 * to compose (makes `hed mailto:foo@bar?subject=Hi` work for desktop
 * mail-handler registration), mail://thread:… opens that thread view —
 * which is how captured mail links in markdown are followed with gf. */
static void mail_open_pre(HookBufferEvent *ev) {
    if (!ev || !ev->filename)
        return;
    if (strncmp(ev->filename, "mailto:", 7) == 0) {
        mail_compose_uri(ev->filename);
        ev->consumed = 1;
    } else if (strncmp(ev->filename, "mail://", 7) == 0) {
        mail_open_thread(ev->filename);
        ev->consumed = 1;
    }
}

static int mail_plugin_init(void) {
    cmd("mail", cmd_mail, "open the mail list");
    cmd("mail-refresh", cmd_mail_refresh, "clear filter and refresh mail list");
    cmd("mail-filter", cmd_mail_filter, "filter mail (appended to base query)");
    cmd("mail-query", cmd_mail_query, "set base mail query");
    cmd("mail-sync", cmd_mail_sync,
        "run the sync command + hml new, then refresh");
    cmd("mail-tag", cmd_mail_tag, "apply tags to thread under cursor");
    cmd("mail-tag-all", cmd_mail_tag_all,
        "apply tags to every thread in the current query");
    cmd("mail-compose", cmd_mail_compose, "open a new compose buffer");
    cmd("mail-send", cmd_mail_send, "send the current compose buffer");
    cmd("mail-mailbox", cmd_mail_mailbox,
        "scope listing to a subquery (empty = all)");
    cmd("mail-mailboxes", cmd_mail_mailboxes, "open the mailbox sidebar");
    cmd("mail-tags", cmd_mail_tags, "open the mailbox sidebar on the tag list");
    cmd("mail-delete", cmd_mail_delete,
        "mark thread(s) under cursor/selection as deleted");
    cmd("mail-reply", cmd_mail_reply,
        "reply to the message being viewed (sender only)");
    cmd("mail-reply-all", cmd_mail_reply_all,
        "reply-all to the message being viewed");
    cmd("mail-forward", cmd_mail_forward,
        "forward the message under the cursor (inline + its attachments)");
    cmd("mail-forward-eml", cmd_mail_forward_eml,
        "forward the message under the cursor verbatim as a .eml attachment");
    cmd("mail-open-html", cmd_mail_open_html,
        "open the viewed message's HTML body in the system browser");
    cmd("mail-attach", cmd_mail_attach,
        "open/save attachment(s) of the message under the cursor (no args: "
        "open, fzf multi-pick if >1; [n]; 'all'; 'save [n|all] [dir]')");
    cmd("mail-attach-add", cmd_mail_attach_add,
        "attach file(s) to the compose buffer ([path]; no arg: fzf "
        "multi-pick)");
    cmd("mail-thread-refresh", cmd_mail_thread_refresh,
        "re-render the thread being read (it may have grown)");
    cmd("mail-quote", cmd_mail_quote,
        "replies quote the message: on|off|auto|toggle (auto: quoted in "
        "the full view, not in the chat view)");
    cmd("mail-chat", cmd_mail_chat,
        "chat-style thread view: on|off|toggle (oldest first, quotes and "
        "signatures stripped)");
    cmd("mail-headers", cmd_mail_headers,
        "every header of each message in the full view: on|off|toggle");

    cmd_ft("mail", "mail-open", cmd_mail_open_entry,
           "open the thread under the cursor");
    cmd_ft("mail", "mail-read", cmd_mail_read,
           "mark thread(s) read and advance");
    cmd_ft("mail-mailboxes", "mail-select", cmd_mail_select_mailbox,
           "select this mailbox/view");
    cmd_ft("mail-message", "mail-write", cmd_mail_reply_inline,
           "reply here, under the conversation");
    cmd_ft("mail-message", "mail-write-send", cmd_mail_reply_inline_send,
           "send the reply written below the conversation");
    cmd_ft("mail-message", "mail-write-cancel", cmd_mail_reply_inline_cancel,
           "discard the reply written below the conversation");
    cmd_ft("mail-message", "mail-next", cmd_mail_next,
           "open next message in list");
    cmd_ft("mail-message", "mail-prev", cmd_mail_prev,
           "open previous message in list");

    cmapn_ft("mail", "<CR>", "mail-open", "open selected thread");
    cmapn_ft("mail", "/", "mail-filter", "open filter prompt");
    cmapn_ft("mail", "r", "mail-refresh", "refresh (clear filter)");
    cmapn_ft("mail", "R", "mail-sync", "sync mail + hml new");
    cmapn_ft("mail", "<C-r>", "mail-read", "mark thread under cursor as read");
    cmapv_ft("mail", "<C-r>", "mail-read", "mark selected threads as read");
    cmapvl_ft("mail", "<C-r>", "mail-read", "mark selected threads as read");
    cmapn_ft("mail", "<C-S-r>", "mail-tag-all -unread",
             "mark all threads in current query as read");

    cmapn_ft("mail", "b", "mail-mailboxes", "open mailbox sidebar");
    cmapn_ft("mail", "t", "mail-tags", "pick a tag to view");
    cmapn_ft("mail", "C", "mail-compose", "start a new compose buffer");
    cmapn_ft("mail", "D", "mail-delete", "mark thread under cursor as deleted");
    cmapv_ft("mail", "D", "mail-delete", "mark selected threads as deleted");
    cmapvl_ft("mail", "D", "mail-delete", "mark selected threads as deleted");

    cmapn_ft("mail-mailboxes", "<CR>", "mail-select", "select this mailbox");

    cmapn_ft("mail-message", "r", "mail-reply", "reply to this message");
    cmapn_ft("mail-message", "R", "mail-reply-all",
             "reply-all to this message");
    cmapn_ft("mail-message", "f", "mail-forward", "forward this message");
    cmapn_ft("mail-message", "F", "mail-forward-eml",
             "forward this message verbatim as .eml");
    cmapn_ft("mail-message", "o", "mail-open-html",
             "open HTML body in system browser");
    cmapn_ft("mail-message", "a", "mail-attach",
             "open attachment (1: direct; many: fzf multi-pick)");
    cmapn_ft("mail-message", "A", "mail-attach save",
             "save attachment(s) to ~/Downloads (fzf multi-pick if >1)");
    cmapn_ft("mail-message", "c", "mail-chat toggle",
             "toggle chat-style thread view");
    cmapn_ft("mail-message", "C", "mail-headers toggle",
             "toggle showing every header (full view)");
    /* Type where the conversation ends: i (or a) opens the reply box,
     * C-c C-c sends it, C-c C-k throws it away. Insert mode too — the
     * box lands you there. */
    cmapn_ft("mail-message", "i", "mail-write", "reply here");
    cmapn_ft("mail-message", "a", "mail-write", "reply here");
    cmapn_ft("mail-message", "<C-c><C-c>", "mail-write-send", "send the reply");
    cmapi_ft("mail-message", "<C-c><C-c>", "mail-write-send", "send the reply");
    cmapn_ft("mail-message", "<C-c><C-k>", "mail-write-cancel",
             "discard the reply");
    cmapi_ft("mail-message", "<C-c><C-k>", "mail-write-cancel",
             "discard the reply");
    cmapn_ft("mail-message", "<C-r>", "mail-thread-refresh",
             "re-read this thread (it may have grown)");
    cmapn_ft("mail-message", "<C-n>", "mail-next", "open next message in list");
    cmapn_ft("mail-message", "<C-p>", "mail-prev",
             "open previous message in list");

    /* Compose buffer: C-c C-c sends (mutt / Emacs message-mode
     * convention), C-c C-a attaches. Registered for both normal and
     * insert mode since compose lands the user in insert. */
    cmapn_ft("mail-compose", "<C-c><C-c>", "mail-send", "send this message");
    cmapi_ft("mail-compose", "<C-c><C-c>", "mail-send", "send this message");
    cmapn_ft("mail-compose", "<C-c><C-a>", "mail-attach-add",
             "attach file(s) via fzf");
    cmapi_ft("mail-compose", "<C-c><C-a>", "mail-attach-add",
             "attach file(s) via fzf");

    /* Mode wildcard (-1): :e runs while still in command mode, and the
     * interception must work from gf (normal) and :e alike. */
    hook_register_buffer(HOOK_BUFFER_OPEN_PRE, -1, "*", mail_open_pre);

    mail_register_render_hooks();
    mail_complete_register();

    /* q closes the current mail buffer in normal mode, for any of the
     * mail filetypes (list, message, mailbox sidebar, compose). */
    cmapn_ft("mail", "q", "bd", "close mail buffer");
    cmapn_ft("mail-message", "q", "bd", "close mail buffer");
    cmapn_ft("mail-mailboxes", "q", "bd", "close mailbox sidebar");
    cmapn_ft("mail-compose", "q", "bd", "close compose buffer");

    return 0;
}

const Plugin plugin_mail = {
    .name = "mail",
    .desc = "hml-backed mail reader (search, tags, show, reply, send)",
    .init = mail_plugin_init,
    .deinit = NULL,
};
