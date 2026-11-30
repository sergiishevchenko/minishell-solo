#include "minishell.h"

int	str_push(char **s, char c)
{
	char	*res;
	size_t	len;

	len = 0;
	if (*s)
		len = ft_strlen(*s);
	res = malloc(len + 2);
	if (!res)
	{
		free(*s);
		*s = NULL;
		return (1);
	}
	if (*s)
		ft_memcpy(res, *s, len);
	res[len] = c;
	res[len + 1] = '\0';
	free(*s);
	*s = res;
	return (0);
}

int	str_append(char **s, char *add)
{
	char	*res;

	if (!*s)
		return (1); // if *s is NULL, return 1, otherwise return 0
	if (!add)
		return (0); // if add is NULL, return 0, otherwise return 1
	res = ft_strjoin(*s, add);
	free(*s);
	*s = res;
	return (res == NULL); // if res is NULL, return 1, otherwise return 0
}

char	*ft_strjoin3(char *a, char *b, char *c)
{
	char	*res;

	res = ft_strdup(a);
	if (str_append(&res, b) != 0 || str_append(&res, c) != 0)
		return (NULL);
	return (res); // for example a = "hello", b = "world", c = "!", res = "hello world !"
}

char	**list_to_strs(t_list *lst)
{
	char	**arr;
	int		i;

	arr = ft_calloc(ft_lstsize(lst) + 1, sizeof(char *)); // arr - array of strings of size ft_lstsize(lst) + 1
	if (!arr)
		return (NULL);
	i = 0;
	while (lst)
	{
		arr[i] = lst->content;
		lst = lst->next;
		i++;
	}
	return (arr);
}

void	free_strs(char **arr)
{
	int	i;

	if (!arr)
		return ;
	i = 0;
	while (arr[i])
	{
		free(arr[i]);
		i++;
	}
	free(arr);
}
