#include "minishell.h"

int	is_builtin(char *name)
{
	return (!ft_strcmp(name, "echo") || !ft_strcmp(name, "cd")
		|| !ft_strcmp(name, "pwd") || !ft_strcmp(name, "export")
		|| !ft_strcmp(name, "unset") || !ft_strcmp(name, "env")
		|| !ft_strcmp(name, "exit"));
}

int	run_builtin(t_shell *sh, char **argv)
{
	if (!ft_strcmp(argv[0], "echo"))
		return (builtin_echo(argv));
	if (!ft_strcmp(argv[0], "cd"))
		return (builtin_cd(sh, argv));
	if (!ft_strcmp(argv[0], "pwd"))
		return (builtin_pwd(sh));
	if (!ft_strcmp(argv[0], "export"))
		return (builtin_export(sh, argv));
	if (!ft_strcmp(argv[0], "unset"))
		return (builtin_unset(sh, argv));
	if (!ft_strcmp(argv[0], "env"))
		return (builtin_env(sh, argv));
	return (builtin_exit(sh, argv));
}

int	is_valid_identifier(char *s)
{
	int	i;

	if (!s || (!ft_isalpha(s[0]) && s[0] != '_'))
		return (0);
	i = 1;
	while (s[i])
	{
		if (!ft_isalnum(s[i]) && s[i] != '_')
			return (0);
		i++;
	}
	return (1);
}
