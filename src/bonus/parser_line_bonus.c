#include "minishell.h"

static t_node	*parse_subshell(t_parser *p)
{
	t_node	*node;

	node = node_new(p, N_SUBSHELL);
	if (!node)
		return (NULL);
	p->cur = p->cur->next;
	node->left = parse_line(p);
	if (p->error)
		return (node);
	if (!p->cur || p->cur->type != T_RPAREN)
	{
		syntax_error(p);
		return (node);
	}
	p->cur = p->cur->next;
	while (!p->error && p->cur && is_redir(p->cur->type))
		add_redir(p, &node->redirs);
	return (node);
}

t_node	*parse_command(t_parser *p)
{
	if (p->cur && p->cur->type == T_LPAREN)
		return (parse_subshell(p));
	return (parse_simple(p));
}

t_node	*parse_line(t_parser *p)
{
	t_node	*left;
	t_node	*node;
	t_ntype	type;

	left = parse_pipeline(p);
	while (!p->error && p->cur
		&& (p->cur->type == T_AND || p->cur->type == T_OR))
	{
		type = N_OR; // if the current token is an OR, set the type to OR
		if (p->cur->type == T_AND)
			type = N_AND; // if the current token is an AND, set the type to AND
		node = node_new(p, type);
		if (!node)
			return (left);
		node->left = left;
		left = node;
		p->cur = p->cur->next;
		node->right = parse_pipeline(p);
	}
	return (left);
}
