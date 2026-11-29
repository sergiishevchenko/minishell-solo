#include "minishell.h"

// SIGINT = Ctrl-C, SIGQUIT = Ctrl-\.
// SIG_DFL means default OS action; SIG_IGN means ignore the signal.
// sig is passed by the kernel when it delivers the signal (e.g. SIGINT), not from set_handler.
static void	prompt_handler(int sig)
{
	g_signal = sig;
	write(STDOUT_FILENO, "\n", 1);
	rl_on_new_line();
	rl_replace_line("", 0);
	rl_redisplay();
}

static void	set_handler(int sig, void (*handler)(int))
{
	struct sigaction	sa;

	ft_bzero(&sa, sizeof(sa));
	sa.sa_handler = handler;
	sigemptyset(&sa.sa_mask);
	sigaction(sig, &sa, NULL);
}

void	set_signals_prompt(int interactive)
{
	if (interactive)
		set_handler(SIGINT, prompt_handler);
	else
		set_handler(SIGINT, SIG_DFL);
	set_handler(SIGQUIT, SIG_IGN);
}

void	set_signals_exec(int child)
{
	if (child)
	{
		set_handler(SIGINT, SIG_DFL); // Ctrl-C terminates the running child
		set_handler(SIGQUIT, SIG_DFL); // Ctrl-\ uses default behavior in child
		return ;
	}
	set_handler(SIGINT, SIG_IGN); // parent ignores Ctrl-C while waiting children
	set_handler(SIGQUIT, SIG_IGN); // parent ignores Ctrl-\ while waiting children
}

void	set_signals_heredoc(void)
{
	set_handler(SIGINT, SIG_DFL); // Ctrl-C aborts heredoc input child
	set_handler(SIGQUIT, SIG_IGN); // Ctrl-\ ignored in heredoc input
}
