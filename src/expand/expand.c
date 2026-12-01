#include "minishell.h"

static void	exp_word(t_exp *e, char *s)
{
	int		i;
	char	quote; // quote character: ' or "

	i = 0;
	quote = 0;
	while (s[i] && !e->error)
	{
		if (!quote && (s[i] == '\'' || s[i] == '"'))
			quote = s[i];
		else if (quote && s[i] == quote)
			quote = 0;
		else if (s[i] == '$' && quote != '\'')
			i += exp_dollar(e, s + i, quote) - 1;
		else
			exp_push(e, s[i], quote != 0);
		if (quote)
			e->active = 1; // set to 1 to indicate that we are in a quoted string
		i++;
	}
	exp_end_field(e);
}

int	expand_word(t_shell *sh, char *word, t_list **out)
{
	t_exp	e;

	ft_bzero(&e, sizeof(e));
	e.sh = sh;
	exp_word(&e, word);
	free(e.buf);
	if (!e.error && expand_glob(&e.fields) != 0)
		e.error = 1;
	*out = NULL;
	if (e.error)
	{
		ft_lstclear(&e.fields, free);
		return (err_ret("malloc", strerror(ENOMEM), NULL, 1));
	}
	*out = e.fields;
	return (0);
}

char	**expand_args(t_shell *sh, t_list *words)
{
	t_list	*all;
	t_list	*fields;
	char	**argv;

	all = NULL;
	while (words)
	{
		if (expand_word(sh, words->content, &fields) != 0)
		{
			ft_lstclear(&all, free);
			return (NULL);
		}
		ft_lstadd_back(&all, fields);
		words = words->next;
	}
	argv = list_to_strs(all);
	if (!argv)
	{
		ft_lstclear(&all, free);
		print_error("malloc", strerror(ENOMEM), NULL);
	}
	else
		ft_lstclear(&all, NULL);
	return (argv); // for example: ["ls", "1", "2", "3"]
}

char	*expand_heredoc_line(t_shell *sh, char *line)
{
	t_exp	e; // expand structure - stores the expanded line
	int		i;

	ft_bzero(&e, sizeof(e));
	e.sh = sh;
	i = 0;
	while (line[i] && !e.error)
	{
		if (line[i] == '$')
			i += exp_dollar(&e, &line[i], '"');
		else
		{
			exp_push(&e, line[i], 1);
			i++;
		}
	}
	free(line);
	if (e.error)
	{
		free(e.buf);
		return (NULL);
	}
	if (!e.buf)
		return (ft_strdup(""));
	return (e.buf);
}
