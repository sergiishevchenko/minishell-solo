#include "minishell.h"

// input: wstatus from waitpid — e.g. 10752 (exit 42), 2 (SIGINT), 3 (SIGQUIT)
// output: $? — e.g. 42, 130, 131
static int	decode_status(int wstatus)
{
	if (WIFSIGNALED(wstatus)) // child killed by a signal
	{
		if (WTERMSIG(wstatus) == SIGINT) // SIGINT = Ctrl-C → $? = 130
		{
			g_signal = SIGINT;
			write(STDERR_FILENO, "\n", 1); // print newline to stderr
		}
		else if (WTERMSIG(wstatus) == SIGQUIT) // SIGQUIT = Ctrl-\ → $? = 131
			put_err_colored(E_YELLOW, "Quit: 3");
		return (128 + WTERMSIG(wstatus)); // 128 + signal number = exit code
	}
	if (WIFEXITED(wstatus)) // normal exit(n) → $? = n
		return (WEXITSTATUS(wstatus)); // WEXITSTATUS - get the exit status of a child process
	return (1);
}

int	wait_child(pid_t pid)
{
	int	wstatus;

	set_signals_exec(0);
	if (waitpid(pid, &wstatus, 0) < 0) // waitpid - syscall: wait for a specific child and get its exit status
		return (1);
	return (decode_status(wstatus));
}

int	wait_pipeline(pid_t last)
{
	int	status;
	int	wstatus;

	status = wait_child(last);
	while (wait(&wstatus) > 0)
		continue ;
	return (status);
}
