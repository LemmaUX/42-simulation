#ifndef FT_SSL_H
# define FT_SSL_H

# include <stddef.h>
# include <stdint.h>

typedef enum e_hash_kind
{
	HASH_MD5,
	HASH_SHA256
}	t_hash_kind;

typedef struct s_hash_ctx
{
	t_hash_kind	kind;
	uint32_t	state[8];
	uint64_t	bit_length;
	unsigned char	block[64];
	size_t		block_length;
}	t_hash_ctx;

void	hash_init(t_hash_ctx *ctx, t_hash_kind kind);
void	hash_update(t_hash_ctx *ctx, const unsigned char *data, size_t length);
void	hash_final(t_hash_ctx *ctx, unsigned char *digest);
void	md5_transform(t_hash_ctx *ctx, const unsigned char *block);
void	sha256_transform(t_hash_ctx *ctx, const unsigned char *block);

#endif
