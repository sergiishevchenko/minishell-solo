# Shell loop (`main` / input)

Top-level process: init env, read lines forever, run `process_line`, exit on
EOF.

**Files:** `src/shell/main.c`, `src/shell/input.c`, plus signals / free /
errors under `src/shell/`  
**Entry:** `main` → `shell_loop` → `process_line`.  
**Related:** [signals.md](signals.md), [envs.md](envs.md), [executor.md](executor.md),
[status.md](status.md).

---

## `main`

```text
ft_bzero(t_shell)
interactive = isatty(STDIN_FILENO)
env_init(envp)           # fail → return 1
shell_loop
if interactive → print cyan "exit"
shell_cleanup
return sh.status
```

`isatty`: terminal → interactive (readline, history, prompt signals);
piped/script → non-interactive.

---

## `shell_loop`

```text
loop:
  set_signals_prompt(interactive)
  g_signal = 0
  line = read_input(prompt)

  if g_signal == SIGINT → status = 130
  if line == NULL       → break          # Ctrl-D / EOF
  if interactive && line[0] → add_history(line)

  process_line(sh)
  free(line); line = NULL
```

---

## `read_input`

| Mode | Source |
|------|--------|
| Interactive | `readline(prompt)` — colored `minishell$ ` |
| Non-interactive | `read_line_fd(STDIN)` byte-by-byte until `\n` |

Heredoc prompt is separate: `get_hd_prompt()` → `> ` (see [heredoc.md](heredoc.md)).

`\001` / `\002` around ANSI codes in the prompt tell readline which bytes are
non-printing (correct cursor width).

---

## `process_line`

```text
lex(line)
  fail → status = 2
  no tokens → return

ast = parse(tokens)
free_tokens
  !ast → status = 2

if read_heredocs(ast) == 0
  status = exec_node(ast)
free_ast
```

Expand is **not** here — it runs inside exec / heredoc write
([expand.md](expand.md)).

---

## Lifecycle diagram

```text
main
  env_init
  shell_loop ──┐
               │  prompt → read → [130 on Ctrl-C]
               │  history → process_line → free line
               └──────────┘
  "exit" (tty)
  cleanup → return status
```
