#include "minishell.h"

int	builtin_unset(t_shell *sh, char **argv)
{
	int	status;
	int	i;

	status = 0;
	i = 1;
	while (argv[i])
	{
		if (!is_valid_identifier(argv[i]))
			status = identifier_error("unset", argv[i]); // for example: argv[i] = "HOME+" -> status is 1
		else
			env_unset(&sh->env, argv[i]); // for example: argv[i] = "HOME" -> env_unset(&sh->env, "HOME")
		i++;
	}
	return (status);
}

static int	parse_digits(char *s, int *i, int neg, unsigned long long *acc)
{
	unsigned long long	limit;
	int					digit;

	limit = LLONG_MAX; // for example: limit is 9223372036854775807
	if (neg)
		limit = (unsigned long long)LLONG_MAX + 1; // for example: limit is 9223372036854775808
	if (!ft_isdigit(s[*i]))
		return (0);
	*acc = 0;
	while (ft_isdigit(s[*i]))
	{
		digit = s[*i] - '0';
		if (*acc > (limit - digit) / 10) // if the accumulated value is greater than the limit, return 0
			return (0);
		*acc = *acc * 10 + digit; // for example: acc is 1 and digit is 2 -> acc is 12
		(*i)++;
	}
	return (1);
}

static int	parse_exit_code(char *s, unsigned char *code)
{
	unsigned long long	acc; // for example: acc is 12
	int					negative;
	int					i;

	i = 0;
	while (ft_isspace(s[i]))
		i++;
	negative = (s[i] == '-');
	if (s[i] == '-' || s[i] == '+')
		i++;
	if (!parse_digits(s, &i, negative, &acc)) // for example: s = "123" -> acc is 123
		return (0);
	while (ft_isspace(s[i]))
		i++;
	if (s[i])
		return (0);
	if (negative)
		acc = -acc;
	*code = (unsigned char)acc;
	return (1);
}

int	builtin_exit(t_shell *sh, char **argv)
{
	unsigned char	code;

	if (sh->interactive && !sh->in_child)
		put_err_colored(E_CYAN, "exit");
	code = (unsigned char)sh->status;
	if (argv[1] && !parse_exit_code(argv[1], &code))
	{
		print_error("exit", argv[1], "numeric argument required");
		code = 2;
	}
	else if (argv[1] && argv[2])
		return (err_ret("exit", "too many arguments", NULL, 1));
	child_exit(sh, code);
	return (0);
}
