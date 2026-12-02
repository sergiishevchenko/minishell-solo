#include "minishell.h"

static int	export_append(t_shell *sh, char *key, char *value)
{
	char	*joined;
	int		ret;

	if (!env_get(sh->env, key))
		return (env_set(&sh->env, key, value));
	joined = ft_strjoin(env_get(sh->env, key), value); // for example: key = "HOME" and value = "/home/user" -> joined is "/home/user"
	if (!joined)
		return (1);
	ret = env_set(&sh->env, key, joined);
	free(joined);
	return (ret); // for example: key = "HOME" and value = "/home/user" -> ret is 0
}

static char	*export_key(char *arg, char *eq, int *append)
{
	char	*key;
	size_t	len;

	*append = 0;
	if (!eq) // if the argument is not equal to the key, return the argument
		return (ft_strdup(arg));
	key = ft_substr(arg, 0, eq - arg);
	if (!key)
		return (NULL);
	len = ft_strlen(key);
	if (len > 0 && key[len - 1] == '+') // if the key ends with a plus, set the append flag to 1
	{
		key[len - 1] = '\0';
		*append = 1;
	}
	return (key); // for example: arg = "HOME=/home/user" -> key is "HOME"
}

static int	export_arg(t_shell *sh, char *arg)
{
	char	*eq;
	char	*key;
	int		append;
	int		ret;

	eq = ft_strchr(arg, '=');
	key = export_key(arg, eq, &append); // for example: arg = "HOME=/home/user" -> key is "HOME"
	if (!key)
		return (err_ret("export", strerror(ENOMEM), NULL, 1));
	if (!is_valid_identifier(key))
	{
		free(key);
		return (identifier_error("export", arg));
	}
	ret = 0;
	if (!eq && !env_find(sh->env, key))
		ret = env_set(&sh->env, key, NULL);
	else if (eq && append) // if the argument is equal to the key and the append flag is set, append the value to the key
		ret = export_append(sh, key, eq + 1);
	else if (eq) // if the argument is equal to the key, set the value to the key
		ret = env_set(&sh->env, key, eq + 1);
	free(key);
	if (ret != 0)
		return (err_ret("export", strerror(ENOMEM), NULL, 1));
	return (0);
}

int	builtin_export(t_shell *sh, char **argv)
{
	int	status;
	int	i;

	if (!argv[1])
		return (print_export(sh->env));
	status = 0;
	i = 1;
	while (argv[i])
	{
		if (export_arg(sh, argv[i]) != 0)
			status = 1;
		i++;
	}
	return (status); // for example: argv = ["export", "HOME=/home/user"] -> status is 0
}
