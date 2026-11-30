#include "minishell.h"

t_env	*env_find(t_env *env, char *key)
{
	while (env)
	{
		if (ft_strcmp(env->key, key) == 0)
			return (env);
		env = env->next;
	}
	return (NULL);
}

char	*env_get(t_env *env, char *key)
{
	t_env	*node;

	node = env_find(env, key);
	if (!node)
		return (NULL);
	return (node->value);
}

void	env_free(t_env *env)
{
	t_env	*next;

	while (env)
	{
		next = env->next;
		free(env->key);
		free(env->value);
		free(env);
		env = next;
	}
}

static int	env_count_set(t_env *env)
{
	int	n;

	n = 0;
	while (env)
	{
		n += (env->value != NULL); // if env->value is not NULL, add 1 to n, otherwise add 0 to n
		env = env->next;
	}
	return (n); // for example n = 2, env_count_set = 2
}

char	**env_to_array(t_env *env)
{
	char	**arr;
	int		n;

	arr = ft_calloc(env_count_set(env) + 1, sizeof(char *));
	n = 0;
	while (arr && env)
	{
		if (env->value)
			arr[n] = ft_strjoin3(env->key, "=", env->value); // for example env->key = "PATH", env->value = "/bin", arr[n] = "PATH=/bin"
		if (env->value && !arr[n])
		{
			free_strs(arr);
			return (NULL);
		}
		n += (env->value != NULL);
		env = env->next; 
	}
	return (arr); // for example arr = ["PATH=/bin", "HOME=/home", NULL]
}
