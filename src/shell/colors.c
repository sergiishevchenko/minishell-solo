#include "minishell.h"

char	*err_color(char *code)
{
	if (isatty(STDERR_FILENO))
		return (code);
	return ("");
}

void	put_err_colored(char *color, char *text)
{
	char	*msg;

	msg = ft_strjoin3(err_color(color), text, err_color(E_RESET));
	if (str_append(&msg, "\n") != 0)
		return ;
	write(STDERR_FILENO, msg, ft_strlen(msg));
	free(msg);
}

void	heredoc_eof_warning(char *delim)
{
	char	*tag;

	tag = ft_strdup("warning: ");
	if (!tag)
		return ;
	print_msg(tag, "here-document delimited by end-of-file (wanted `",
		delim, "')");
	free(tag);
}
