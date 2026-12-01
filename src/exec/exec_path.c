#include "minishell.h"

static int	is_directory(char *path)
{
	struct stat	st; // file metadata from stat(): mode, size, … — we need st_mode for S_ISDIR

	if (stat(path, &st) != 0)
		return (0);
	return (S_ISDIR(st.st_mode)); // S_ISDIR - macro: nonzero if st_mode says "directory"
}

static char	*cmd_error(char *cmd, char *msg, int code, int *status)
{
	print_error(cmd, msg, NULL);
	*status = code;
	return (NULL);
}

static char	*check_direct(char *cmd, int *status)
{
	char	*path;

	if (access(cmd, F_OK) != 0) // access() - check if file exists
		return (cmd_error(cmd, strerror(errno), 127, status));
	if (is_directory(cmd))
		return (cmd_error(cmd, "Is a directory", 126, status));
	if (access(cmd, X_OK) != 0)
		return (cmd_error(cmd, strerror(errno), 126, status));
	path = ft_strdup(cmd);
	if (!path)
		return (cmd_error("malloc", strerror(ENOMEM), 1, status));
	return (path);
}

static char	*search_path(char **dirs, char *cmd, int *status)
{
	char	*full;
	int		denied;
	int		i;

	denied = 0;
	i = 0;
	while (dirs[i])
	{
		full = ft_strjoin3(dirs[i], "/", cmd); // for example: /bin/ls
		if (!full)
			return (cmd_error("malloc", strerror(ENOMEM), 1, status));
		if (!is_directory(full) && access(full, X_OK) == 0)
			return (full);
		if (!is_directory(full) && access(full, F_OK) == 0)
			denied = 1; // set to 1 if file exists but is not executable
		free(full);
		i++;
	}
	if (denied)
		return (cmd_error(cmd, "Permission denied", 126, status));
	return (cmd_error(cmd, "command not found", 127, status));
}

char	*resolve_cmd(t_shell *sh, char *cmd, int *status)
{
	char	*path_var;
	char	**dirs;
	char	*res;

	if (!cmd[0])
		return (cmd_error(cmd, "command not found", 127, status));
	path_var = env_get(sh->env, "PATH");
	if (ft_strchr(cmd, '/') || !path_var || !path_var[0])
		return (check_direct(cmd, status));
	dirs = ft_split(path_var, ':');
	if (!dirs)
		return (cmd_error("malloc", strerror(ENOMEM), 1, status));
	res = search_path(dirs, cmd, status); 
	free_strs(dirs);
	return (res); // for example: /bin/ls
}
