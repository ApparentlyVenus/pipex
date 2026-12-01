#include "../inc/pipex.h"
#include <stdarg.h>

void	trace_log(const char *format, ...)
{
	char	line[256];
	int		length;
	va_list	args;

	if (!getenv("PIPEX_TRACE"))
		return ;
	length = snprintf(line, sizeof(line), "[pid %d] ", getpid());
	va_start(args, format);
	vsnprintf(line + length, sizeof(line) - length - 1, format, args);
	va_end(args);
	length = ft_strlen(line);
	line[length] = '\n';
	write(STDERR_FILENO, line, length + 1);
}
