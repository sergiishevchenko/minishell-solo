#include "minishell.h"

static void	pipe_child(t_shell *sh, t_node *cmd, int in_fd, int fds[2])
{
	if (cmd->type == N_PIPE) // if the command is a pipe, set the command to the left child
		cmd = cmd->left;
	sh->in_child = 1;
	set_signals_exec(1);
	if (in_fd >= 0) // if the pipe has a left child, set the stdin to the pipe
	{
		dup2(in_fd, STDIN_FILENO);
		close(in_fd);
	}
	if (fds[1] >= 0) // if the pipe has a right child, set the command to the right child
	{
		dup2(fds[1], STDOUT_FILENO);
		close(fds[1]);
	}
	if (fds[0] >= 0) // if the pipe has a left child, set the command to the left child
		close(fds[0]);
	if (cmd->type == N_CMD) // if the command is a command, execute the command
		exec_in_child(sh, cmd);
	child_exit(sh, exec_node(sh, cmd));
}

static int	open_pipe(t_node *node, int fds[2])
{
	fds[0] = -1;
	fds[1] = -1;
	if (node->type != N_PIPE)
		return (0);
	if (pipe(fds) == 0)
		return (0);
	fds[0] = -1;
	fds[1] = -1;
	return (err_ret("pipe", strerror(errno), NULL, 1));
}

static int	pipe_abort(int in_fd, int fds[2], char *failed)
{
	if (failed)
		print_error(failed, strerror(errno), NULL);
	if (in_fd >= 0)
		close(in_fd);
	if (fds[0] >= 0)
		close(fds[0]);
	if (fds[1] >= 0)
		close(fds[1]);
	while (wait(NULL) > 0)
		continue ;
	return (1);
}

int	exec_pipeline(t_shell *sh, t_node *node)
{
	int		in_fd; // file descriptor for the left child
	int		fds[2]; // file descriptors for the pipe
	pid_t	pid;

	in_fd = -1;
	pid = -1;
	while (node)
	{
		if (open_pipe(node, fds) != 0)
			return (pipe_abort(in_fd, fds, NULL));
		pid = fork();
		if (pid < 0)
			return (pipe_abort(in_fd, fds, "fork"));
		if (pid == 0)
			pipe_child(sh, node, in_fd, fds);
		if (in_fd >= 0)
			close(in_fd);
		if (fds[1] >= 0)
			close(fds[1]);
		in_fd = fds[0];
		node = node->right;
	}
	return (wait_pipeline(pid));
}
