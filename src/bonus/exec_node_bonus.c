#include "minishell_bonus.h"

static int	exec_subshell(t_shell *sh, t_node *node)
{
	pid_t	pid;

	pid = fork();
	if (pid < 0)
		return (err_ret("fork", strerror(errno), NULL, 1));
	if (pid == 0)
	{
		sh->in_child = 1;
		set_signals_exec(1);
		if (apply_redirs(sh, node->redirs) != 0)
			child_exit(sh, 1);
		child_exit(sh, exec_node(sh, node->left));
	}
	return (wait_child(pid));
}

static int	exec_logic(t_shell *sh, t_node *node)
{
	int	status;

	status = exec_node(sh, node->left);
	sh->status = status;
	if (g_signal == SIGINT)
		return (status);
	if ((node->type == N_AND && status == 0)
		|| (node->type == N_OR && status != 0))
		status = exec_node(sh, node->right);
	return (status);
}

int	exec_node(t_shell *sh, t_node *node)
{
	if (node->type == N_PIPE)
		return (exec_pipeline(sh, node));
	if (node->type == N_SUBSHELL)
		return (exec_subshell(sh, node));
	if (node->type == N_AND || node->type == N_OR)
		return (exec_logic(sh, node));
	return (exec_command(sh, node));
}
