#ifndef MINISHELL_BONUS_H
# define MINISHELL_BONUS_H

# include "minishell.h"

int		glob_match(char *pattern, char *str);
int		has_glob_mark(char *s);
void	sort_strlist(t_list *lst);

#endif
