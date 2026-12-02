#include "minishell.h"

static void	sort_env(t_env **arr, int n)
{
	t_env	*tmp;
	int		i; // index of the current element
	int		j; // index of the next element

	i = 0;
	while (i < n)
	{
		j = 0;
		while (j < n - i - 1) // compare the current element with the next element
		{
			if (ft_strcmp(arr[j]->key, arr[j + 1]->key) > 0)
			{
				tmp = arr[j];
				arr[j] = arr[j + 1];
				arr[j + 1] = tmp;
			}
			j++;
		}
		i++;
	}
}

static char	*export_line(t_env *env)
{
	char	*line;
	int		i;

	line = ft_strjoin("declare -x ", env->key); // declare -x <key>
	if (!env->value || !line)
		return (line);
	str_append(&line, "=\"");
	i = 0;
	while (line && env->value[i])
	{
		if (ft_strchr("\"\\$`", env->value[i]))
			str_push(&line, '\\');
		if (line)
			str_push(&line, env->value[i]);
		i++;
	}
	str_append(&line, "\"");
	return (line);
}

static int	env_count(t_env *env)
{
	int	n;

	n = 0;
	while (env)
	{
		n++;
		env = env->next;
	}
	return (n);
}

static t_env	**env_sorted(t_env *env, int n)
{
	t_env	**arr;
	int		i;

	arr = malloc(sizeof(t_env *) * (n + 1));
	if (!arr)
		return (NULL);
	i = 0;
	while (i < n)
	{
		arr[i] = env;
		env = env->next;
		i++;
	}
	sort_env(arr, n); // for example, arr = [b, a, c] -> [a, b, c]
	return (arr);
}

int	print_export(t_env *env)
{
	t_env	**arr;
	char	*line;
	int		n;
	int		i;

	n = env_count(env);
	arr = env_sorted(env, n);
	if (!arr)
		return (err_ret("export", strerror(ENOMEM), NULL, 1));
	i = -1;
	while (++i < n)
	{
		if (ft_strcmp(arr[i]->key, "_") == 0)
			continue ;
		line = export_line(arr[i]); // for example, arr[i] = {key = "a", value = "1"} -> "declare -x a=\"1\""
		if (line)
			ft_putendl_fd(line, STDOUT_FILENO);
		free(line);
	}
	free(arr);
	return (0);
}
