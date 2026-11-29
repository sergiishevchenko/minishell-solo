#include "minishell.h"

static void	heredoc_write(t_shell *sh, t_heredoc *hd, char *line)
{
	if (!hd->quoted)
		line = expand_heredoc_line(sh, line);
	if (!line)
		return ;
	write(hd->fd, line, ft_strlen(line));
	write(hd->fd, "\n", 1);
	free(line);
}

static void	heredoc_child(t_shell *sh, t_heredoc *hd)
{
	char	*line;

	set_signals_heredoc();
	sh->in_child = 1;
	while (1)
	{
		line = read_input(sh, get_hd_prompt());
		if (!line)
		{
			heredoc_eof_warning(hd->delim);
			break ;
		}
		if (ft_strcmp(line, hd->delim) == 0)
		{
			free(line);
			break ;
		}
		heredoc_write(sh, hd, line);
	}
	close(hd->fd);
	free(hd->delim);
	free(hd->path);
	child_exit(sh, 0);
}

static int	heredoc_finish(t_shell *sh, t_redir *redir, t_heredoc *hd, int st)
{
	if (st == 0) // if the process exited successfully, open the heredoc file
	{
		redir->fd = open(hd->path, O_RDONLY);
		if (redir->fd < 0)
		{
			print_error("heredoc", strerror(errno), NULL);
			st = 1;
		}
	}
	unlink(hd->path); // unlink - remove the file from the filesystem
	free(hd->path);
	free(hd->delim);
	if (st != 0)
		sh->status = st;
	return (st != 0);
}

static int	heredoc_open(t_shell *sh, t_redir *redir)
{
	t_heredoc	hd;
	pid_t		pid;

	if (heredoc_init(sh, redir, &hd) != 0)
	{
		sh->status = 1;
		return (1);
	}
	pid = fork(); // create a new process to handle the heredoc
	if (pid == 0)
		heredoc_child(sh, &hd);
	close(hd.fd);
	if (pid < 0)
	{
		print_error("fork", strerror(errno), NULL);
		return (heredoc_finish(sh, redir, &hd, 1));
	}
	return (heredoc_finish(sh, redir, &hd, wait_child(pid)));
}

int	read_heredocs(t_shell *sh, t_node *node)
{
	t_redir	*redir;

	if (!node)
		return (0);
	if (read_heredocs(sh, node->left) || read_heredocs(sh, node->right))
		return (1);
	redir = node->redirs;
	while (redir)
	{
		if (redir->type == T_HEREDOC && heredoc_open(sh, redir) != 0)
			return (1);
		redir = redir->next;
	}
	return (0);
}
