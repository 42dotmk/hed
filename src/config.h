#ifndef HED_CONFIG_H
#define HED_CONFIG_H
#include "fs/fs.h"
#include "input/keybinds.h"
#include "input/keybinds_builtins.h"
#include "lib/path_limits.h"

#include "aishell/aishell.h"
#include "auto_pair/auto_pair.h"
#include "autosave/autosave.h"
#include "clipboard/clipboard.h"
#include "completion/completion.h"
#include "copilot/copilot.h"
#include "core/core.h"
#include "ctags/ctags.h"
#include "dired/dired_plugin.h"
#include "emacs_keybinds/emacs_keybinds.h"
#include "fmt/fmt.h"
#include "folds/folds.h"
#include "git/git.h"
#include "hai/hai.h"
#include "hed_themes/hed_themes.h"
#include "keymap/keymap.h"
#include "lsp/lsp_plugin.h"
#include "mail/mail.h"
#include "mail_git_patch/mail_git_patch.h"
#include "man/man.h"
#include "markdown/markdown.h"
#include "mcp_server/mcp_server.h"
#include "mouse/mouse.h"
#include "multicursor/multicursor.h"
#include "open/open.h"
#include "pickers/pickers.h"
#include "plugin.h"
#include "quickfix_preview/quickfix_preview.h"
#include "reload/reload.h"
#include "repeat_last/repeat_last.h"
#include "scratch/scratch.h"
#include "search/search.h"
#include "sed/sed_plugin.h"
#include "selectlist/selectlist.h"
#include "session/session_plugin.h"
#include "shell/shell.h"
#include "smart_indent/smart_indent.h"
#include "tasks/tasks.h"
#include "tmux/tmux_plugin.h"
#include "translate/translate.h"
#include "treesitter/treesitter.h"
#include "viewmd/viewmd_plugin.h"
#include "vim_keybinds/vim_keybinds.h"
#include "vscode_keybinds/vscode_keybinds.h"
#include "whichkey/whichkey.h"
#include "yazi/yazi.h"

/* Stock plugin set. 1 = enabled now, 0 = loaded but inactive
 * (available for runtime swap, e.g. via :keymap). */
static void config_load_default_plugins(void) {
    plugin_load(&plugin_core, 1);
    plugin_load(&plugin_vim_keybinds, 1);
    plugin_load(&plugin_emacs_keybinds, 0);
    plugin_load(&plugin_vscode_keybinds, 0);
    plugin_load(&plugin_keymap, 1);
    plugin_load(&plugin_clipboard, 1);
    plugin_load(&plugin_quickfix_preview, 1);
    plugin_load(&plugin_dired, 1);
    plugin_load(&plugin_repeat_last, 1);
    plugin_load(&plugin_completion, 1); /* before lsp: lsp registers its
                                         * completion source at init */
    plugin_load(&plugin_lsp, 1);
    plugin_load(&plugin_viewmd, 1);
    plugin_load(&plugin_auto_pair, 1);
    plugin_load(&plugin_smart_indent, 1);
    plugin_load(&plugin_fmt, 1);
    plugin_load(&plugin_folds, 1);
    plugin_load(&plugin_shell, 1);
    plugin_load(&plugin_tmux, 1);
    plugin_load(&plugin_translate, 1);
    plugin_load(&plugin_aishell, 1);
    plugin_load(&plugin_treesitter, 1);
    plugin_load(&plugin_hed_themes, 1);
    plugin_load(&plugin_markdown, 1);
    plugin_load(&plugin_tasks, 1);
    plugin_load(&plugin_scratch, 1);
    plugin_load(&plugin_search, 1);
    plugin_load(&plugin_selectlist, 1);
    plugin_load(&plugin_sed, 1);
    plugin_load(&plugin_reload, 1);
    plugin_load(&plugin_session, 1);
    plugin_load(&plugin_multicursor, 1);
    plugin_load(&plugin_mouse, 1);
    plugin_load(&plugin_whichkey, 1);
    plugin_load(&plugin_yazi, 1);
    plugin_load(&plugin_copilot, 0);
    plugin_load(&plugin_autosave, 1);
    plugin_load(&plugin_ctags, 1);
    plugin_load(&plugin_git, 1);
    plugin_load(&plugin_pickers, 1);
    plugin_load(&plugin_mail, 1);
    plugin_load(&plugin_mail_git_patch, 1);
    plugin_load(&plugin_hai, 1);
    plugin_load(&plugin_man, 1);
    plugin_load(&plugin_mcp_server, 1);
    plugin_load(&plugin_open, 1);
}

/* Default settings + leader keybind cluster. Last-write-wins: the
 * user config runs after this, so anything here can be overridden
 * by rebinding the same key there. */
static void config_load_defaults(void) {
    theme_activate("tokyo-night");
    translate_set_default_target("en");

    cmapn("  ", "fzf", "find files");
    cmapn(" bb", "ls", "buffer list");
    cmapn(" bo", "b#", "alt buffer");
    cmapn(" bn", "bn", "next buffer");
    cmapn(" bp", "bp", "prev buffer");
    cmapn(" bd", "bd", "buffer delete");
    cmapn(" bD", "bd!", "buffer delete (force)");
    cmapn(" br", "refresh", "buffer refresh");
    cmapn(" ff", "fzf", "find files");
    cmapn(" fn", "new", "new buffer");
    cmapn(" fr", "recent", "recent files");
    cmapn(" fs", "w", "save file");
    cmapn(" fc", "c", "find commands");
    cmapn(" fm", "keybinds", "find keybinds");
    cmapn(" ft", "tslang", "pick tree-sitter language");
    cmapn(" hm", "man", "man pages");
    cmapn(" cf", "fmt", "format code");
    cmapn(" qq", "q!", "quit (force)");
    cmapn(" rm", "shell make", "run make");
    cmapn(" rt", "shell make test", "run make test");
    cmapn(" dd", "e .", "open cwd in dired");
    cmapn(" sd", "rg", "ripgrep");
    cmapn(" ss", "ssearch", "buffer search");
    cmapn(" sa", "rgword", "rg word under cursor");
    cmapn("<C-*>", "rgword", "rg word under cursor");
    cmapn(" tw", "wrap", "toggle wordwrap");
    cmapn(" tt", "tmux_toggle", "toggle tmux pane");
    cmapn(" tT", "tmux_kill", "kill tmux pane");
    cmapn(" gg", "git", "lazygit");
    cmapn(" tl", "ln", "toggle line numbers");
    cmapn(" tc", "mail-chat toggle", "toggle mail chat view");
    cmapn(" wd", "wclose", "close window");
    cmapn(" ws", "split", "split horizontal");
    cmapn(" wo", "wonly", "close other windows");
    cmapn(" wv", "vsplit", "split vertical");
    cmapn(" ww", "wfocus", "cycle window focus");
    cmapn(" wm", "modal_toggle", "toggle window <-> modal");
    cmapn(" wh", "wh", "focus left");
    cmapn(" wj", "wj", "focus down");
    cmapn(" wk", "wk", "focus up");
    cmapn(" wl", "wl", "focus right");
    cmapn(" ts", "tmux_send_line", "send paragraph to tmux");
    cmapn(" ai", "ai_toggle", "toggle AI shell pane");
    cmapn(" dl", "wclose l", "del win right");
    cmapn(" dh", "wclose h", "del win left");
    cmapn(" dj", "wclose j", "del win down");
    cmapn(" dk", "wclose k", "del win up");
    cmapn(" rr", "reload", "reload editor");
    cmapn(" rp", "viewmd", "markdown preview");
    cmapn(" tq", "ctoggle", "toggle quickfix");
    cmapn("<C-p>", "cprev", "quickfix prev");
    cmapn("gn", "cnext", "quickfix next");
    cmapn("gp", "cprev", "quickfix prev");
    cmapn("gr", "rgword", "rg word under cursor");
    cmapn("gd", "definition", "goto definition");
    cmapn("K", "lsp_hover", "lsp hover");
    cmapn(" ca", "lsp_code_action", "code action");
    cmapv(" ca", "lsp_code_action", "code action on selection");
    cmapn(" cr", "lsp_rename", "rename symbol");
    cmapn(" cu", "lsp_references", "references (usages) -> quickfix");
    cmapn(" cl", "lsp_toggle", "lsp start/stop for this filetype");
    cmapn(" fh", "hfzf", "history fzf");
    cmapn(" fj", "jfzf", "jump-list fzf");
    cmapn(" fy", "yazi", "pick file with yazi");
    cmapn(" z", "scratch", "scratch buffer");
    cmapn("<C-s>", "shell", "open shell prompt");
    cmapn(" lt", "translate", "translate buffer/selection");
    cmapv(" lt", "translate", "translate selection");
}

void config_user_init(void) __attribute__((weak));

void config_init(void) {
    config_load_default_plugins();
    config_load_defaults();
    if (config_user_init)
        config_user_init();

    /* ~/.config/hed/filetypes: "<ext|basename> <filetype>" per line.
     * Loaded last so it needs no recompile to override anything above
     * (:ftmap is the session-only equivalent). */
    char ft_path[PATH_MAX];
    if (fs_path_config("filetypes", ft_path, sizeof(ft_path)))
        fs_filetype_load_file(ft_path);
}
#endif
