# Builtins

Builtins are commands implemented **inside** minishell. They do not go through
`PATH` / `execve`. Some must run in the **parent** shell so they can change
cwd, env, or exit the process (`cd`, `export`, `unset`, `exit`).

**Files:** `src/builtin/*.c`  
**Entry:** `is_builtin` / `run_builtin` — called from `exec_command` (parent) or
`run_cmd_child` (pipeline / forked path).  
**Related:** [executor.md](executor.md), [expand.md](expand.md),
[envs.md](envs.md), [structs.md](structs.md).

---

## Place in the pipeline

```text
exec_command
   expand_args → sh->argv
        │
        ├─ is_builtin (or empty argv) ──▶ exec_builtin_parent
        │                                    dup stdin/stdout
        │                                    apply_redirs
        │                                    run_builtin
        │                                    restore fds
        │
        └─ else ──▶ fork → run_cmd_child
                              │
                              └─ if builtin in pipe: run_builtin in child
                                 (env/cwd changes do NOT affect parent)
```

---

## Dispatch

```c
is_builtin(name)   // echo cd pwd export unset env exit
run_builtin(sh, argv)  // switch on argv[0]
```

| Command | Function | Needs `t_shell`? |
|---------|----------|------------------|
| `echo` | `builtin_echo` | no |
| `cd` | `builtin_cd` | yes (env / PWD) |
| `pwd` | `builtin_pwd` | yes |
| `export` | `builtin_export` | yes |
| `unset` | `builtin_unset` | yes |
| `env` | `builtin_env` | yes |
| `exit` | `builtin_exit` | yes |

---

## Per-command behaviour

### `echo`

- Leading args that are `-n`, `-nn`, `-nnn`, … (only `n` after `-`) suppress
  the trailing newline.
- Remaining args joined with a single space, then written to stdout.

### `cd`

- No arg → `$HOME` (error if unset).
- More than one path arg → `too many arguments`.
- Uses `logical_path` first (symlink-friendly `PWD`), falls back to `chdir(path)`
  + `getcwd`.
- Updates `OLDPWD` from old `PWD`, then sets `PWD`.

### `pwd`

- Prefers logical `$PWD` when it still names the same directory as `.`.
- Else `getcwd`; if that fails, prints `$PWD` if present.

### `export`

- No args → sorted `declare -x` style list (`print_export`).
- `NAME` alone → create key with **no value** (shows in export, not in `env`).
- `NAME=value` → set / replace.
- `NAME+=value` → append to existing value (or set if missing).
- Invalid identifier → error, status 1; other args still processed.

### `unset`

- Removes each valid name from `t_env`.
- Invalid identifier → error; continues with the rest.

### `env`

- Prints `key=value` for entries that **have** a value.
- Any argument → bash-like `No such file or directory`, status **127**.

### `exit`

- Interactive parent prints cyan `exit`.
- No arg → last `sh->status`.
- Non-numeric arg → message, exit code **2**.
- Too many args → error, **does not** exit, returns 1.
- Otherwise `child_exit(sh, code)` (cleans up and `_exit` / exit).

---

## Identifiers

`is_valid_identifier`: first char letter or `_`, then alnum / `_`.
Used by `export` and `unset`.
