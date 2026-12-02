#include "minishell_bonus.h"

static int	is_candidate(char *name, char *pattern)
{
	if (name[0] == '.' && pattern[0] != '.') // if the name starts with a dot and the pattern does not start with a dot, return 0
		return (0);
	return (glob_match(pattern, name));
}

static int	add_match(t_list **matches, char *name)
{
	char	*dup;
	t_list	*item;

	dup = ft_strdup(name);
	if (!dup)
		return (1);
	item = ft_lstnew(dup);
	if (!item)
	{
		free(dup);
		return (1);
	}
	ft_lstadd_back(matches, item);
	return (0);
}

static int	glob_dir(char *pattern, t_list **matches)
{
	DIR				*dir; // DIR is a pointer to a directory stream
	struct dirent	*entry;

	*matches = NULL;
	if (ft_strchr(pattern, '/'))
		return (0);
	dir = opendir("."); // open the current directory
	if (!dir)
		return (0);
	entry = readdir(dir); // read the next entry in the directory
	while (entry)
	{
		if (is_candidate(entry->d_name, pattern)
			&& add_match(matches, entry->d_name) != 0)
		{
			closedir(dir);
			ft_lstclear(matches, free);
			return (1);
		}
		entry = readdir(dir);
	}
	closedir(dir);
	sort_strlist(*matches);
	return (0);
}

static int	glob_field(t_list *field, t_list **out)
{
	t_list	*matches;

	matches = NULL;
	if (has_glob_mark(field->content)
		&& glob_dir(field->content, &matches) != 0) // if the field contains a glob mark and the glob_dir function returns 1, return 1
		return (1);
	if (matches)
	{
		ft_lstadd_back(out, matches);
		free(field->content);
		free(field);
		return (0);
	}
	restore_marks(field->content); // restore the glob marks in the field
	field->next = NULL;
	ft_lstadd_back(out, field);
	return (0);
}

int	expand_glob(t_list **fields)
{
	t_list	*cur;
	t_list	*next;
	t_list	*out;

	out = NULL;
	cur = *fields;
	while (cur)
	{
		next = cur->next;
		if (glob_field(cur, &out) != 0)
		{
			cur->next = next;
			*fields = cur;
			ft_lstclear(fields, free);
			ft_lstclear(&out, free);
			return (1);
		}
		cur = next;
	}
	*fields = out;
	return (0);
}
