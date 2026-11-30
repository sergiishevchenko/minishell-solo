#include "minishell.h"

int	expand_glob(t_list **fields)
{
	t_list	*cur;

	cur = *fields;
	while (cur)
	{
		restore_marks(cur->content);
		cur = cur->next;
	}
	return (0);
}
