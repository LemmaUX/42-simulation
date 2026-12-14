#include "ft_ssl.h"
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

typedef enum e_input_kind
{
	INPUT_STDIN,
	INPUT_STRING,
	INPUT_FILE
}	t_input_kind;

typedef struct s_input
{
	t_input_kind	kind;
	char			*value;
}	t_input;

static size_t	string_length(const char *text)
{
	size_t	length;

	length = 0;
	while (text[length])
		length++;
	return (length);
}

static int	write_all(int fd, const void *data, size_t length)
{
	const unsigned char	*bytes;
	ssize_t				written;
	size_t				offset;

	bytes = (const unsigned char *)data;
	offset = 0;
	while (offset < length)
	{
		written = write(fd, bytes + offset, length - offset);
		if (written <= 0)
			return (-1);
		offset += (size_t)written;
	}
	return (0);
}

static int	write_text(const char *text)
{
	return (write_all(1, text, string_length(text)));
}

static void	print_usage(void)
{
	write_text("usage: ft_ssl command [command opts] [command args]\n");
	write_text("Standard commands:\n");
	write_text("Message Digest commands:\nmd5\nsha256\n");
	write_text("Cipher commands:\n");
}

static void	print_error(const char *command, const char *input)
{
	if (!input)
		input = "stdin";
	write_all(2, "ft_ssl: ", 8);
	write_all(2, command, string_length(command));
	write_all(2, ": ", 2);
	write_all(2, input, string_length(input));
	write_all(2, ": unable to read input\n", 23);
}

static int	hash_stream(t_hash_ctx *ctx, int fd, int echo)
{
	unsigned char	buffer[4096];
	ssize_t			count;
	unsigned char	last;
	int				has_data;

	has_data = 0;
	while (1)
	{
		count = read(fd, buffer, sizeof(buffer));
		if (count < 0)
			return (-1);
		if (count == 0)
			break ;
		if (echo && write_all(1, buffer, (size_t)count) < 0)
			return (-1);
		last = buffer[count - 1];
		has_data = 1;
		hash_update(ctx, buffer, (size_t)count);
	}
	if (echo && has_data && last != '\n' && write_all(1, "\n", 1) < 0)
		return (-1);
	return (0);
}

static void	hex_digest(const unsigned char *digest, size_t length, char *hex)
{
	static const char	digits[] = "0123456789abcdef";
	size_t				i;

	i = 0;
	while (i < length)
	{
		hex[i * 2] = digits[digest[i] >> 4];
		hex[i * 2 + 1] = digits[digest[i] & 15];
		i++;
	}
	hex[length * 2] = '\0';
}

static int	print_result(t_hash_kind kind, const char *command,
		const t_input *input, int quiet, int reverse,
		const unsigned char *digest)
{
	char	hex[65];
	size_t	length;

	length = 16;
	if (kind == HASH_SHA256)
		length = 32;
	hex_digest(digest, length, hex);
	if (quiet || input->kind == INPUT_STDIN)
	{
		if (write_text(hex) < 0)
			return (-1);
		return (write_text("\n"));
	}
	if (reverse)
	{
		if (write_text(hex) < 0 || write_text(" ") < 0)
			return (-1);
	}
	else if (write_text(command) < 0 || write_text(" (") < 0)
		return (-1);
	if (input->kind == INPUT_STRING)
	{
		if (write_text("\"") < 0)
			return (-1);
		if (write_text(input->value) < 0)
			return (-1);
		if (write_text("\"") < 0)
			return (-1);
	}
	else if (write_text(input->value) < 0)
		return (-1);
	if (reverse)
		return (write_text("\n"));
	if (write_text(") = ") < 0 || write_text(hex) < 0)
		return (-1);
	return (write_text("\n"));
}

static int	process_input(t_hash_kind kind, const char *command,
		const t_input *input, int quiet, int reverse)
{
	const char	*label;
	t_hash_ctx		ctx;
	unsigned char	digest[32];
	int				fd;
	int				result;

	label = "MD5";
	if (kind == HASH_SHA256)
		label = "SHA256";
	fd = 0;
	if (input->kind == INPUT_FILE)
		fd = open(input->value, O_RDONLY);
	if (fd < 0)
	{
		print_error(command, input->value);
		return (1);
	}
	hash_init(&ctx, kind);
	if (input->kind == INPUT_STRING)
		hash_update(&ctx, (unsigned char *)input->value,
			string_length(input->value));
	else if (hash_stream(&ctx, fd, input->kind == INPUT_STDIN) < 0)
	{
		if (input->kind == INPUT_FILE)
			close(fd);
		print_error(command, input->value);
		return (1);
	}
	if (input->kind == INPUT_FILE)
		close(fd);
	hash_final(&ctx, digest);
	result = print_result(kind, label, input, quiet, reverse, digest);
	return (result < 0);
}

static void	add_input(t_input *inputs, int *count, t_input_kind kind,
		char *value)
{
	inputs[*count].kind = kind;
	inputs[*count].value = value;
	(*count)++;
}

static int	parse_inputs(int argc, char **argv, t_input *inputs, int *count,
		int *quiet, int *reverse)
{
	int	i;

	i = 2;
	while (i < argc)
	{
		if (argv[i][0] == '-' && argv[i][1] == 'p' && argv[i][2] == '\0')
			add_input(inputs, count, INPUT_STDIN, argv[i++]);
		else if (argv[i][0] == '-' && argv[i][1] == 'q' && argv[i][2] == '\0')
		{
			*quiet = 1;
			i++;
		}
		else if (argv[i][0] == '-' && argv[i][1] == 'r' && argv[i][2] == '\0')
		{
			*reverse = 1;
			i++;
		}
		else if (argv[i][0] == '-' && argv[i][1] == 's' && argv[i][2] == '\0')
		{
			if (i + 1 >= argc)
				return (-1);
			add_input(inputs, count, INPUT_STRING, argv[i + 1]);
			i += 2;
		}
		else
			add_input(inputs, count, INPUT_FILE, argv[i++]);
	}
	return (0);
}

static int	run_command(int argc, char **argv, t_hash_kind kind)
{
	t_input	*inputs;
	int		count;
	int		quiet;
	int		reverse;
	int		i;
	int		status;

	inputs = (t_input *)malloc(sizeof(t_input) * (size_t)(argc + 1));
	if (!inputs)
		return (1);
	count = 0;
	quiet = 0;
	reverse = 0;
	status = 0;
	if (parse_inputs(argc, argv, inputs, &count, &quiet, &reverse) < 0)
	{
		write_all(2, "ft_ssl: -s requires a string argument\n", 38);
		free(inputs);
		return (1);
	}
	if (count == 0)
		add_input(inputs, &count, INPUT_STDIN, NULL);
	i = 0;
	while (i < count)
		status |= process_input(kind, argv[1], &inputs[i++], quiet, reverse);
	free(inputs);
	return (status);
}

int	main(int argc, char **argv)
{
	if (argc < 2)
	{
		print_usage();
		return (0);
	}
	if (string_length(argv[1]) == 3 && argv[1][0] == 'm'
		&& argv[1][1] == 'd' && argv[1][2] == '5')
		return (run_command(argc, argv, HASH_MD5));
	if (string_length(argv[1]) == 6 && argv[1][0] == 's'
		&& argv[1][1] == 'h' && argv[1][2] == 'a' && argv[1][3] == '2'
		&& argv[1][4] == '5' && argv[1][5] == '6')
		return (run_command(argc, argv, HASH_SHA256));
	write_all(2, "ft_ssl: Error: '", 16);
	write_all(2, argv[1], string_length(argv[1]));
	write_all(2, "' is an invalid command.\n", 25);
	print_usage();
	return (1);
}
