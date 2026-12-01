# pipex

A C implementation of shell pipelines, written for the 42 curriculum. It connects commands with pipes using `fork`, `pipe`, `dup2`, `execve` and `waitpid`.

```sh
./pipex infile "cmd1" "cmd2" outfile
```

does the same job as

```sh
< infile cmd1 | cmd2 > outfile
```

## Build

You need `gcc`, `make` and a Unix-like system.

```sh
git clone https://github.com/ApparentlyVenus/pipex.git
cd pipex
make
```

| Target | What it does |
|---|---|
| `make` / `make bonus` | Builds libft if needed, then `pipex` |
| `make clean` | Removes object files |
| `make fclean` | Removes object files, `pipex` and `libft.a` |
| `make re` | Rebuilds from scratch |

## Usage

### Pipeline

```sh
./pipex infile cmd1 cmd2 [cmd3 ...] outfile
```

At least two commands are required. Put each command and its arguments in one quoted string. The output file is created if needed and overwritten.

```sh
printf 'banana\napple\ncherry\napple\n' > infile

./pipex infile "grep apple" "wc -l" outfile
cat outfile    # 2

./pipex infile sort uniq "wc -l" outfile
cat outfile    # 3
```

### Here document

```sh
./pipex here_doc LIMITER cmd1 cmd2 [cmd3 ...] outfile
```

Input is read from the terminal until a line contains only `LIMITER`. Output is appended to `outfile`, so this matches:

```sh
cmd1 << LIMITER | cmd2 >> outfile
```

Example:

```sh
./pipex here_doc EOF cat "wc -l" outfile
heredoc> one
heredoc> two
heredoc> EOF
```

## How it works

1. The arguments are parsed into a linked list of nodes: input file or here document, commands, pipes and output file.
2. For each command, the parent creates a pipe (except for the last command) and forks.
3. The child connects its standard input to the input file, the here document or the previous pipe.
4. The child connects its standard output to the next pipe or to the output file.
5. The child looks the command up in `PATH` and replaces itself with it using `execve`.
6. The parent closes the pipe ends it no longer needs, then waits for every child.

## Errors and exit status

`pipex` exits with the status of the last command.

| Case | Result |
|---|---|
| Wrong number of arguments or an empty command | Usage message, status 1 |
| Input file cannot be opened | Error printed, first command is skipped, the others still run |
| Command not found or not executable | Error printed, that command's status is 127 |
| Output file cannot be opened | Error printed, status 1 |
| Last command killed by a signal | Status 1 |

## Project layout

```
inc/pipex.h          types and function declarations
src/main.c           entry point and pipeline loop
src/parse.c          argument parsing
src/parse_utils.c    node creation
src/pipex.c          forking, child setup and execve
src/utils.c          input, output, here document and waiting
src/utils2.c         PATH lookup, errors and cleanup
lib/                 libft and get_next_line
```

## Known limitations

- Commands given as a path, such as `/bin/cat` or `./script.sh`, are not found. Only names looked up in `PATH` work.
- Arguments are split on spaces. Quotes and escapes inside a command are passed through literally, so `"grep 'apple'"` searches for `'apple'` with the quotes.
- If the environment has no `PATH` (for example under `env -i`), the child processes crash.
- A here document larger than the pipe buffer (64 KiB by default on Linux) hangs, because it is written to a pipe before anything reads from it.
- A shell reports `128 + n` when the last command is killed by signal `n`. `pipex` reports 1.
