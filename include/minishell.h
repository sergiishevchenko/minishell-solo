#ifndef MINISHELL_H
# define MINISHELL_H

# include <stdio.h>
# include <stdlib.h>
# include <unistd.h>
# include <fcntl.h>
# include <errno.h>
# include <string.h>
# include <signal.h>
# include <dirent.h>
# include <limits.h>
# include <sys/stat.h>
# include <sys/wait.h>
# include <readline/readline.h>
# include <readline/history.h>
# include "libft.h"

# define E_RED "\033[1;31m"
# define E_YELLOW "\033[1;33m"
# define E_CYAN "\033[1;36m"
# define E_MAGENTA "\033[1;35m"
# define E_GREEN "\033[1;32m"
# define E_RESET "\033[0m"
# define HD_PREFIX "/tmp/.minishell_heredoc_"
# define GLOB_MARK 31 // stand-in for unquoted '*'; used by expand/glob 

extern volatile sig_atomic_t	g_signal;

typedef enum e_tok
{
	T_WORD,
	T_PIPE, // "|" lexeme (token list)
	T_IN, // "<"
	T_OUT, // ">"
	T_APPEND, // ">>"
	T_HEREDOC, // "<<"
	T_AND, // "&&"
	T_OR, // "||"
	T_LPAREN, // "("
	T_RPAREN // ")"
}	t_tok;

typedef enum e_ntype
{
	N_CMD, // simple command node
	N_PIPE, // AST: left | right (not a T_PIPE token)
	N_AND, // AST: left && right
	N_OR, // AST: left || right
	N_SUBSHELL // AST: ( ... )
}	t_ntype;

typedef struct s_token
{
	t_tok			type;
	char			*value;
	struct s_token	*next;
}	t_token;

typedef struct s_redir
{
	t_tok			type;
	char			*target;
	int				fd;
	struct s_redir	*next;
}	t_redir;

typedef struct s_node
{
	t_ntype			type;
	t_list			*words;
	t_redir			*redirs;
	struct s_node	*left;
	struct s_node	*right;
}	t_node;

typedef struct s_env
{
	char			*key;
	char			*value;
	struct s_env	*next;
}	t_env;

typedef struct s_shell
{
	t_env	*env;
	t_node	*ast;
	char	*line;
	char	**argv;
	int		status;
	int		interactive;
	int		in_child;
	int		hd_count;
}	t_shell;

typedef struct s_parser
{
	t_token	*cur;
	int		error;
}	t_parser;

typedef struct s_exp
{
	t_shell	*sh;
	t_list	*fields;
	char	*buf;
	int		active;
	int		error;
}	t_exp;

typedef struct s_heredoc
{
	char	*delim;
	char	*path;
	int		fd;
	int		quoted;
}	t_heredoc;

char	*read_input(t_shell *sh, char *prompt);
char	*get_prompt(void);
char	*get_hd_prompt(void);
void	set_signals_prompt(int interactive);
void	set_signals_exec(int child);
void	set_signals_heredoc(void);

int		lex(char *s, t_token **tokens);
int		op_len(char *s, t_tok *type);
void	free_tokens(t_token *token);
char	*token_str(t_token *token);

t_node	*parse(t_token *tokens);
t_node	*parse_line(t_parser *p);
t_node	*parse_pipeline(t_parser *p);
t_node	*parse_command(t_parser *p);
t_node	*parse_simple(t_parser *p);
t_node	*node_new(t_parser *p, t_ntype type);
int		add_redir(t_parser *p, t_redir **list);
int		is_redir(t_tok type);
int		syntax_error(t_parser *p);
int		parse_alloc_error(t_parser *p);

int		read_heredocs(t_shell *sh, t_node *node);
int		heredoc_init(t_shell *sh, t_redir *redir, t_heredoc *hd);
char	*remove_quotes(char *s);

int		expand_word(t_shell *sh, char *word, t_list **out);
char	**expand_args(t_shell *sh, t_list *words);
char	*expand_heredoc_line(t_shell *sh, char *line);
int		expand_glob(t_list **fields);
int		exp_dollar(t_exp *e, char *s, char quote);
void	exp_push(t_exp *e, char c, int quoted);
void	exp_end_field(t_exp *e);
void	exp_value(t_exp *e, char *value, int quoted);
void	restore_marks(char *s);

int		exec_node(t_shell *sh, t_node *node);
int		exec_command(t_shell *sh, t_node *node);
int		exec_pipeline(t_shell *sh, t_node *node);
void	exec_in_child(t_shell *sh, t_node *node);
void	run_cmd_child(t_shell *sh, t_node *node);
void	exec_external(t_shell *sh);
char	*resolve_cmd(t_shell *sh, char *cmd, int *status);
int		apply_redirs(t_shell *sh, t_redir *redir);
int		wait_child(pid_t pid);
int		wait_pipeline(pid_t last);

int		is_builtin(char *name);
int		run_builtin(t_shell *sh, char **argv);
int		builtin_echo(char **argv);
int		builtin_cd(t_shell *sh, char **argv);
char	*logical_path(t_shell *sh, char *path);
int		same_dir(char *a, char *b);
int		builtin_pwd(t_shell *sh);
int		builtin_env(t_shell *sh, char **argv);
int		builtin_export(t_shell *sh, char **argv);
int		print_export(t_env *env);
int		builtin_unset(t_shell *sh, char **argv);
int		builtin_exit(t_shell *sh, char **argv);
int		is_valid_identifier(char *s);

int		env_init(t_shell *sh, char **envp);
t_env	*env_find(t_env *env, char *key);
char	*env_get(t_env *env, char *key);
int		env_set(t_env **env, char *key, char *value);
void	env_unset(t_env **env, char *key);
void	env_free(t_env *env);
char	**env_to_array(t_env *env);

void	print_error(char *a, char *b, char *c);
void	print_msg(char *a, char *b, char *c, char *d);
int		err_ret(char *a, char *b, char *c, int ret);
int		identifier_error(char *cmd, char *arg);
char	*err_color(char *code);
void	put_err_colored(char *color, char *text);
void	heredoc_eof_warning(char *delim);

int		str_push(char **s, char c);
int		str_append(char **s, char *add);
char	*ft_strjoin3(char *a, char *b, char *c);
char	**list_to_strs(t_list *lst);
void	free_strs(char **arr);

void	free_ast(t_node *node);
void	shell_cleanup(t_shell *sh);
void	child_exit(t_shell *sh, int status);

#endif
