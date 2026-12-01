# Command path & `execve`

External commands are resolved to a filesystem path, then the child process
image is replaced with `execve`.

**Files:** `src/exec/exec_path.c`, `src/exec/exec_external.c`  
**Entry:** `resolve_cmd` from `exec_external` (after expand, in a forked child).  
**Related:** [executor.md](executor.md), [envs.md](envs.md) (`env_to_array`),
[status.md](status.md) (126 / 127).

---

## Place in the pipeline

```text
run_cmd_child / exec_external
        │
        ▼ resolve_cmd(argv[0])
   path string  or  NULL + *status
        │
        ▼ (on success)
   env_to_array → shell_cleanup → execve(path, argv, envp)
        │
        └─ if execve returns → exec_failure → exit(126|127)
```

---

## `resolve_cmd`

```text
empty cmd                    → 127 command not found
cmd contains '/'
  or PATH missing/empty      → check_direct(cmd)
else                         → split PATH on ':' → search_path
```

### `check_direct` (absolute / relative / no PATH)

| Check | Fail → |
|-------|--------|
| `access(F_OK)` | 127 + `strerror` |
| `is_directory` (`stat` + `S_ISDIR`) | 126 `Is a directory` |
| `access(X_OK)` | 126 + `strerror` |
| `ft_strdup` | 1 malloc |

Success → strdup of `cmd` (caller frees / passes to `execve`).

### `search_path`

For each `dir` in `PATH`:

```text
full = dir + "/" + cmd
if not directory and X_OK → return full
if not directory and F_OK → remember denied
```

After the loop:

- any denied → 126 `Permission denied`
- else → 127 `command not found`

---

## `exec_external`

```text
path = resolve_cmd(...)
if !path → child_exit(status)

envp = env_to_array(sh->env)
argv = sh->argv; sh->argv = NULL
shell_cleanup(sh)          # free shell state before replace

execve(path, argv, envp)   # does not return on success

# only on failure:
exec_failure → 127 if ENOENT else 126
free path/argv/envp
exit(status)
```

`execve` **replaces** the process: on success none of the code after it runs.
Cleanup must happen **before** the call.
