#include "minishell.h"

static int	exec_failure(char *cmd)
{
	int	code;

	code = 126;
	if (errno == ENOENT) // if the error is "Command not found", set the code to 127
		code = 127;
	print_error(cmd, strerror(errno), NULL);
	return (code);
}

void	exec_external(t_shell *sh)
{
	char	*path; // for example: path = "/bin/ls"
	char	**argv; // for example: argv = ["ls", "-l", NULL]
	char	**envp; // for example: envp = ["PATH=/bin", "HOME=/home", NULL]
	int		status;

	path = resolve_cmd(sh, sh->argv[0], &status); // for example: sh->argv[0] = "ls", resolve_cmd = "/bin/ls"
	if (!path)
		child_exit(sh, status);
	envp = env_to_array(sh->env); // for example: envp = ["PATH=/bin", "HOME=/home", NULL]
	argv = sh->argv; // for example: argv = ["ls", "-l", NULL]
	sh->argv = NULL;
	shell_cleanup(sh);
	execve(path, argv, envp); // execute the command with the path, argv, and envp 
	status = exec_failure(argv[0]); // for example: argv[0] = "ls", exec_failure = "minishell: ls: Permission denied"
	free(path);
	free_strs(argv);
	free_strs(envp);
	exit(status);
}
