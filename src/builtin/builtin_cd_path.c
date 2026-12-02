#include "minishell.h"

static void	pop_component(char *path)
{
	size_t	len;

	len = ft_strlen(path);
	while (len > 1 && path[len - 1] != '/') // remove the last component of the path
		len--;
	if (len > 1)
		len--;
	path[len] = '\0';
}

static int	push_component(char **path, char *start, size_t len)
{
	char	*part;
	int		ret;

	if (len == 0 || (len == 1 && start[0] == '.')) // if the path is empty or the path is a single dot, return 0
		return (0);
	if (len == 2 && start[0] == '.' && start[1] == '.') // if the path is a single dot and a single dot, return 0
	{
		pop_component(*path);
		return (0);
	}
	part = ft_substr(start, 0, len); // create a new string with the length of the path
	if (!part)
		return (1);
	ret = 0;
	if (ft_strcmp(*path, "/") != 0)
		ret = str_append(path, "/");
	if (ret == 0)
		ret = str_append(path, part);
	free(part);
	return (ret);
}

static char	*normalize_path(char *raw)
{
	char	*res;
	size_t	len;
	int		i;

	res = ft_strdup("/");
	i = 0;
	while (res && raw[i]) // while the result is not null and the raw path is not empty
	{
		len = 0;
		while (raw[i + len] && raw[i + len] != '/') // while the raw path is not empty and the raw path is not a slash
			len++;
		if (push_component(&res, raw + i, len) != 0)
		{
			free(res);
			return (NULL);
		}
		i += len;
		if (raw[i] == '/')
			i++;
	}
	return (res); // for example: cd ../.. -> res is the parent directory of the current directory
}

char	*logical_path(t_shell *sh, char *path)
{
	char	*base;
	char	*raw;
	char	*res;

	if (path[0] == '/')
		return (normalize_path(path));
	base = NULL;
	if (env_get(sh->env, "PWD") && env_get(sh->env, "PWD")[0] == '/')
		base = ft_strdup(env_get(sh->env, "PWD"));
	else
		base = getcwd(NULL, 0);
	if (!base)
		return (NULL);
	raw = ft_strjoin3(base, "/", path); // for example: a=/home/user/test and b=../.. -> raw is /home/user/test/../..
	free(base);
	if (!raw)
		return (NULL);
	res = normalize_path(raw); // for example: raw is /home/user/test/../.. -> res is /home/user/..
	free(raw);
	return (res);
}

/**
 * Returns 1 if paths a and b refer to the same directory on disk.
 *
 * On success, stat(path, &buf) fills struct stat with metadata, e.g.
 * st_dev, st_ino, st_mode, st_nlink, st_uid, st_gid, st_size, timestamps.
 * It does not open/read file contents.
 *
 * sa / sb  - buffers filled by stat for paths a and b.
 * st_dev   - device (disk/partition) that holds the inode.
 * st_ino   - inode number within that device.
 *
 * Same directory <=> same st_dev and same st_ino (paths may differ).
 */
int	same_dir(char *a, char *b)
{
	struct stat	sa;
	struct stat	sb;

	if (!a || !b || stat(a, &sa) != 0 || stat(b, &sb) != 0)
		return (0);
	return (sa.st_ino == sb.st_ino && sa.st_dev == sb.st_dev);
}
