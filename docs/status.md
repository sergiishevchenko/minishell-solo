# Exit status (`$?`)

`sh->status` is the last foreground status. Expand of `$?` reads it
(`exp_status`). Most paths set it via `process_line` /
`wait_child` / builtins return values.

**Files:** `src/exec/exec_wait.c`, also `main.c`, `exec_path.c`, `exec_external.c`,
builtins  
**Related:** [signals.md](signals.md), [path.md](path.md), [expand.md](expand.md),
[shell.md](shell.md).

---

## Where status is set

| Source | Typical value |
|--------|----------------|
| `process_line` after `exec_node` | return of executor |
| Lex / parse error | **2** |
| Ctrl-C at prompt (`g_signal`) | **130** |
| `wait_child` / `decode_status` | exit code or `128 + signo` |
| Builtin return | 0 / 1 / … (e.g. `env` bad arg **127**) |
| `resolve_cmd` / `exec_failure` | **126** / **127** / **1** |
| `main` return | final `sh->status` |

`$?` in the next line is whatever was last stored in `sh->status`.

---

## `waitpid` → `decode_status`

```text
waitpid(pid, &wstatus, 0)
        │
        ▼ decode_status(wstatus)
```

| `wstatus` meaning | Macro | Result (`$?`) |
|-------------------|-------|----------------|
| Normal `exit(n)` | `WIFEXITED` → `WEXITSTATUS` | `n` (0–255) |
| Killed by signal | `WIFSIGNALED` → `WTERMSIG` | `128 + signo` |
| Else | — | `1` |

Examples of raw `wstatus` (typical encoding):

| Event | Example `wstatus` | After decode |
|-------|-------------------|--------------|
| `exit(42)` | `10752` | `42` |
| SIGINT (2) | `2` | `130` |
| SIGQUIT (3) | `3` | `131` |

### Signal side effects

- **SIGINT:** set `g_signal`, print `\n` on stderr.
- **SIGQUIT:** yellow `Quit: 3`.

Parent waiting uses `set_signals_exec(0)` so Ctrl-C/\\ do not kill the shell
itself ([signals.md](signals.md)).

---

## `wait_pipeline`

```text
status = wait_child(last_pid)   # $? of last pipe segment
while wait(&wstatus) > 0        # reap the rest
    ;
return status
```

Only the **last** command’s status becomes `$?` for a pipeline.

---

## Common codes

| Code | Meaning |
|------|---------|
| `0` | Success |
| `1` | Generic error (many builtins / apply fail) |
| `2` | Syntax / lex error; `exit` bad number |
| `126` | Found but cannot execute (dir, permission, exec fail) |
| `127` | Command / file not found; `env` with args |
| `130` | `128 + SIGINT` (Ctrl-C) |
| `131` | `128 + SIGQUIT` (Ctrl-\\) |
