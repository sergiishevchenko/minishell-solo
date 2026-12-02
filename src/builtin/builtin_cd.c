#include "minishell.h"

static void	update_pwd_vars(t_shell *sh, char *new_pwd)
{
	char	*old;

	old = env_get(sh->env, "PWD");
	if (old)
		env_set(&sh->env, "OLDPWD", old); // OLDPWD is the old directory
	if (new_pwd)
		env_set(&sh->env, "PWD", new_pwd); // PWD is the new directory
}

static int	change_dir(t_shell *sh, char *path)
{
	char	*target;
	char	*cwd;

	target = logical_path(sh, path); // for example: cd ../.. -> target is the parent directory of the current directory
	if (target && chdir(target) == 0)
	{
		update_pwd_vars(sh, target); // update the PWD and OLDPWD variables
		free(target);
		return (0);
	}
	free(target);
	if (chdir(path) != 0)
		return (err_ret("cd", path, strerror(errno), 1));
	cwd = getcwd(NULL, 0); // get the current working directory
	update_pwd_vars(sh, cwd);
	free(cwd);
	return (0);
}

int	builtin_cd(t_shell *sh, char **argv)
{
	char	*path;

	if (argv[1] && argv[2])
		return (err_ret("cd", "too many arguments", NULL, 1));
	path = argv[1];
	if (!path)
	{
		path = env_get(sh->env, "HOME");
		if (!path)
			return (err_ret("cd", "HOME not set", NULL, 1));
	}
	if (!path[0])
		return (0);
	return (change_dir(sh, path)); // for example: cd ../.. -> change to the parent directory of the current directory
}
