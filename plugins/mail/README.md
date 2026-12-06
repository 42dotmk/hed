# mail

An hml-backed mail reader for hed. Sync with a configurable
command (`hml recv` by default; `mbsync` works too), index with
`hml new`, browse threads in a list buffer, read messages in a clean
rendered view, reply / forward / send via `msmtp` (or any sendmail-
compatible binary that reads RFC 822 on stdin).

## Requirements

- `hml` — sync, search index, tagging (read/flagged state is mirrored into
  the maildir and pushed to the server on the next sync), message
  extraction, reply templates
- `hml` or `mbsync` (optional) — `:mail-sync` (see `mail_set_sync_cmd`)
- `msmtp` or compatible (optional) — `:mail-send`
- `w3m` or `lynx` (optional) — HTML-only message rendering

## Buffers

| Buffer | Filetype | Filename |
|---|---|---|
| Mail list | `mail` | `mail://list` |
| Message view | `mail-message` | `mail://<thread-id>` |
| Mailbox sidebar | `mail-mailboxes` | `mail://mailboxes` |
| Compose | `mail-compose` | `mail://compose-<n>` |

`mail://thread:…` names are also openable from outside the plugin: the
open-intercept hook routes `:e mail://thread:…` and `gf` on such a
target (e.g. in a markdown link captured with the tasks plugin's
`:task_capture`) to the thread view, whether or not the thread is in
the current listing. `mailto:` URIs route to compose the same way.

## Commands

| Command | Action |
|---|---|
| `:mail` | Open / refresh the mail list |
| `:mail-refresh` | Clear extra filter and reload |
| `:mail-query <q>` | Replace the base query (e.g. `tag:inbox`) |
| `:mail-filter [q]` | Append a filter to the base query (prompts if empty) |
| `:mail-mailbox [q]` | Scope listing to `folder:…` / `path:…` (empty = all) |
| `:mail-mailboxes` | Open the mailbox sidebar (saved views + tags + accounts/folders) |
| `:mail-tags` | Open the same sidebar with the cursor on the tag list |
| `:mail-sync` | Run the sync command then `hml new` (async), then reload |
| `:mail-tag <±tags>` | Apply tags to thread under cursor (or visual selection) |
| `:mail-tag-all <±tags>` | Apply tags to every thread in the current query |
| `:mail-delete` | Shorthand for `+deleted -unread -inbox` on the current thread |
| `:mail-compose` | Open a fresh compose buffer |
| `:mail-send` | Send the current compose/reply/forward buffer |
| `:mail-reply` / `:mail-reply-all` | Reply to the message under the cursor |
| `:mail-forward` | Forward the message under the cursor inline, with its attachments re-attached |
| `:mail-forward-eml` | Forward the message under the cursor verbatim, as one `.eml` (`message/rfc822`) attachment |
| `:mail-open-html` | Open the viewed message's HTML body in the system browser |
| `:mail-thread-refresh` | Re-render the thread being read (it may have grown) |
| `:mail-quote [on\|off\|auto\|toggle]` | Whether a reply starts with the message quoted under it. `auto` (the default) follows the view: quoted in the full view, not in the chat view |
| `:mail-chat [on\|off\|toggle]` | Switch the thread view between chat style (the default; see below) and the full headers; re-renders the viewed thread. Session-wide |
| `:mail-headers [on\|off\|toggle]` | Show every header of each message in the full view (fetched with `hml show --format=raw`), not only From/To/Cc/Subject/Date; turning it on leaves the chat view. Session-wide |
| `:mail-attach [n\|all]` | Open attachment(s) of the message under the cursor (whole thread with `all`, or when that message has none) — single auto-opens; many → fzf multi-pick (Tab to select, `<C-a>` for all). `n` is the 1-based number shown in the `Attachments:` line |
| `:mail-attach save [n\|all] [dir]` | Save attachment(s) instead of opening. `dir` defaults to `~/Downloads`; created if missing |
| `:mail-attach-export [dir]` | Save every attachment of the message under the cursor (whole thread when that message has none) — no picker. `dir` defaults to `~/Downloads` |
| `:mail-attach-add [path]` | Attach file(s) to the current compose buffer. With `path` (~ expanded) it is attached directly; without, an fzf multi-pick over project files (Tab to select) |

Tag tokens without a leading `+`/`-` get `+` prefixed, so
`:mail-tag work important` is equivalent to `:mail-tag +work +important`.

## Keybinds

### In the mail list (`mail` filetype)

| Key | Action |
|---|---|
| `<CR>` | Open the selected thread |
| `/` | Filter prompt |
| `r` | Refresh (clears filter) |
| `R` | Sync (sync command + `hml new`) |
| `<C-r>` | Mark thread(s) under cursor / selection as read |
| `<C-S-r>` | Mark every thread in the current query as read |
| `D` | Mark thread(s) as deleted |
| `b` | Open mailbox sidebar |
| `t` | Open mailbox sidebar on the tag list |
| `q` | Close the mail list |

### In the message view (`mail-message` filetype)

| Key | Action |
|---|---|
| `r` / `R` | Reply / Reply-all to the message under the cursor |
| `f` | Forward the message under the cursor (inline + its attachments) |
| `F` | Forward the message under the cursor verbatim as a `.eml` attachment |
| `a` | Open attachment(s) of the message under the cursor — auto if one, fzf multi-pick if many |
| `A` | Save every attachment of the message under the cursor to `~/Downloads` (`:mail-attach-export`, no picker) |
| `o` | Open the message's HTML body in the system browser |
| `c` | Toggle between the chat view and the full headers |
| `C` | Toggle showing every header of each message (Received, Message-ID, List-*, Content-Type…) — the full view, with the block from `hml show --format=raw` |
| `i` | Reply here: a box under the conversation |
| `<C-c><C-c>` | Send what is in the box |
| `<C-c><C-k>` | Discard it |
| `<C-r>` | Re-read the thread — for one still growing while you read it |
| `q` | Close the message |

### In the mailbox sidebar (`mail-mailboxes` filetype)

| Key | Action |
|---|---|
| `<CR>` | Select the highlighted view / folder |
| `q` | Close the sidebar |

### In the compose buffer (`mail-compose` filetype)

| Key | Action |
|---|---|
| `<C-c><C-c>` | Send (same as `:mail-send`) — works in normal and insert mode |
| `<C-c><C-a>` | Attach file(s) via fzf (same as `:mail-attach-add`) |
| `q` | Close the compose buffer (normal mode) |

Addresses complete on the `To:`, `Cc:` and `Bcc:` headers (and their
folded continuation lines) through the `completion` plugin: typing a
name or part of an address — or `Ctrl-Space` after a comma — asks
`hml address` for the matching correspondents, people you have written
to first. `Tab`/`Enter` inserts the whole `Name <address>` mailbox.
The query runs async and a newer one kills the one in flight.

## The reply box

In a thread, `i` opens a box under the last message:

```
● Alice Smith — 18 May 2026 10:14
Hi Bob, here are the notes.

──── reply to alice@example.com ─── C-c C-c sends, C-c C-k discards ────
one question about slide 3
```

The headers come from `hml reply` — `To:`, `In-Reply-To`, `References`,
so it threads like any reply — and the quote is skipped: the
conversation is already above the box. `C-c C-c` sends it through the
configured send command, exactly as `:mail-send` does for a compose
buffer, then re-reads the thread so your message is simply there.
`C-c C-k` throws it away.

The box is addressed to the other party: the newest message that is
not yours. When the whole thread is your own — you wrote and nobody
has answered yet — it answers your own last message but keeps writing
to whoever that went to. `mail_set_from` says which address is yours;
`mail_add_self` adds the others (a second account, or a bus address
like `user@hai`, which the hai plugin registers for itself).

Nothing is saved anywhere: the rows are the plugin's own rendering, so
an accidental edit above the divider disappears with the next render.

## Message rendering

`mail_parse.{c,h}` consumes the output of `hml show --format=text` (notmuch's text framing)
and produces a clean per-message section:

```
From:    Alice <alice@example.com>
To:      bob@example.com
Cc:      team@example.com
Subject: Quarterly review
Date:    Tue, 18 May 2026 10:14:00 +0200
Attachments:  [2] notes.pdf  [3] chart.png

<body>
```

- Headers are normalized to the columns shown above; missing fields
  are simply omitted. Those five are all `hml show --format=text`
  carries; `:mail-headers on` (`C`) fetches each message's raw header
  block (`--format=raw`) and puts every header there instead, one
  line each, folded lines joined, in the message's own order
  (`mail_render_all_headers`). Turning it on leaves the chat view.
- The `Attachments:` line appears right below `Date:` only when the
  message has attachments. Each entry is `[<n>] <name>` where `n` is
  a 1-based number that is unique across the whole thread (MIME
  part ids restart per message, so they can't address an attachment
  unambiguously) — it's what `:mail-attach <n>` takes.
- Multi-message threads render every message as its own section with
  a horizontal-rule divider between them.
- The body always prefers `text/plain` if present. When only HTML is
  available, it is piped through `w3m -dump -T text/html` (or `lynx`
  if w3m is missing) with link numbering on — anchors render as
  `[1]`, `[2]`, … with the URL list appended under `References:`.
  With neither available, a placeholder line is shown. Either way,
  `o` / `:mail-open-html` opens the real HTML in the system browser.
- `\fmessage{`, `\fheader{`, `\fpart{` and the other framing
  markers never reach the buffer — but inside a text part they are
  body, not framing. A mail may quote the output of `hml show`
  verbatim (a hai tool result usually does); hml doubles the leading
  form feed of such a line so it cannot pass for a marker of the
  stream, and the render takes the second one back off. Without that
  the quoted mail read as messages of the thread, which in the chat
  view sorted them by their own dates — to the top, years early.

Bodies are handed to the markdown grammar (when the treesitter plugin
is in the build): headings, emphasis, lists, links and fenced code
blocks get their colours, and a fenced block is highlighted in the
language its fence names — ```` ```sh ```` through bash's grammar,
```` ```json ```` through JSON's, by tree-sitter injection. Mail's own
spans sit above that, so the headers, the quoted lines and the chat
view's sender lines keep their meaning.

The highlighter (`mail_msg_hl`) styles header keys, header values,
quoted lines (`>`), the `Attachments:` pseudo-header, and the
section divider.

### Chat view

How a thread opens, unless `mail_set_chat(0)` says otherwise —
a conversation rather than a stack of headers (`c`, or `:mail-chat`,
flips it back and forth):

```
Subject: Quarterly review

● Alice Smith — 18 May 2026 10:14
Hi Bob, here are the notes.

● You — 18 May 2026 11:02
Attachments:  [1] chart.png
Thanks — one question about slide 3.
```

- Messages run oldest-first, sorted by their `Date:` (hml's tree
  order breaks ties and stands in for unparseable dates), with the
  time shown in your local zone; the cursor starts on the newest one
  at the bottom.
- One header line per message: the sender's display name (`You` for
  the address set with `mail_set_from`) and the timestamp. `To:`/`Cc:`
  are not shown; the subject appears once at the top.
- Bodies lose everything that repeats the thread or says nothing:
  `>`-quoted lines and their `On … wrote:` attribution (wrapped ones
  too), the tail after an attribution when the mail has no `>` quotes
  (HTML replies rendered by w3m), Outlook `-----Original Message-----`
  / `_____` dividers and pasted `From:`/`Sent:`/`To:`/`Subject:`
  header blocks, forwarded-message banners, `-- ` signatures, a
  trailing signature block that opens with the sender's own name
  (mail-client-generated: name, title, company, phone, links), mobile
  `Sent from my …` footers and w3m's link list. Blank runs collapse
  to one. A message left with nothing shows `(quoted text only)`.
- Reply, forward, `a`/`A` and `o` work on the message under the cursor
  as in the full view. Inline forward copies the body *as shown*, so
  from the chat view it goes out stripped — switch back (`c`) or use
  `F` for a verbatim `.eml` forward.

The view is remembered for the session; a thread buffer reopened
after a toggle is re-rendered in the current view. `<space>tc` (the
leader toggle cluster in `src/config.h`) flips it from anywhere, so
the next thread you open comes up the same way. `mail_set_chat(0)`
in config starts in the full view instead.

## Configuration

All knobs live in `mail.h` and go in your user config
(`~/.config/hed/config.c`) or `src/config.h` after
`plugin_load(&plugin_mail, 1)`:

```c
#include "mail/mail.h"
...
plugin_load(&plugin_mail, 1);

mail_set_dir("/home/user/.mail");              /* maildir root        */
mail_set_query("tag:inbox AND NOT tag:muted"); /* default base query  */
mail_set_sync_cmd("mbsync personal");          /* default: "hml recv" */
mail_set_send_cmd("msmtp -t -a personal");     /* default: "msmtp -t" */
mail_set_from("Me <me@example.com>");          /* From: in compose    */
mail_set_chat(0);                              /* full headers, not chat */
mail_set_quote(1);                             /* always quote a reply   */
mail_add_self("me@work.example");              /* another address of mine */

/* Saved views shown at the top of the mailbox sidebar. */
mail_add_view("Unread",      "tag:unread");
mail_add_view("Today",       "date:today..");
mail_add_view("From boss",   "from:boss@example.com");
```

## Mailbox sidebar

`:mail-mailboxes` (or `b` from the list) scans `mail_get_dir()` and
shows:

- `[All mail]` — clears both the base query and the mailbox scope.
- `── Views ──` — every entry registered with `mail_add_view`. Selecting
  one sets the base query.
- `── Tags ──` — every tag in the hml index, as
  `<tag>  <unread>/<total>` (just `<total>` when nothing is unread).
  Selecting one sets the base query to `tag:<tag>`, so new tags
  created by hooks or `:mail-tag` show up here without any config.
  `t` from the list (or `:mail-tags`) opens the sidebar straight onto
  this section, on the active tag if the current query is one.
- `── Mailboxes ──` — accounts (top-level dirs under the maildir root)
  and their folders. Selecting one sets a `folder:…` or `path:…` scope
  that is ANDed with the base query.

Two layouts are supported: a single maildir (`~/.mail/cur,new`) or a
collection of accounts (`~/.mail/<account>/<folder>/cur,new`).

## Compose / reply / forward

`:mail-compose` opens a buffer pre-filled with `From:`, `To:`, `Cc:`,
`Subject:` and lands you in insert mode on the To: line. `:mail-send`
pipes the buffer (validated to have non-empty `To:` and `Subject:`) to
the configured send command via a temp file, so msmtp/sendmail still
inherit a controlling terminal for password prompts.

A thread buffer holds every message of the thread (newest first);
reply, forward and the attachment commands all act on **the message
under the cursor** — the renderer records where each message starts
(`MailRender.msgs`), and the cursor row picks one. The status line
names it (`message 2/5`) so you know what you answered or forwarded.

`:mail-reply` / `:mail-reply-all` use `hml reply -- id:<Message-ID>`
to generate the quoted draft; the configured `mail_set_from` (if any)
overrides the `From:` line produced by hml.

`:mail-forward` builds a clean compose: `From: <your address>`,
`To: ` (left empty for you to fill), `Cc: ` empty, and
`Subject: Fwd: <original>` (unless the source subject already starts
with `Fwd:`/`Fw:`). Below the blank line goes a
`---------- Forwarded message ----------` block with the original
`From` / `Date` / `Subject` / `To` / `Cc` headers and the body lines
copied straight out of the message buffer the user is reading. The
attachments of that message (only those) are extracted to a
per-forward `/tmp/hed-mail-fwd-…/` directory and listed as `Attach:`
pseudo-headers in the compose buffer; `:mail-send` consumes those at
send time and emits a real `multipart/mixed` MIME message (text body
part + base64-encoded attachment parts, with mime type sniffed via
the `file` command, falling back to `application/octet-stream`).

`:mail-forward-eml` (`F`) forwards the original as it is: the raw
message (`hml show --format=raw`) is written to `<subject>.eml` in
the same kind of temp dir and attached as the single `Attach:` line,
with an empty body for your note. `:mail-send` recognises the `.eml`
suffix and emits that part as `message/rfc822` with an 8bit transfer
encoding (RFC 2046 forbids base64 there), copying the file through
verbatim — HTML, inline images and attachments arrive exactly as the
original had them. This is the one to use when the inline rendering
would lose something.

You can delete `Attach:` lines from the compose to drop individual
attachments, or add new `Attach: /path/to/file` lines anywhere in the
header block to attach extra files. `:mail-attach-add [path]` (or
`<C-c><C-a>`) does that for you: with a path it validates and inserts
the line; without one it opens an fzf multi-pick over project files.
Without any `Attach:` headers, `:mail-send` produces a plain-text
RFC 822 message exactly as before.

`<C-c><C-c>` in the compose buffer sends directly (the mutt / Emacs
message-mode convention), equivalent to `:mail-send`.

## Attachments

Attachments are detected at parse time from the `hml show` text stream —
no second pass over the buffer. `:mail-attach` (or `a` in a message
buffer) extracts each part with
`hml show --part=<part> --format=raw` into a private temp dir
(keeping the real filename, whose extension picks the opener) and
opens it via the `open` plugin. The candidates are the attachments of
the message under the cursor; `:mail-attach all` widens that to the
whole thread (as does a message without attachments of its own). With
multiple candidates, an fzf picker shows `[n] name` for each part —
`Tab` toggles a row, `<C-a>` selects all; every picked part is opened.
The numbers are thread-wide, so you can still bypass the picker by
passing an explicit one (`:mail-attach 3`) from anywhere in the thread.

`:mail-attach save [n] [dir]` goes through the same picker but writes
the picked parts into `dir` (default `~/Downloads`, created if needed)
instead of opening them. `:mail-attach-export [dir]` (or `A` in a
message buffer) skips the picker and saves every candidate.

## Source layout

```
plugins/mail/
├── mail.c          # plugin entry, commands, keybinds
├── mail.h          # public configuration API
├── mail_internal.h # cross-file plumbing between the .c files
├── mail_impl.c     # query, list/sidebar/message buffers, highlighter
├── mail_parse.{c,h}# show text → clean display lines + attachments
└── mail_send.c     # compose / send / reply / forward
```
