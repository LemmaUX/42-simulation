#include "ft_ssl.h"

void	hash_init(t_hash_ctx *ctx, t_hash_kind kind)
{
	ctx->kind = kind;
	ctx->bit_length = 0;
	ctx->block_length = 0;
	if (kind == HASH_MD5)
	{
		ctx->state[0] = 0x67452301;
		ctx->state[1] = 0xefcdab89;
		ctx->state[2] = 0x98badcfe;
		ctx->state[3] = 0x10325476;
	}
	else
	{
		ctx->state[0] = 0x6a09e667;
		ctx->state[1] = 0xbb67ae85;
		ctx->state[2] = 0x3c6ef372;
		ctx->state[3] = 0xa54ff53a;
		ctx->state[4] = 0x510e527f;
		ctx->state[5] = 0x9b05688c;
		ctx->state[6] = 0x1f83d9ab;
		ctx->state[7] = 0x5be0cd19;
	}
}

void	hash_update(t_hash_ctx *ctx, const unsigned char *data, size_t length)
{
	size_t	i;

	ctx->bit_length += (uint64_t)length * 8;
	i = 0;
	while (i < length)
	{
		ctx->block[ctx->block_length++] = data[i++];
		if (ctx->block_length == 64)
		{
			if (ctx->kind == HASH_MD5)
				md5_transform(ctx, ctx->block);
			else
				sha256_transform(ctx, ctx->block);
			ctx->block_length = 0;
		}
	}
}

static void	write_length(t_hash_ctx *ctx, unsigned char *block,
		uint64_t bit_length)
{
	unsigned int	i;

	i = 0;
	while (i < 8)
	{
		if (ctx->kind == HASH_MD5)
			block[56 + i] = (unsigned char)(bit_length >> (i * 8));
		else
			block[63 - i] = (unsigned char)(bit_length >> (i * 8));
		i++;
	}
}

static void	write_word(unsigned char *digest, uint32_t word, int little)
{
	unsigned int	i;

	i = 0;
	while (i < 4)
	{
		if (little)
			digest[i] = (unsigned char)(word >> (i * 8));
		else
			digest[3 - i] = (unsigned char)(word >> (i * 8));
		i++;
	}
}

static void	write_digest(t_hash_ctx *ctx, unsigned char *digest)
{
	unsigned int	i;
	unsigned int	count;

	count = 8;
	if (ctx->kind == HASH_MD5)
		count = 4;
	i = 0;
	while (i < count)
	{
		write_word(digest + i * 4, ctx->state[i],
			(ctx->kind == HASH_MD5));
		i++;
	}
}

void	hash_final(t_hash_ctx *ctx, unsigned char *digest)
{
	uint64_t	bit_length;
	size_t		i;

	bit_length = ctx->bit_length;
	ctx->block[ctx->block_length++] = 0x80;
	if (ctx->block_length > 56)
	{
		while (ctx->block_length < 64)
			ctx->block[ctx->block_length++] = 0;
		if (ctx->kind == HASH_MD5)
			md5_transform(ctx, ctx->block);
		else
			sha256_transform(ctx, ctx->block);
		ctx->block_length = 0;
	}
	while (ctx->block_length < 56)
		ctx->block[ctx->block_length++] = 0;
	write_length(ctx, ctx->block, bit_length);
	if (ctx->kind == HASH_MD5)
		md5_transform(ctx, ctx->block);
	else
		sha256_transform(ctx, ctx->block);
	write_digest(ctx, digest);
	i = 0;
	while (i < 64)
		ctx->block[i++] = 0;
}
