#include "ft_ssl.h"

static const uint32_t	g_sha256_k[64] = {
	0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5,
	0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
	0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
	0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
	0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
	0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
	0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7,
	0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
	0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
	0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
	0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
	0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
	0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5,
	0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
	0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
	0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

static uint32_t	rotate_right(uint32_t value, unsigned int amount)
{
	return ((value >> amount) | (value << (32 - amount)));
}

static uint32_t	read_big_endian(const unsigned char *data)
{
	return (((uint32_t)data[0] << 24) | ((uint32_t)data[1] << 16)
		| ((uint32_t)data[2] << 8) | (uint32_t)data[3]);
}

static void	make_schedule(const unsigned char *block, uint32_t *words)
{
	uint32_t	s0;
	uint32_t	s1;
	unsigned int	i;

	i = 0;
	while (i < 16)
	{
		words[i] = read_big_endian(block + i * 4);
		i++;
	}
	while (i < 64)
	{
		s0 = rotate_right(words[i - 15], 7)
			^ rotate_right(words[i - 15], 18) ^ (words[i - 15] >> 3);
		s1 = rotate_right(words[i - 2], 17)
			^ rotate_right(words[i - 2], 19) ^ (words[i - 2] >> 10);
		words[i] = words[i - 16] + s0 + words[i - 7] + s1;
		i++;
	}
}

static void	run_rounds(t_hash_ctx *ctx, uint32_t *w)
{
	uint32_t	v[8];
	uint32_t	s0;
	uint32_t	s1;
	uint32_t	ch;
	uint32_t	maj;
	uint32_t	t1;
	uint32_t	t2;
	unsigned int	i;

	i = 0;
	while (i < 8)
	{
		v[i] = ctx->state[i];
		i++;
	}
	i = 0;
	while (i < 64)
	{
		s1 = rotate_right(v[4], 6) ^ rotate_right(v[4], 11)
			^ rotate_right(v[4], 25);
		ch = (v[4] & v[5]) ^ (~v[4] & v[6]);
		t1 = v[7] + s1 + ch + g_sha256_k[i] + w[i];
		s0 = rotate_right(v[0], 2) ^ rotate_right(v[0], 13)
			^ rotate_right(v[0], 22);
		maj = (v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]);
		t2 = s0 + maj;
		v[7] = v[6];
		v[6] = v[5];
		v[5] = v[4];
		v[4] = v[3] + t1;
		v[3] = v[2];
		v[2] = v[1];
		v[1] = v[0];
		v[0] = t1 + t2;
		i++;
	}
	i = 0;
	while (i < 8)
	{
		ctx->state[i] += v[i];
		i++;
	}
}

void	sha256_transform(t_hash_ctx *ctx, const unsigned char *block)
{
	uint32_t	words[64];

	make_schedule(block, words);
	run_rounds(ctx, words);
}
