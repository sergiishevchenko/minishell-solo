# Redirections

Redirections change stdin/stdout of a command **when it runs**. Targets live on
`t_node.redirs` as a linked list of `t_redir`. Heredoc bodies are collected
earlier; other ops open files at apply time.

**Files:** `src/exec/redirs.c`  
**Entry:** `apply_redirs(t_shell *sh, t_redir *redir)` — from
`exec_builtin_parent`, `run_cmd_child`, or bonus `exec_subshell`.  
**Related:** [heredoc.md](heredoc.md), [expand.md](expand.md),
[executor.md](executor.md), [e_tok.md](e_tok.md).

---

## Place in the pipeline

```text
parse  →  attach T_IN / T_OUT / T_APPEND / T_HEREDOC on N_CMD (or N_SUBSHELL)
                │
                ▼
         read_heredocs   ← only T_HEREDOC: fill redir->fd
                │
                ▼
         exec … apply_redirs   ← open / dup2 for every redir in order
```

---

## User-facing behaviour

| Op | Token | Effect |
|----|-------|--------|
| `<` | `T_IN` | Open path read-only → stdin |
| `>` | `T_OUT` | Create/trunc (`0644`) → stdout |
| `>>` | `T_APPEND` | Create/append → stdout |
| `<<` | `T_HEREDOC` | `dup2` already-open `redir->fd` → stdin |

| Topic | Behaviour |
|-------|-----------|
| Order | Left to right; later ops override the same fd |
| Expand | Target goes through `expand_word` (quotes, `$`, glob*) |
| Ambiguous | 0 or 2+ fields after expand → `ambiguous redirect` |
| Open fail | `print_error(path, strerror)` → status 1 |
| Parent builtin | Fds saved with `dup` and restored after the builtin |
| Heredoc | No path expand here — fd was set in `read_heredocs` |

\* Glob on the target path only if bonus build expands `*`.

Examples:

```sh
echo hi > out          # trunc / create out
echo hi >> out         # append
cat < out
cat << EOF             # stdin from heredoc temp file
wc -l < f > out        # both applied in list order
```

---

## `apply_redirs` / `apply_one`

```text
for each redir in list:
  if T_HEREDOC:
      dup2(redir->fd, STDIN)
  else:
      expand_word(target) → exactly one field, else ambiguous
      open with flags for < / > / >>
      dup2(fd, STDIN or STDOUT)
      close(fd)
```

### `redir_path`

```text
expand_word(sh, redir->target, &fields)
  error        → return 1
  empty / next → "ambiguous redirect", clear fields, return 1
  else         → *path = fields->content; free list nodes only
```

### `open_redir`

| Type | Flags |
|------|-------|
| `T_IN` | `O_RDONLY` |
| `T_OUT` | `O_WRONLY \| O_CREAT \| O_TRUNC` |
| else (`T_APPEND`) | `O_WRONLY \| O_CREAT \| O_APPEND` |

Always `free(path)` after `open` (success or fail).

---

## Data on `t_redir`

```text
type     T_IN | T_OUT | T_APPEND | T_HEREDOC
target   raw word string (quotes may still be present) — unused at apply for <<
fd       for T_HEREDOC: read fd after read_heredocs; else unused until open
next     next redirection
```
