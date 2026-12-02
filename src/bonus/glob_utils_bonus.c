#include "minishell_bonus.h"

int	glob_match(char *pattern, char *str)
{
	if (*pattern == GLOB_MARK)
	{
		while (*pattern == GLOB_MARK)
			pattern++;
		if (!*pattern)
			return (1);
		while (*str)
		{
			if (glob_match(pattern, str))
				return (1);
			str++;
		}
		return (0);
	}
	if (!*pattern)
		return (!*str);
	if (*pattern != *str)
		return (0);
	return (glob_match(pattern + 1, str + 1));
}

int	has_glob_mark(char *s)
{
	while (*s)
	{
		if (*s == GLOB_MARK)
			return (1);
		s++;
	}
	return (0);
}

void	sort_strlist(t_list *lst)
{
	t_list	*cur;
	void	*tmp; // temporary variable to swap the contents of the list
	int		swapped; // flag to check if the list is sorted

	swapped = 1;
	while (swapped)
	{
		swapped = 0;
		cur = lst;
		while (cur && cur->next)
		{
			if (ft_strcmp(cur->content, cur->next->content) > 0)
			{
				tmp = cur->content;
				cur->content = cur->next->content;
				cur->next->content = tmp;
				swapped = 1;
			}
			cur = cur->next;
		}
	}
}
