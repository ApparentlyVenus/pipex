/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   pipex.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: odana <odana@student.42.fr>                +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/06/21 23:37:07 by odana             #+#    #+#             */
/*   Updated: 2025/06/25 11:21:30 by odana            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../inc/pipex.h"

void	execute_command(t_node *node, char **envp, t_node *head)
{
	char	*path;

	if (!node->args || !*node->args || !**node->args)
		perror_exit("empty command", 127, head);
	path = find_path(node->args[0], envp);
	if (!path)
		perror_exit("command not found", 127, head);
	trace_log("child: execve %s", path);
	if (execve(path, node->args, envp) == -1)
	{
		free(path);
		perror_exit("execve", 127, head);
	}
}

int	count_commands(t_node *head)
{
	t_node	*current;
	int		count;

	count = 0;
	current = head;
	while (current)
	{
		if (current->type == NODE_CMD)
			count++;
		current = current->next;
	}
	return (count);
}

void	handle_child_process(t_exec *exec, t_node *cmd,
	t_node *head, char **envp)
{
	t_node	*tail;

	tail = find_tail(head);
	trace_log("child %d: started, parent is %d",
		exec->cmd_index + 1, getppid());
	if (exec->pids)
	{
		free(exec->pids);
		exec->pids = NULL;
	}
	if (exec->cmd_index > 0)
	{
		trace_log("child %d: stdin <- pipe (fd %d)",
			exec->cmd_index + 1, exec->prev_fd);
		dup2(exec->prev_fd, STDIN_FILENO);
		close(exec->prev_fd);
	}
	else
	{
		if (head->type == NODE_HEREDOC)
			trace_log("child 1: stdin <- here_doc until %s", head->value);
		else
			trace_log("child 1: stdin <- %s", head->value);
		setup_input(head);
	}
	if (exec->cmd_index < exec->cmd_count - 1)
	{
		close(exec->pipe_fd[0]);
		trace_log("child %d: stdout -> pipe (fd %d)",
			exec->cmd_index + 1, exec->pipe_fd[1]);
		dup2(exec->pipe_fd[1], STDOUT_FILENO);
		close(exec->pipe_fd[1]);
	}
	else
	{
		trace_log("child %d: stdout -> %s",
			exec->cmd_index + 1, tail->value);
		if (setup_output(tail, head) != 0)
			perror_exit("outfile", 1, head);
	}
	execute_command(cmd, envp, head);
}

void	process_command(t_exec *exec, t_node *cmd,
	t_node *head, char **envp)
{
	if (exec->cmd_index < exec->cmd_count - 1)
	{
		if (pipe(exec->pipe_fd) == -1)
			perror_exit("pipe", 1, NULL);
		trace_log("parent: pipe created, read fd %d, write fd %d",
			exec->pipe_fd[0], exec->pipe_fd[1]);
	}
	exec->pids[exec->cmd_index] = fork();
	if (exec->pids[exec->cmd_index] == -1)
		perror_exit("fork", 1, NULL);
	if (exec->pids[exec->cmd_index] == 0)
		handle_child_process(exec, cmd, head, envp);
	trace_log("parent: forked child %d (pid %d)",
		exec->cmd_index + 1, exec->pids[exec->cmd_index]);
	if (exec->prev_fd != -1)
		close(exec->prev_fd);
	if (exec->cmd_index < exec->cmd_count - 1)
	{
		close(exec->pipe_fd[1]);
		exec->prev_fd = exec->pipe_fd[0];
	}
	exec->cmd_index++;
}
