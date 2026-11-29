#include "minishell.h"

char	*remove_quotes(char *s)
{
	char	*res;
	char	quote;
	int		i;
	int		j;

	res = ft_calloc(ft_strlen(s) + 1, sizeof(char));
	if (!res)
		return (NULL);
	quote = 0;
	i = -1;
	j = 0;
	while (s[++i])
	{
		if (!quote && (s[i] == '\'' || s[i] == '"'))
			quote = s[i];
		else if (quote && s[i] == quote)
			quote = 0;
		else
		{
			res[j] = s[i];
			j++;
		}
	}
	return (res);
}

static char	*heredoc_path(t_shell *sh, int *fd)
{
	char	*num;
	char	*path;

	while (1)
	{
		num = ft_itoa(sh->hd_count);
		sh->hd_count++;
		if (!num)
			return (NULL);
		path = ft_strjoin(HD_PREFIX, num);
		free(num);
		if (!path)
			return (NULL);
		*fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
		if (*fd >= 0)
			return (path);
		free(path);
		if (errno != EEXIST)
			return (NULL);
	}
}

int	heredoc_init(t_shell *sh, t_redir *redir, t_heredoc *hd)
{
	hd->quoted = (ft_strchr(redir->target, '\'')
			|| ft_strchr(redir->target, '"'));
	hd->delim = remove_quotes(redir->target);
	if (!hd->delim)
		return (err_ret("malloc", strerror(ENOMEM), NULL, 1));
	hd->path = heredoc_path(sh, &hd->fd);
	if (!hd->path)
	{
		free(hd->delim);
		return (err_ret("heredoc", strerror(errno), NULL, 1));
	}
	return (0);
}
