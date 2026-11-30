# Glob (`*`)

Glob (pathname expansion) turns an unquoted `*` in a word into matching
filenames in the current directory. Quoted `*` stays literal.

**Files:**
- Mandatory stub: `src/mandatory/glob.c`
- Bonus: `src/bonus/glob_bonus.c`, `src/bonus/glob_utils_bonus.c`

**Entry:** `expand_glob(t_list **fields)` — called at the end of `expand_word`.  
**Related:** [expand.md](expand.md) (`GLOB_MARK`, `exp_push`, `restore_marks`).

---

## Place in the pipeline

```text
expand_word
   exp_word … unquoted '*' → GLOB_MARK (ASCII 31) in the field string
        │
        ▼
   expand_glob(&fields)
        │
        ├─ mandatory: restore_marks on every field (* back to '*')
        └─ bonus:     match · sort · replace field with match list
                      (no match → restore_marks, keep pattern)
```

`GLOB_MARK` exists so a real `*` from `"*"` or from a quoted/variable context
is never confused with an unquoted wildcard.

---

## User-facing behaviour

| Topic | Mandatory | Bonus |
|-------|-----------|-------|
| `echo *.c` | argv is literal `*.c` | expands to matching names |
| `echo "*.c"` | literal `*.c` | literal `*.c` |
| No matches | pattern as written | pattern as written (bash-like default) |
| Dotfiles | — | matched only if pattern starts with `.` |
| `/` in pattern | — | no directory walk; treat as no match list |
| Order | — | sorted with `ft_strcmp` |

Examples (bonus, cwd has `main.c` `utils.c`):

```sh
echo *.c        # → echo main.c utils.c
echo "*.c"      # → echo *.c
echo .*         # can match . and .. and dotfiles
```

---

## Mandatory stub

```c
int	expand_glob(t_list **fields)
{
	/* for each field: restore_marks(content) */
	return (0);
}
```

Only undoes `GLOB_MARK` → `*`. No `opendir`, no extra argv fields.
Needed so `make` still links `expand_glob`.

---

## Bonus algorithm

### `expand_glob`

```text
out = empty
for each field in *fields:
    next = field->next
    glob_field(field, &out)
*fields = out
```

### `glob_field`

```text
if has_glob_mark(content):
    glob_dir(pattern, &matches)
    if matches:
        append matches to out
        free old field string + node
        return
restore_marks(content)     # no mark, or no matches
append original field to out
```

### `glob_dir`

```text
if pattern contains '/' → return (no matches)
opendir(".")
for each entry:
    skip if name starts with '.' and pattern does not
    if glob_match(pattern, name) → add_match (strdup name)
closedir
sort_strlist(matches)
```

### `glob_match`

Recursive match where `GLOB_MARK` eats any sequence of characters
(including empty), like shell `*`:

```text
pattern GLOB_MARK … → try matching the rest at every position in str
pattern empty        → success iff str empty
else                 → first chars equal, recurse
```

---

## Helpers

| Function | Role |
|----------|------|
| `has_glob_mark` | Field contains at least one `GLOB_MARK` |
| `restore_marks` | In-place `GLOB_MARK` → `*` ([expand_utils.c](../src/expand/expand_utils.c)) |
| `sort_strlist` | Bubble-sort list contents with `ft_strcmp` |
| `add_match` | `ft_strdup` + `ft_lstnew` onto matches |
