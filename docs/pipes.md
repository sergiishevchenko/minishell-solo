# Pipes (`|`)

A pipeline connects stdout of one command to stdin of the next. The parser
builds a **right-associative** chain of `N_PIPE` nodes; the executor walks that
chain, forking once per segment.

**Files:** `src/exec/exec_pipe.c`, wait helpers in `src/exec/exec_wait.c`  
**Entry:** `exec_pipeline(t_shell *sh, t_node *node)` from `exec_node` when
`node->type == N_PIPE`.  
**Related:** [executor.md](executor.md), [ast.md](ast.md), [e_ntype.md](e_ntype.md),
[builtins.md](builtins.md).

---

## Place in the pipeline

```text
parse  →  N_PIPE (left = cmd, right = rest of pipeline)
                │
                ▼
         exec_node → exec_pipeline
                │
                ▼
         fork each segment · wire pipe fds · wait last
```

Example AST for `ls | grep a | wc -l`:

```text
        N_PIPE
       /      \
   N_CMD      N_PIPE
    ls       /      \
          N_CMD    N_CMD
          grep a   wc -l
```

---

## User-facing behaviour

| Topic | Behaviour |
|-------|-----------|
| Length | Any number of `|` |
| Status `$?` | Exit status of the **last** command only |
| Builtins in a pipe | Run in the **child** — `cd` / `export` do not change the parent shell |
| Signals | Children use default `SIGINT` / `SIGQUIT`; parent ignores while waiting |
| Empty side | Parser should reject (`ls \|` → syntax error) before exec |

---

## `exec_pipeline` algorithm

```text
in_fd = -1
for each node along node → node->right:
    if node is N_PIPE:
        pipe(fds)          # fds[0] read, fds[1] write
    else:
        fds = {-1, -1}     # last command: no new pipe

    fork
      child: pipe_child(sh, node, in_fd, fds)
      parent:
        close in_fd (if any)
        close fds[1] (write end)
        in_fd = fds[0]     # next cmd reads from here
        node = node->right

wait_pipeline(last_pid)    # status of last; reap the rest
```

### `pipe_child`

```text
if node is N_PIPE → use node->left as the command
set_signals_exec(1)
if in_fd >= 0  → dup2(in_fd, STDIN), close in_fd
if fds[1] >= 0 → dup2(fds[1], STDOUT), close fds[1]
close fds[0] if open (child does not read its own write-pipe)
if N_CMD → exec_in_child (expand + redirs + run)
else     → exec_node recursively (bonus nesting)
```

### Failure

`pipe_abort`: print error if needed, close leftover fds, `wait` all children,
return 1.

---

## Fd picture (`cmd1 | cmd2 | cmd3`)

```text
  cmd1                cmd2                cmd3
  stdout ──pipe1[1]──▶ pipe1[0]──stdin
                      stdout ──pipe2[1]──▶ pipe2[0]──stdin
```

Parent never leaves both ends of a pipe open after forking the writer: it
closes the write end and keeps the read end only as `in_fd` for the next fork.

---

## Waiting

| Function | Role |
|----------|------|
| `wait_child` | `waitpid` one pid → `decode_status` |
| `wait_pipeline` | Wait last pid for `$?`; `wait` until no children left |
