#include "minishell.h"

static void	flush_error(char *msg)
{
	if (str_append(&msg, "\n") != 0)
		return ;
	write(STDERR_FILENO, msg, ft_strlen(msg)); // write the message to the standard error output
	free(msg);
}

void	print_error(char *a, char *b, char *c)
{
	char	*msg;

	msg = ft_strjoin3(err_color(E_RED), "minishell: ", err_color(E_YELLOW));
	str_append(&msg, a);
	if (b)
		str_append(&msg, ": ");
	str_append(&msg, b);
	if (c)
		str_append(&msg, ": ");
	str_append(&msg, c);
	str_append(&msg, err_color(E_RESET));
	flush_error(msg); // for example msg = "minishell: ls: 1: not a valid identifier", flush_error = "minishell: ls: 1: not a valid identifier\n"
}

void	print_msg(char *a, char *b, char *c, char *d)
{
	char	*msg;

	msg = ft_strjoin3(err_color(E_RED), "minishell: ", err_color(E_YELLOW)); // for example msg = "minishell: ls: 1: not a valid identifier", err_color(E_RED) = "\033[31m", err_color(E_YELLOW) = "\033[33m", err_color(E_RESET) = "\033[0m"
	str_append(&msg, a);
	str_append(&msg, b);
	str_append(&msg, c);
	str_append(&msg, d);
	str_append(&msg, err_color(E_RESET));
	flush_error(msg); // for example msg = "minishell: ls: 1: not a valid identifier", flush_error = "minishell: ls: 1: not a valid identifier\n"
}

int	err_ret(char *a, char *b, char *c, int ret)
{
	print_error(a, b, c);
	return (ret); // for example a = "ls", b = "1", c = "not a valid identifier", ret = 1, err_ret = "minishell: ls: 1: not a valid identifier"
}

int	identifier_error(char *cmd, char *arg)
{
	print_msg(cmd, ": `", arg, "': not a valid identifier"); // for example cmd = "ls", arg = "1", print_msg = "minishell: ls: `1': not a valid identifier"
	return (1);
}
