#include "minishell.h"

static int	exec_builtin_parent(t_shell *sh, t_node *node)
{
	int	saved[2]; // saved file descriptors for stdin and stdout
	int	status;

	saved[0] = dup(STDIN_FILENO); // duplicate stdin file descriptor
	saved[1] = dup(STDOUT_FILENO); // duplicate stdout file descriptor
	if (saved[0] < 0 || saved[1] < 0)
	{
		if (saved[0] >= 0)
			close(saved[0]);
		return (err_ret("dup", strerror(errno), NULL, 1));
	}
	status = apply_redirs(sh, node->redirs);
	if (status == 0 && sh->argv[0])
		status = run_builtin(sh, sh->argv);
	dup2(saved[0], STDIN_FILENO); // restore stdin
	dup2(saved[1], STDOUT_FILENO); // restore stdout
	close(saved[0]);
	close(saved[1]);
	return (status);
}

static int	exec_forked(t_shell *sh, t_node *node)
{
	pid_t	pid; // process ID

	pid = fork(); // create a new process
	if (pid < 0)
		return (err_ret("fork", strerror(errno), NULL, 1));
	if (pid == 0)
	{
		sh->in_child = 1; // set to 1 to indicate that we are in a child process
		set_signals_exec(1);	
		run_cmd_child(sh, node);
	}
	return (wait_child(pid));
}

int	exec_command(t_shell *sh, t_node *node)
{
	int	status;

	sh->argv = expand_args(sh, node->words);
	if (!sh->argv)
		return (1);
	if (!sh->argv[0] || is_builtin(sh->argv[0]))
		status = exec_builtin_parent(sh, node);
	else
		status = exec_forked(sh, node);
	free_strs(sh->argv);
	sh->argv = NULL;
	return (status);
}

void	run_cmd_child(t_shell *sh, t_node *node)
{
	if (apply_redirs(sh, node->redirs) != 0)
		child_exit(sh, 1);
	if (!sh->argv[0])
		child_exit(sh, 0);
	if (is_builtin(sh->argv[0]))
		child_exit(sh, run_builtin(sh, sh->argv));
	exec_external(sh);
}

void	exec_in_child(t_shell *sh, t_node *node)
{
	sh->argv = expand_args(sh, node->words);
	if (!sh->argv)
		child_exit(sh, 1);
	run_cmd_child(sh, node);
}
