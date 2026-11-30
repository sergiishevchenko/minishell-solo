#include "minishell.h"

volatile sig_atomic_t	g_signal;

static void	process_line(t_shell *sh)
{
	t_token	*tokens;

	if (lex(sh->line, &tokens) != 0)
	{
		sh->status = 2;
		return ;
	}
	if (!tokens)
		return ;
	sh->ast = parse(tokens);
	free_tokens(tokens);
	if (!sh->ast)
	{
		sh->status = 2;
		return ;
	}
	if (read_heredocs(sh, sh->ast) == 0)
		sh->status = exec_node(sh, sh->ast);
	free_ast(sh->ast);
	sh->ast = NULL;
}

static void	shell_loop(t_shell *sh)
{
	while (1)
	{
		set_signals_prompt(sh->interactive);
		g_signal = 0;
		sh->line = read_input(sh, get_prompt());
		if (g_signal == SIGINT)
			sh->status = 130;
		if (!sh->line)
			break ;
		if (sh->interactive && sh->line[0])
			add_history(sh->line);
		process_line(sh);
		free(sh->line);
		sh->line = NULL;
	}
}

int	main(int argc, char **argv, char **envp)
{
	t_shell	sh;

	(void)argc;
	(void)argv;
	ft_bzero(&sh, sizeof(sh));
	sh.interactive = isatty(STDIN_FILENO); // isatty - is a teletypewriter. checks if the file descriptor is a terminal.
	if (env_init(&sh, envp) != 0)
		return (1);
	shell_loop(&sh);
	if (sh.interactive)
		put_err_colored(E_CYAN, "exit");
	shell_cleanup(&sh);
	return (sh.status);
}
