# Bonus: `&&` `||` `()` and real glob

Bonus build (`make bonus`) swaps in `src/bonus/*` instead of `src/mandatory/*`.
Shared code (shell, lexer core, parser helpers, heredoc, expand, exec, builtins,
env) stays the same.

**Files:** `src/bonus/lexer_ops_bonus.c`, `parser_line_bonus.c`,
`exec_node_bonus.c`, `glob_bonus.c`, `glob_utils_bonus.c`  
**Related:** [globs.md](globs.md), [e_ntype.md](e_ntype.md), [e_tok.md](e_tok.md),
[executor.md](executor.md), [parser.md](parser.md).

---

## What changes vs mandatory

| Piece | Mandatory | Bonus |
|-------|-----------|-------|
| Lexer ops | no `&&` `\|\|` `()` | `T_AND` `T_OR` `T_LPAREN` `T_RPAREN` |
| `parse_line` | thin → pipeline only | chain `N_AND` / `N_OR` |
| `parse_command` | `parse_simple` only | `(…)` → `N_SUBSHELL` |
| `exec_node` | pipe vs command | + logic + subshell |
| `expand_glob` | restore `*` | match filenames |

---

## Parsing

### Precedence (tight → loose)

```text
( ) redirections words
        │
        ▼
      |  pipelines          parse_pipeline
        │
        ▼
   &&  ||  between pipelines   parse_line
```

`false && echo x || echo y`:

```text
              N_OR
             /    \
         N_AND    N_CMD (echo y)
        /     \
   N_CMD     N_CMD
   false     echo x
```

Built left-associatively: each new `&&`/`||` wraps previous `left`, new
pipeline becomes `right`.

### Subshell `( … )`

```text
parse_command sees T_LPAREN
  → N_SUBSHELL
  → left = parse_line(…)
  → expect T_RPAREN
  → optional redirections on the subshell node itself
```

Example: `(ls | wc) > out` — redirs hang on `N_SUBSHELL`, applied in the
forked child before running `left`.

---

## Execution

### `exec_logic` (`N_AND` / `N_OR`)

```text
status = exec_node(left)
sh->status = status
if g_signal == SIGINT → stop (do not run right)
if (AND && status == 0) || (OR && status != 0)
    status = exec_node(right)
return status
```

Short-circuit like bash: `false && …` skips right; `true || …` skips right.

### `exec_subshell` (`N_SUBSHELL`)

```text
fork
  child: in_child=1, signals exec(1)
         apply_redirs(node->redirs)
         child_exit(exec_node(left))
parent: wait_child
```

Env/cwd changes inside the subshell do not affect the parent.

---

## Glob

See [globs.md](globs.md). Bonus `expand_glob` expands unquoted `GLOB_MARK`
patterns against `.` (no `/` in pattern); no match → restore literal `*`.
