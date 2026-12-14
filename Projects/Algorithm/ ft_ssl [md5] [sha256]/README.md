# ft_ssl: MD5 and SHA-256

This project recreates a small part of OpenSSL. It accepts text from standard
input, strings supplied with `-s`, and files, then prints an MD5 or SHA-256
digest. It is intended for learning and checksum practice; MD5 is not safe for
security-sensitive uses, and a bare hash does not authenticate a message.

## Build and run

```sh
make
./ft_ssl
./ft_ssl md5 -s "hello"
./ft_ssl sha256 myfile.txt
echo "hello" | ./ft_ssl sha256
```

The executable supports these options for both commands:

| Option | Meaning |
| --- | --- |
| `-p` | Read standard input, echo it, then print its digest on a new line. |
| `-q` | Print only each digest. |
| `-r` | Print the digest first, followed by its input label. |
| `-s STRING` | Hash the next argument as a string. |

With no inputs, the program hashes standard input. For example:

```sh
echo "abc" | ./ft_ssl md5
./ft_ssl md5 -s "abc"
./ft_ssl md5 -r sample.txt
```

`make clean` removes object files; `make fclean` also removes the executable.

## How to study the implementation

### 1. Separate the interface from the algorithms

`main.c` is responsible for command selection, options, input sources, and
output formatting. The hash implementations do not know whether their bytes
came from a file, a string, or standard input. This separation is useful because
the same hashing code can be reused by later commands.

### 2. Understand the shared context

`t_hash_ctx` stores the algorithm choice, its working state, the number of
message bits seen so far, and one 64-byte block. `hash_update` accepts any
number of bytes and fills that block. Whenever it becomes full, it calls the
selected algorithm's compression function.

This is streaming: a large file does not need to fit in memory. The program
keeps only a 4 KB read buffer and the current 64-byte hash block.

### 3. Understand padding

Both algorithms process 512-bit (64-byte) blocks. Before the final compression,
they append a `1` bit (represented as byte `0x80`), enough zero bits to leave
eight bytes at the end of the block, and then the original message length in
bits.

MD5 stores that length little-endian. SHA-256 stores it big-endian. If the
`0x80` byte leaves fewer than eight bytes for the length, a whole extra block
is used.

### 4. Compare the compression functions

MD5 and SHA-256 both transform a 64-byte block into updates to an internal
state, but they use different initial states, word order, round functions, and
constants. MD5 uses four 32-bit state words and emits each word little-endian.
SHA-256 uses eight 32-bit state words and emits each word big-endian.

The unsigned 32-bit arithmetic intentionally wraps modulo 2^32. Rotations
rearrange bits; they are not ordinary shifts because bits shifted out on one
side re-enter on the other.

### 5. Follow the input-to-output path

For a file or standard input, `main.c` opens or reads the source, sends each
chunk to `hash_update`, calls `hash_final` once at the end, and formats the
result. A `-s` argument follows the same hashing path, but its bytes already
exist in memory.

## Useful checks

Known answers make good first tests:

```sh
./ft_ssl md5 -s ""
# d41d8cd98f00b204e9800998ecf8427e

./ft_ssl md5 -s "abc"
# 900150983cd24fb0d6963f7d28e17f72

./ft_ssl sha256 -s ""
# e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855

./ft_ssl sha256 -s "abc"
# ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad
```

Also test a message longer than 64 bytes, input piped through standard input,
an empty file, a missing file, and each output mode. Those cases exercise block
boundaries, streaming, errors, and formatting rather than only the core rounds.

## Security note

MD5 has known collision weaknesses and must not be used to protect passwords,
signatures, or adversarially supplied data. SHA-256 is stronger, but using a
hash alone does not prove who created the data. Use a MAC or digital signature
when authenticity is required.
