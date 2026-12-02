#include "minishell.h"

int	builtin_pwd(t_shell *sh)
{
	char	*cwd; // current working directory in the filesystem
	char	*pwd; // current working directory in the environment variables

	pwd = env_get(sh->env, "PWD");
	if (pwd && pwd[0] == '/' && same_dir(pwd, "."))
	{
		ft_putendl_fd(pwd, STDOUT_FILENO);
		return (0);
	}
	cwd = getcwd(NULL, 0);
	if (!cwd)
	{
		if (!pwd)
			return (err_ret("pwd", strerror(errno), NULL, 1));
		ft_putendl_fd(pwd, STDOUT_FILENO);
		return (0);
	}
	ft_putendl_fd(cwd, STDOUT_FILENO);
	free(cwd);
	return (0);
}

int	builtin_env(t_shell *sh, char **argv)
{
	t_env	*cur;
	char	*line;

	if (argv[1])
		return (err_ret("env", argv[1], "No such file or directory", 127));
	cur = sh->env;
	while (cur)
	{
		if (cur->value)
		{
			line = ft_strjoin3(cur->key, "=", cur->value); // for example: key = "HOME" and value = "/home/user" -> line is "HOME=/home/user"
			if (!line)
				return (err_ret("env", strerror(ENOMEM), NULL, 1));
			ft_putendl_fd(line, STDOUT_FILENO);
			free(line);
		}
		cur = cur->next;
	}
	return (0);
}
