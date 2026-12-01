#include "minishell.h"

int	is_redir(t_tok type)
{
	return (type == T_IN || type == T_OUT
		|| type == T_APPEND || type == T_HEREDOC);
}

static int	add_word(t_parser *p, t_node *node)
{
	t_list	*item;

	item = ft_lstnew(p->cur->value); // p->cur->value is a pointer to the value of the current token
	if (!item)
		return (parse_alloc_error(p));
	p->cur->value = NULL;
	ft_lstadd_back(&node->words, item); // add the item to the end of the list
	p->cur = p->cur->next;
	return (0);
}

static void	redir_add_back(t_redir **list, t_redir *redir)
{
	t_redir	*cur;

	if (!*list)
	{
		*list = redir;
		return ;
	}
	cur = *list;
	while (cur->next)
		cur = cur->next;
	cur->next = redir;
}

int	add_redir(t_parser *p, t_redir **list)
{
	t_redir	*redir;

	if (!p->cur->next || p->cur->next->type != T_WORD) // if the next token is not a word, return a syntax error
	{
		p->cur = p->cur->next;
		return (syntax_error(p));
	}
	redir = ft_calloc(1, sizeof(t_redir));
	if (!redir)
		return (parse_alloc_error(p));
	redir->type = p->cur->type;
	redir->fd = -1;
	redir->target = p->cur->next->value;
	p->cur->next->value = NULL;
	p->cur = p->cur->next->next;
	redir_add_back(list, redir); // add the redir to the end of the list
	return (0);
}

t_node	*parse_simple(t_parser *p)
{
	t_node	*node;

	node = node_new(p, N_CMD);
	if (!node)
		return (NULL);
	while (!p->error && p->cur
		&& (p->cur->type == T_WORD || is_redir(p->cur->type))) // if the current token is a word or a redirection, add it to the node
	{
		if (p->cur->type == T_WORD)
			add_word(p, node); // add the word to the node
		else
			add_redir(p, &node->redirs); // add the redir to the node
	}
	if (!p->error && !node->words && !node->redirs) // if the node has no words or redirs, return a syntax error
		syntax_error(p);
	return (node);
}
