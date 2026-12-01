#include "minishell.h"

static int	redir_path(t_shell *sh, t_redir *redir, char **path)
{
	t_list	*fields; // for example: "ls", "1", "2", "3"

	if (expand_word(sh, redir->target, &fields) != 0) // for example: expand_word("ls", &fields) -> "ls", "1", "2", "3"
		return (1);
	if (!fields || fields->next) // if fields is NULL or has more than one element
	{
		ft_lstclear(&fields, free);
		return (err_ret(redir->target, "ambiguous redirect", NULL, 1));
	}
	*path = fields->content;
	ft_lstclear(&fields, NULL);
	return (0);
}

static int	open_redir(t_redir *redir, char *path)
{
	int	fd;

	if (redir->type == T_IN) // if the redirection type is input
		fd = open(path, O_RDONLY);
	else if (redir->type == T_OUT) // if the redirection type is output
		fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644); // open the file in write only mode, create it if it doesn't exist, truncate it if it does
	else
		fd = open(path, O_WRONLY | O_CREAT | O_APPEND, 0644); // open the file in write only mode, create it if it doesn't exist, append to it if it does
	if (fd < 0)
		print_error(path, strerror(errno), NULL);
	free(path);
	return (fd);
}

static int	apply_one(t_shell *sh, t_redir *redir)
{
	char	*path;
	int		fd;
	int		target;

	if (redir->type == T_HEREDOC)
		return (dup2(redir->fd, STDIN_FILENO) < 0);
	if (redir_path(sh, redir, &path) != 0)
		return (1);
	fd = open_redir(redir, path);
	if (fd < 0)
		return (1);
	target = STDOUT_FILENO; // set target to stdout
	if (redir->type == T_IN)
		target = STDIN_FILENO; // set target to stdin
	if (dup2(fd, target) < 0)
	{
		close(fd);
		return (err_ret("dup2", strerror(errno), NULL, 1));
	}
	close(fd);
	return (0);
}

int	apply_redirs(t_shell *sh, t_redir *redir)
{
	while (redir) // apply redirections one by one
	{
		if (apply_one(sh, redir) != 0)
			return (1);
		redir = redir->next;
	}
	return (0);
}
