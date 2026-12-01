# minishell

## Description

`minishell` is a simplified Unix shell written in C, modelled on `bash`.
The purpose of this project is to deeply understand how a command-line
interpreter works under the hood: lexical analysis and parsing of user input,
process management with `fork` / `execve` / `waitpid`, file descriptor
manipulation for pipes and redirections, environment variable handling, and
POSIX signal processing.

The shell supports both interactive mode (with a prompt, command history, and
signal handling through the terminal) and non-interactive mode (reading
commands from a pipe or a script).

### Mandatory Features

| Feature | Details |
|---------|---------|
| **Prompt** | Colored `minishell$ ` via GNU readline (interactive); plain fd reads when piped. |
| **History** | Previous commands are stored and can be recalled with the ↑/↓ arrows. |
| **Command execution** | Finds executables via `PATH`, or by relative / absolute path. |
| **Single quotes** `'...'` | Prevent interpretation of all metacharacters inside. |
| **Double quotes** `"..."` | Prevent interpretation of metacharacters except `$` (dollar sign). |
| **Redirections** | `<` input, `>` output (truncate), `>>` output (append), `<<` heredoc. |
| **Heredoc** `<<` | Reads input until delimiter; does not add lines to history. A quoted delimiter disables `$` expansion inside the body. |
| **Pipes** `\|` | Connects stdout of one command to stdin of the next, for any pipeline length. |
| **Environment variables** | `$VAR` expands to its value; unquoted expansions are word-split. |
| **Exit status** | `$?` expands to the exit code of the most recently executed foreground pipeline. |
| **Signals** | `ctrl-C` → new prompt; `ctrl-D` → exit; `ctrl-\` → ignored at prompt. Running child processes receive default signal behaviour. |
| **Builtins** | `echo [-n]`, `cd`, `pwd`, `export`, `unset`, `env`, `exit` |

**Constraints followed:**

- Only **one global variable** is used (`volatile sig_atomic_t g_signal`), and
  it stores exclusively the signal number — no data structures in global scope.
- Unclosed quotes produce an error. `\` (backslash) and `;` (semicolon) are
  **not** interpreted, as specified by the subject.
- All heap-allocated memory is properly freed; `readline` internal leaks are
  excluded per the subject.

### Bonus Features

| Feature | Details |
|---------|---------|
| **Logical operators** | `&&` and `\|\|` with short-circuit evaluation. |
| **Parentheses** | `( ... )` groups commands in a subshell for priority control. |
| **Wildcards** | `*` expands to matching filenames in the current working directory. Dot-files are only matched when the pattern explicitly starts with `.`. |

### Project Architecture

| Flow | Docs |
|------|------|
| Shell | [shell](docs/shell.md) · [status](docs/status.md) · [signals](docs/signals.md) |
| Input → tree | [lexer](docs/lexer.md) → [parser](docs/parser.md) → [ast](docs/ast.md) |
| Before / at run | [heredoc](docs/heredoc.md) → [expand](docs/expand.md) → [executor](docs/executor.md) → [path](docs/path.md) |
| Deep dives | [pipes](docs/pipes.md) · [redirs](docs/redirs.md) · [builtins](docs/builtins.md) · [globs](docs/globs.md) · [envs](docs/envs.md) · [bonus](docs/bonus.md) |
| Meta | [structs](docs/structs.md) · [e_tok](docs/e_tok.md) · [e_ntype](docs/e_ntype.md) |

#### 1. Shell loop

```mermaid
flowchart TD
  A[main] --> B[env_init]
  A --> C["interactive = isatty(STDIN)"]
  A --> L

  subgraph L[shell_loop]
    direction TB
    S[set_signals_prompt] --> R[read_input]
    R --> C1{Ctrl-C?}
    C1 -->|yes| ST["status = 130"]
    C1 --> C2{line == NULL?<br/>Ctrl-D / EOF}
    ST --> C2
    C2 -->|yes| BR[break]
    C2 -->|no| H{interactive<br/>and non-empty?}
    H -->|yes| AH[add_history]
    H --> P[process_line]
    AH --> P
    P --> F[free line]
    F --> S
  end

  BR --> X["print exit if interactive"]
  X --> Y[shell_cleanup]
  Y --> Z["return sh.status"]
```

#### 2. One line: `process_line`

Expand is **not** a top-level step. It runs inside the executor (and inside
heredoc body write when the delimiter is unquoted).

```mermaid
flowchart TD
  L["sh->line"] --> LEX[lex]
  LEX -->|quote / lex error| E2["status = 2"]
  LEX -->|no tokens| RET[return]
  LEX -->|ok| TOK[t_token list]
  TOK --> PAR[parse]
  PAR -->|syntax / alloc| E2B["free_tokens · status = 2"]
  PAR -->|ok| AST[t_node AST]
  AST --> FT[free_tokens]
  FT --> HD[read_heredocs]
  HD -->|error / Ctrl-C| SKIP[skip exec]
  HD -->|ok| EX[exec_node]
  EX --> ST["sh->status"]
  ST --> FA[free_ast]
  SKIP --> FA
```

Happy path for `echo "$USER" | wc -l`:

```mermaid
flowchart LR
  A["echo $USER | wc -l"] --> B[lex]
  B --> C["T_WORD T_WORD T_PIPE T_WORD T_WORD"]
  C --> D[parse]
  D --> E["N_PIPE: echo $USER / wc -l"]
  E --> F[read_heredocs]
  F --> G[exec_pipeline]
  G --> H["expand, run, $?"]
```

#### 3. Modules

```mermaid
flowchart TB
  SH["t_shell<br/>env · line · ast · argv · status"]

  SH --> LEX[Lexer<br/>str → T_*]
  SH --> PAR[Parser<br/>T_* → N_*]
  SH --> HD["Heredoc<br/>fill heredoc /tmp"]
  SH --> EXP["Expand*<br/>quotes · $ · split · *"]
  SH --> EXE[Executor<br/>walk AST · pipes]
  SH --> BU[Builtins<br/>echo cd export …]

  EXE --> EXP
  HD --> EXP
  EXE --> BU
  EXE --> EXT["fork → PATH → execve"]

  EXP -.-> ENV[(t_env)]
  BU -.-> ENV
```

\* Called **from** executor / heredoc, not as its own `process_line` stage.
Glob filename expansion is **bonus-only**; mandatory only restores
`GLOB_MARK` → `*`.

#### 4. Executor

```mermaid
flowchart TD
  EN[exec_node] --> P{node type?}
  P -->|N_PIPE| EP[exec_pipeline]
  P -->|N_AND / N_OR / N_SUBSHELL<br/>bonus| EL[exec_logic / exec_subshell]
  P -->|N_CMD| EC[exec_command]

  EC --> EA[expand_args → argv]
  EA --> Q{builtin or empty<br/>and not in pipe?}
  Q -->|yes| BP[exec_builtin_parent<br/>dup · redirs · run · restore]
  Q -->|no| FK[fork → run_cmd_child<br/>redirs · builtin/execve]

  EP --> ST[status / $?]
  EL --> ST
  BP --> ST
  FK --> ST
```

#### 5. Pipeline fds

Parent forks each segment, closes unused pipe ends, then
`wait_pipeline(last)` — `$?` is the status of the **last** command.

```mermaid
flowchart LR
  C1[cmd1] -->|"stdout → pipe1"| C2[cmd2]
  C2 -->|"stdout → pipe2"| C3[cmd3]
```

```mermaid
sequenceDiagram
  participant Parent
  participant Cmd1
  participant Cmd2
  participant Cmd3

  Parent->>Cmd1: fork · stdout = pipe1[1]
  Parent->>Cmd2: fork · stdin = pipe1[0] · stdout = pipe2[1]
  Parent->>Cmd3: fork · stdin = pipe2[0]
  Parent->>Cmd3: waitpid last
  Parent->>Cmd1: reap
  Parent->>Cmd2: reap
```

#### 6. Heredoc (`<<`)

```mermaid
flowchart TD
  W[AST walk] --> H{T_HEREDOC}
  H --> I["heredoc_init<br/>quoted, delim, /tmp path, write fd"]
  I --> F[fork]

  F --> CH[child]
  F --> PA[parent]

  CH --> CS[set_signals_heredoc]
  CS --> RD[read lines until delim]
  RD --> WR["write file · expand if !quoted"]
  WR --> EX0[exit 0]

  PA --> CL[close write fd]
  CL --> WT[wait_child]
  WT --> OP[open path O_RDONLY]
  OP --> UL[unlink path]
  UL --> FD["redir->fd = read fd"]

  FD --> AR["later: apply_redirs<br/>dup2 → STDIN"]
```

#### 7. Expand

```mermaid
flowchart TD
  W["raw word on AST<br/>quotes still in string"] --> EW[expand_word / expand_args]
  EW --> A["strip quotes<br/>$VAR / $?<br/>word-split if unquoted<br/>unquoted * to GLOB_MARK"]
  A --> G[expand_glob]
  G --> M[mandatory: restore_marks]
  G --> B["bonus: match files in cwd"]
  M --> OUT["argv / redir path"]
  B --> OUT
  OUT --> AMB["0 or 2+ redir fields<br/>ambiguous redirect"]

  HD["heredoc line<br/>unquoted delim only"] --> EHL[expand_heredoc_line]
  EHL --> HD2["$ only like in double quotes<br/>no split, no glob"]
```

#### 8. Signals

`SIGINT` = Ctrl-C · `SIGQUIT` = Ctrl-\ · `SIG_DFL` = default · `SIG_IGN` = ignore

```mermaid
flowchart TD
  Q{interactive<br/>prompt?}
  Q -->|yes| P1["set_signals_prompt(1)<br/>SIGINT → handler<br/>SIGQUIT → IGN"]
  Q -->|no| P0["set_signals_prompt(0)<br/>SIGINT → DFL<br/>SIGQUIT → IGN"]

  P1 --> R[command / heredoc running]
  P0 --> R

  R --> W["parent wait<br/>exec(0)<br/>SIGINT/QUIT → IGN"]
  R --> C["child exec<br/>exec(1)<br/>SIGINT/QUIT → DFL"]
  R --> H["heredoc child<br/>SIGINT → DFL<br/>SIGQUIT → IGN"]
```

`decode_status`: `exit(n)` → `n` · SIGINT → `130` · SIGQUIT → `131` (+ `Quit: 3`).

#### 9. AST examples

`ls -la | grep src | wc -l > out` (right-associative pipes):

```mermaid
flowchart TB
  P1[N_PIPE]
  P1 --> L1["N_CMD<br/>ls -la"]
  P1 --> P2[N_PIPE]
  P2 --> L2["N_CMD<br/>grep src"]
  P2 --> L3["N_CMD<br/>wc -l<br/>redir T_OUT out"]
```

Bonus: `false && echo x || echo y`

```mermaid
flowchart TB
  OR[N_OR]
  OR --> AND[N_AND]
  OR --> Y["N_CMD<br/>echo y"]
  AND --> F["N_CMD<br/>false"]
  AND --> X["N_CMD<br/>echo x"]
```

#### 10. Mandatory vs bonus

```mermaid
flowchart TD
  COMMON["common src/<br/>shell lexer parser heredoc<br/>expand exec builtin env"]
  COMMON --> M[make]
  COMMON --> B["make bonus"]
  M --> MO["+ src/mandatory/<br/>lexer_ops parser_line<br/>exec_node glob stub"]
  B --> BO["+ src/bonus/<br/>lexer_ops parser_line<br/>exec_node real glob<br/>and or subshell"]
  MO --> BIN["./minishell"]
  BO --> BIN
```

#### Directory layout

```text
minishell
├── libft/                     # Personal C library
├── include/
│   ├── minishell.h            # Types, prototypes, macros
│   └── minishell_bonus.h
├── docs/                      # Deep-dives (see Documentation at the end)
├── src/
│   ├── shell/                 # Entry, loop, signals, input, errors, utils
│   │   ├── main.c
│   │   ├── signals.c
│   │   ├── input.c
│   │   ├── errors.c
│   │   ├── colors.c
│   │   ├── utils.c
│   │   └── free.c
│   ├── lexer/                 # Tokenizer
│   │   ├── lexer.c
│   │   └── lexer_utils.c
│   ├── parser/                # Recursive-descent parser → AST
│   │   ├── parser.c
│   │   └── parser_cmd.c
│   ├── heredoc/               # << collection (fork + temp file)
│   │   ├── heredoc.c
│   │   └── heredoc_utils.c
│   ├── expand/                # Quotes, $VAR, word split, glob marks
│   │   ├── expand.c
│   │   ├── expand_dollar.c
│   │   └── expand_utils.c
│   ├── exec/                  # Pipes, redirs, wait, execve
│   │   ├── exec_cmd.c
│   │   ├── exec_external.c
│   │   ├── exec_path.c
│   │   ├── exec_pipe.c
│   │   ├── exec_wait.c
│   │   └── redirs.c
│   ├── builtin/               # echo, cd, pwd, export, unset, env, exit
│   │   ├── builtins.c
│   │   ├── builtin_echo.c
│   │   ├── builtin_cd.c
│   │   ├── builtin_cd_path.c
│   │   ├── builtin_pwd_env.c
│   │   ├── builtin_export.c
│   │   ├── builtin_export_print.c
│   │   └── builtin_unset_exit.c
│   ├── env/                   # Environment linked list
│   │   ├── env.c
│   │   ├── env_utils.c
│   │   └── env_init.c
│   ├── mandatory/             # Swapped in by `make`
│   │   ├── lexer_ops.c
│   │   ├── parser_line.c
│   │   ├── exec_node.c
│   │   └── glob.c             # stub: restore GLOB_MARK → *
│   └── bonus/                 # Swapped in by `make bonus`
│       ├── lexer_ops_bonus.c
│       ├── parser_line_bonus.c
│       ├── exec_node_bonus.c
│       ├── glob_bonus.c
│       └── glob_utils_bonus.c
└── tests/
```

### Technical Choices

- **Environment** is stored as a linked list of key-value pairs rather than
  modifying `environ` directly. This avoids race conditions and simplifies
  `export` without assignment (key exists but has no value).
- **Heredocs** use temporary files (`/tmp/.minishell_heredoc_*`) instead of
  pipes so that arbitrarily large documents work without blocking.
- **Logical path resolution** for `cd` keeps `PWD` consistent with the user's
  expectations (symlinks are reflected in `pwd` output, matching bash
  behaviour).
- **Signal handling** uses `sigaction` (not `signal`) for reliable, portable
  behavior. The global variable stores only the signal number per the subject
  constraint.

## Instructions

### Requirements

- A C compiler (`cc` / `gcc` / `clang`)
- `make` (GNU Make)
- GNU readline development files:
  - **Debian / Ubuntu**: `sudo apt install libreadline-dev`
  - **Fedora / RHEL**: `sudo dnf install readline-devel`
- Optional for leak checks: `valgrind` (`sudo apt install valgrind`)

### Compilation

```sh
make            # Build the mandatory part → ./minishell
make bonus      # Build with bonus features → ./minishell
make clean      # Remove object files
make fclean     # Remove object files and the binary
make re         # Full rebuild from scratch
```

The Makefile:
- Uses `cc` with `-Wall -Wextra -Werror`.
- Compiles `libft` via its own Makefile before linking.
- Does not perform unnecessary relinking (`make` twice does nothing).
- Switches cleanly between mandatory and bonus (re-links only what changed).

### Execution

**Interactive mode** (with prompt and history):

```sh
./minishell
minishell$ echo "Hello, $USER!"
Hello, sshevche!
minishell$ ls -la | grep src | wc -l
1
minishell$ cat << EOF
> line one
> $HOME expanded
> EOF
line one
/home/sshevche expanded
minishell$ exit
```

**Non-interactive mode** (piped input):

```sh
echo 'echo hello | tr a-z A-Z' | ./minishell
# Output: HELLO

printf 'pwd\nls\n' | ./minishell
```

### Builtin Commands

| Command | Usage | Notes |
|---------|-------|-------|
| `echo` | `echo [-n] [text ...]` | `-n` suppresses trailing newline. Multiple `-nnn` flags are accepted. |
| `cd` | `cd [path]` | Without arguments, goes to `$HOME`. Updates `PWD` and `OLDPWD`. |
| `pwd` | `pwd` | Prints the current working directory (logical path). |
| `export` | `export [name[=value] ...]` | Without arguments, prints all variables sorted (`declare -x`). Supports `+=` append. |
| `unset` | `unset [name ...]` | Removes variables from the environment. |
| `env` | `env` | Prints all environment variables that have a value assigned. |
| `exit` | `exit [code]` | Exits the shell with the given code (default: last `$?`). |

### Tests

The `tests/` directory contains scripts used during development:

| Script | Description |
|--------|-------------|
| `tests/run_tests.sh [bonus]` | Runs 150+ test cases, comparing `minishell` output against `bash` (stdout, exit code, and presence of stderr). |
| `tests/interactive_test.py` | Drives the shell through a pseudo-terminal to verify prompt display, history, `ctrl-C`, `ctrl-D`, `ctrl-\`, and heredoc interruption. |
| `tests/check_leaks.sh [bonus]` | Runs all non-exit test cases under `valgrind` and checks that there are no definite leaks (readline still-reachable noise is ignored). |
| `tests/fuzz.py <binary> [n]` | Feeds random command lines to a binary (best used with `-fsanitize=address,undefined`). |

Run them:

```sh
make && ./tests/run_tests.sh                    # mandatory tests
make bonus && ./tests/run_tests.sh bonus        # bonus tests
python3 tests/interactive_test.py               # signal / prompt tests
./tests/check_leaks.sh                          # leak check
```

## Documentation

| Doc | Covers |
|-----|--------|
| [docs/shell.md](docs/shell.md) | `main`, loop, readline / non-interactive input |
| [docs/lexer.md](docs/lexer.md) | Line → `t_token` list |
| [docs/parser.md](docs/parser.md) | Tokens → AST |
| [docs/ast.md](docs/ast.md) | Tree shape and place in the pipeline |
| [docs/e_tok.md](docs/e_tok.md) | Token kinds (`T_*`) |
| [docs/e_ntype.md](docs/e_ntype.md) | Node kinds (`N_*`) |
| [docs/heredoc.md](docs/heredoc.md) | `<<` collection before exec |
| [docs/expand.md](docs/expand.md) | Quotes, `$`, word-split, glob marks |
| [docs/globs.md](docs/globs.md) | `*` mandatory stub vs bonus matching |
| [docs/executor.md](docs/executor.md) | `exec_node`, wait, dispatch |
| [docs/path.md](docs/path.md) | `PATH`, `resolve_cmd`, `execve`, 126/127 |
| [docs/pipes.md](docs/pipes.md) | `\|` pipelines and fd wiring |
| [docs/redirs.md](docs/redirs.md) | `<` `>` `>>` `<<` apply / ambiguous |
| [docs/builtins.md](docs/builtins.md) | echo cd pwd export unset env exit |
| [docs/envs.md](docs/envs.md) | `t_env` list, init, get/set/unset, `env_to_array` |
| [docs/bonus.md](docs/bonus.md) | `&&` `\|\|` `()`, subshell, bonus glob |
| [docs/status.md](docs/status.md) | `$?`, `waitpid` decode, 126/127/130/131 |
| [docs/structs.md](docs/structs.md) | Core types (`t_shell`, `t_node`, `t_exp`, …) |
| [docs/signals.md](docs/signals.md) | Prompt / exec / heredoc signals |
| [docs/sigaction.md](docs/sigaction.md) | `sigaction` usage notes |
