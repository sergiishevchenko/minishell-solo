# Environment (`t_env`)

The shell keeps its own copy of the environment as a **linked list**, not as
the process `environ` array. That makes `export` without a value, `unset`,
and `SHLVL` / `PWD` updates simple. A flat `char **` is built only when needed
for `execve`.

**Files:** `src/env/env.c`, `src/env/env_utils.c`, `src/env/env_init.c`  
**Entry:** `env_init(t_shell *sh, char **envp)` from `main`.  
**Type:** [`t_env`](structs.md#t_env) on `sh->env`.  
**Related:** [builtins.md](builtins.md) (`export` / `unset` / `env` / `cd`),
[expand.md](expand.md) (`$VAR`), [executor.md](executor.md) (`env_to_array`).

---

## Place in the pipeline

```text
main
  │
  ▼ env_init(envp)
  sh->env  (linked list)
  │
  ├── expand / heredoc     env_get → $VAR
  ├── builtins             env_set / env_unset / env_get
  └── exec_external        env_to_array → execve(..., envp)
```

---

## Structure

```c
typedef struct s_env
{
	char			*key;
	char			*value;   /* NULL = exported without assignment */
	struct s_env	*next;
}	t_env;
```

```text
sh->env
   │
   ▼
┌──────────┬─────────┬──────┐    ┌──────────┬─────────┬──────┐
│ PATH     │ /bin:…  │ next │───▶│ OLDPWD   │  NULL   │ next │──▶ …
└──────────┴─────────┴──────┘    └──────────┴─────────┴──────┘
```

`value == NULL` matters:

| Who | Sees it? |
|-----|----------|
| `env` builtin | no (skips entries without value) |
| `export` (no args) | yes (`declare -x NAME`) |
| `env_to_array` / `execve` | no (only `key=value` with value) |
| `$NAME` expand | empty / nothing (`env_get` → `NULL`) |

---

## Init — `env_init`

```text
for each "KEY=value" in envp:
    env_add_entry → env_set(key, value)

init_shlvl:
    read SHLVL, clamp, set to level + 1
    (missing → treat as 0; < 0 → -1 then +1; >= 999 → reset to 0 then +1)

init_pwd:
    ensure OLDPWD exists (value may be NULL)
    if PWD is absolute and same_dir(PWD, ".") → keep
    else set PWD from getcwd()
```

On any failure: `env_free`, `sh->env = NULL`, print malloc error, return 1.

---

## API

| Function | Role |
|----------|------|
| `env_find` | Pointer to node with this key, or `NULL` |
| `env_get` | `node->value` (may be `NULL` even if key exists) |
| `env_set` | Replace value if key exists; else append new node |
| `env_unset` | Unlink and free matching node |
| `env_free` | Free entire list |
| `env_to_array` | `["KEY=val", …, NULL]` — only nodes with non-NULL value |

### `env_set` detail

```text
env_find(key)?
  yes → env_replace: free old value; strdup new (or NULL)
  no  → env_new + append at end of list
```

`value == NULL` is valid: key with no assignment (`export FOO`).

### `env_to_array` detail

```text
count nodes with value != NULL
calloc(count + 1)
for each node with value:
    arr[i] = key + "=" + value
```

Used right before `execve` in `exec_external`.
