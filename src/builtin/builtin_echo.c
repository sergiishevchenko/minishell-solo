#include "minishell.h"

static int	is_n_flag(char *arg)
{
	int	i;

	if (arg[0] != '-' || arg[1] != 'n') // if the argument is not a -n flag, return 0
		return (0);
	i = 1;
	while (arg[i] == 'n')
		i++;
	return (arg[i] == '\0');
}

static char	*join_args(char **argv, int newline)
{
	char	*out;
	int		i;

	out = ft_strdup("");
	i = 0;
	while (argv[i])
	{
		str_append(&out, argv[i]);
		if (argv[i + 1]) // if the next argument is not null, add a space
			str_append(&out, " ");
		i++;
	}
	if (newline)
		str_append(&out, "\n");
	return (out); // for example: argv = ["echo", "hello", "world"] -> out is "hello world"
}

int	builtin_echo(char **argv)
{
	char	*out;
	int		newline;
	int		i;

	newline = 1;
	i = 1;
	while (argv[i] && is_n_flag(argv[i]))
	{
		newline = 0;
		i++;
	}
	out = join_args(argv + i, newline);
	if (!out)
		return (err_ret("echo", strerror(ENOMEM), NULL, 1));
	write(STDOUT_FILENO, out, ft_strlen(out)); // write the output to the standard output
	free(out);
	return (0);
}
