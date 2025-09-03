/* Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
#include <include/jos.h>

typedef struct sha_ctx_s {
    uint32_t	h[5];
    uint32_t	w[80];
    int_t		len_w;
    uint32_t	size_hi;
    uint32_t	size_lo;
} sha_ctx_t;

#define SHA_ROTL(X,n) ((((X) << (n)) | ((X) >> (32-(n)))) & 0xffffffffL)
 
void sha_hash_block(sha_ctx_t *ctx)
{
    int_t t;
    uint32_t A,B,C,D,E,TEMP;

    for (t = 16; t <= 79; t++)
    {
	ctx->w[t] =
	    SHA_ROTL(ctx->w[t-3] ^ ctx->w[t-8] ^ ctx->w[t-14] ^ ctx->w[t-16],
		1);
    }

    A = ctx->h[0];
    B = ctx->h[1];
    C = ctx->h[2];
    D = ctx->h[3];
    E = ctx->h[4];

    for (t = 0; t <= 19; t++)
    {
	TEMP = (SHA_ROTL(A, 5) + (((C ^ D) & B) ^ D) + E + ctx->w[t] +
            0x5a827999L) & 0xffffffffL;
	
	E = D;
	D = C;
	C = SHA_ROTL(B, 30);
	B = A;
	A = TEMP;
    }
    
    for (t = 20; t <= 39; t++)
    {
	TEMP = (SHA_ROTL(A, 5) + (B ^ C ^ D) + E + ctx->w[t] + 0x6ed9eba1L) &
            0xffffffffL;
	
	E = D;
	D = C;
	C = SHA_ROTL(B, 30);
	B = A;
	A = TEMP;
    }
    
    for (t = 40; t <= 59; t++)
    {
	TEMP = (SHA_ROTL(A, 5) + ((B & C) | (D & (B | C))) + E + ctx->w[t] + 
            0x8f1bbcdcL) & 0xffffffffL;
	
	E = D;
	D = C;
	C = SHA_ROTL(B, 30);
	B = A;
	A = TEMP;
    }
    
    for (t = 60; t <= 79; t++)
    {
	TEMP = (SHA_ROTL(A, 5) + (B ^ C ^ D) + E + ctx->w[t] + 0xca62c1d6L) & 
            0xffffffffL;
	
	E = D;
	D = C;
	C = SHA_ROTL(B, 30);
	B = A;
	A = TEMP;
    }

    ctx->h[0] += A;
    ctx->h[1] += B;
    ctx->h[2] += C;
    ctx->h[3] += D;
    ctx->h[4] += E;
}

static void sha_init(sha_ctx_t *ctx)
{
    int_t i;

    ctx->len_w = 0;
    ctx->size_hi = ctx->size_lo = 0;

    /* Initialize H with the magic constants (see FIPS180 for constants) */
    ctx->h[0] = 0x67452301L;
    ctx->h[1] = 0xefcdab89L;
    ctx->h[2] = 0x98badcfeL;
    ctx->h[3] = 0x10325476L;
    ctx->h[4] = 0xc3d2e1f0L;

    for (i = 0; i < 80; i++)
	ctx->w[i] = 0;
}

static void sha_update(sha_ctx_t *ctx, uint8_t *data_in, int_t len) 
{
    int_t i;

    /* Read the data into W and process blocks as they get full */
    for (i = 0; i < len; i++)
    {
	ctx->w[ctx->len_w / 4] <<= 8;
	ctx->w[ctx->len_w / 4] |= (uint32_t)data_in[i];
	
	if ((++ctx->len_w) % 64 == 0)
	{
	    sha_hash_block(ctx);
	    ctx->len_w = 0;
	}
	
	ctx->size_lo += 8;
	ctx->size_hi += (ctx->size_lo < 8);
    }
}

static void sha_final(sha_ctx_t *ctx, uint8_t hashout[20])
{
    uint8_t pad0x80 = 0x80;
    uint8_t pad0x00 = 0x00;
    uint8_t padlen[8];
    int_t i;

    /* Pad with a binary 1 (e.g. 0x80), then zeroes, then length */
    padlen[0] = (uint8_t)((ctx->size_hi >> 24) & 255);
    padlen[1] = (uint8_t)((ctx->size_hi >> 16) & 255);
    padlen[2] = (uint8_t)((ctx->size_hi >> 8) & 255);
    padlen[3] = (uint8_t)((ctx->size_hi >> 0) & 255);
    padlen[4] = (uint8_t)((ctx->size_lo >> 24) & 255);
    padlen[5] = (uint8_t)((ctx->size_lo >> 16) & 255);
    padlen[6] = (uint8_t)((ctx->size_lo >> 8) & 255);
    padlen[7] = (uint8_t)((ctx->size_lo >> 0) & 255);
    
    sha_update(ctx, &pad0x80, 1);
    
    while (ctx->len_w != 56)
	sha_update(ctx, &pad0x00, 1);

    sha_update(ctx, padlen, 8);

    /* Output hash */
    for (i = 0; i < 20; i++)
    {
	hashout[i] = (uint8_t)(ctx->h[i / 4] >> 24);
	ctx->h[i / 4] <<= 8;
    }

    /*  Re-initialize the context (also zeroizes contents) */
    sha_init(ctx); 
}

void hmac_sha1(uint8_t *text, int_t text_len, uint8_t *key, int_t key_len,
    unsigned char *digest) 
{ 
    sha_ctx_t context; 
    uint8_t k_ipad[65]; /* inner padding - key XORd with ipad */ 
    uint8_t k_opad[65]; /* outer padding - key XORd with opad */ 
    int_t i; 

    /* if key is longer than 64 bytes reset it to key=SHA1(key) */ 
    if (key_len > 64) 
    { 
        sha_ctx_t tctx; 

        sha_init(&tctx); 
        sha_update(&tctx, key, key_len); 
        sha_final(&tctx, key); 

        key_len = 20; 
    } 

    /*
     * the HMAC_SHA1 transform looks like: 
     * 
     * SHA1(K XOR opad, SHA1(K XOR ipad, text)) 
     * 
     * where K is an n byte key 
     * ipad is the byte 0x36 repeated 64 times 
     * opad is the byte 0x5c repeated 64 times 
     * and text is the data being protected 
     */ 

    /* start out by storing key in pads */ 
    j_memset(k_ipad, 0, sizeof k_ipad); 
    j_memset(k_opad, 0, sizeof k_opad); 
    j_memcpy(k_ipad, key, key_len); 
    j_memcpy(k_opad, key, key_len); 

    /* XOR key with ipad and opad values */ 
    for (i = 0; i < 64; i++) 
    { 
        k_ipad[i] ^= 0x36; 
        k_opad[i] ^= 0x5c; 
    } 

    /* perform inner SHA1*/ 
    sha_init(&context); /* init context for 1st pass */ 
    sha_update(&context, k_ipad, 64); /* start with inner pad */ 
    sha_update(&context, text, text_len); /* then text of datagram */ 
    sha_final(&context, digest); /* finish up 1st pass */ 

    /* perform outer SHA1 */ 
    sha_init(&context); /* init context for 2nd pass */ 
    sha_update(&context, k_opad, 64); /* start with outer pad */ 
    sha_update(&context, digest, 20); /* then results of 1st hash */ 
    sha_final(&context, digest); /* finish up 2nd pass */ 
}

#define F1(x, y, z)	(z ^ (x & (y ^ z)))
#define F2(x, y, z)	F1(z, x, y)
#define F3(x, y, z)	(x ^ y ^ z)
#define F4(x, y, z)	(y ^ (x | ~z))

#define MD5STEP(f, w, x, y, z, data, s) \
    ( w += f(x, y, z) + data,  w =( w<<s | w>>(32-s))&0xffffffff,  w += x )

typedef struct md5_context_s {
    uint32_t	buf[4];
    uint32_t	bits[2];
    uint32_t	in[16];
} md5_context_t;

static void byte_reverse(uint32_t *buff, int_t dwords)
{
    int_t i;

    for (i = 0; i < dwords; i++)
	buff[i] = uw_htole32(buff[i]);
}

static void md5_transform(uint32_t buf[4], uint32_t in[16])
{
    uint32_t a, b, c, d;

    a = buf[0];
    b = buf[1];
    c = buf[2];
    d = buf[3];

    MD5STEP(F1, a, b, c, d, in[0] + 0xd76aa478, 7);
    MD5STEP(F1, d, a, b, c, in[1] + 0xe8c7b756, 12);
    MD5STEP(F1, c, d, a, b, in[2] + 0x242070db, 17);
    MD5STEP(F1, b, c, d, a, in[3] + 0xc1bdceee, 22);
    MD5STEP(F1, a, b, c, d, in[4] + 0xf57c0faf, 7);
    MD5STEP(F1, d, a, b, c, in[5] + 0x4787c62a, 12);
    MD5STEP(F1, c, d, a, b, in[6] + 0xa8304613, 17);
    MD5STEP(F1, b, c, d, a, in[7] + 0xfd469501, 22);
    MD5STEP(F1, a, b, c, d, in[8] + 0x698098d8, 7);
    MD5STEP(F1, d, a, b, c, in[9] + 0x8b44f7af, 12);
    MD5STEP(F1, c, d, a, b, in[10] + 0xffff5bb1, 17);
    MD5STEP(F1, b, c, d, a, in[11] + 0x895cd7be, 22);
    MD5STEP(F1, a, b, c, d, in[12] + 0x6b901122, 7);
    MD5STEP(F1, d, a, b, c, in[13] + 0xfd987193, 12);
    MD5STEP(F1, c, d, a, b, in[14] + 0xa679438e, 17);
    MD5STEP(F1, b, c, d, a, in[15] + 0x49b40821, 22);

    MD5STEP(F2, a, b, c, d, in[1] + 0xf61e2562, 5);
    MD5STEP(F2, d, a, b, c, in[6] + 0xc040b340, 9);
    MD5STEP(F2, c, d, a, b, in[11] + 0x265e5a51, 14);
    MD5STEP(F2, b, c, d, a, in[0] + 0xe9b6c7aa, 20);
    MD5STEP(F2, a, b, c, d, in[5] + 0xd62f105d, 5);
    MD5STEP(F2, d, a, b, c, in[10] + 0x02441453, 9);
    MD5STEP(F2, c, d, a, b, in[15] + 0xd8a1e681, 14);
    MD5STEP(F2, b, c, d, a, in[4] + 0xe7d3fbc8, 20);
    MD5STEP(F2, a, b, c, d, in[9] + 0x21e1cde6, 5);
    MD5STEP(F2, d, a, b, c, in[14] + 0xc33707d6, 9);
    MD5STEP(F2, c, d, a, b, in[3] + 0xf4d50d87, 14);
    MD5STEP(F2, b, c, d, a, in[8] + 0x455a14ed, 20);
    MD5STEP(F2, a, b, c, d, in[13] + 0xa9e3e905, 5);
    MD5STEP(F2, d, a, b, c, in[2] + 0xfcefa3f8, 9);
    MD5STEP(F2, c, d, a, b, in[7] + 0x676f02d9, 14);
    MD5STEP(F2, b, c, d, a, in[12] + 0x8d2a4c8a, 20);

    MD5STEP(F3, a, b, c, d, in[5] + 0xfffa3942, 4);
    MD5STEP(F3, d, a, b, c, in[8] + 0x8771f681, 11);
    MD5STEP(F3, c, d, a, b, in[11] + 0x6d9d6122, 16);
    MD5STEP(F3, b, c, d, a, in[14] + 0xfde5380c, 23);
    MD5STEP(F3, a, b, c, d, in[1] + 0xa4beea44, 4);
    MD5STEP(F3, d, a, b, c, in[4] + 0x4bdecfa9, 11);
    MD5STEP(F3, c, d, a, b, in[7] + 0xf6bb4b60, 16);
    MD5STEP(F3, b, c, d, a, in[10] + 0xbebfbc70, 23);
    MD5STEP(F3, a, b, c, d, in[13] + 0x289b7ec6, 4);
    MD5STEP(F3, d, a, b, c, in[0] + 0xeaa127fa, 11);
    MD5STEP(F3, c, d, a, b, in[3] + 0xd4ef3085, 16);
    MD5STEP(F3, b, c, d, a, in[6] + 0x04881d05, 23);
    MD5STEP(F3, a, b, c, d, in[9] + 0xd9d4d039, 4);
    MD5STEP(F3, d, a, b, c, in[12] + 0xe6db99e5, 11);
    MD5STEP(F3, c, d, a, b, in[15] + 0x1fa27cf8, 16);
    MD5STEP(F3, b, c, d, a, in[2] + 0xc4ac5665, 23);

    MD5STEP(F4, a, b, c, d, in[0] + 0xf4292244, 6);
    MD5STEP(F4, d, a, b, c, in[7] + 0x432aff97, 10);
    MD5STEP(F4, c, d, a, b, in[14] + 0xab9423a7, 15);
    MD5STEP(F4, b, c, d, a, in[5] + 0xfc93a039, 21);
    MD5STEP(F4, a, b, c, d, in[12] + 0x655b59c3, 6);
    MD5STEP(F4, d, a, b, c, in[3] + 0x8f0ccc92, 10);
    MD5STEP(F4, c, d, a, b, in[10] + 0xffeff47d, 15);
    MD5STEP(F4, b, c, d, a, in[1] + 0x85845dd1, 21);
    MD5STEP(F4, a, b, c, d, in[8] + 0x6fa87e4f, 6);
    MD5STEP(F4, d, a, b, c, in[15] + 0xfe2ce6e0, 10);
    MD5STEP(F4, c, d, a, b, in[6] + 0xa3014314, 15);
    MD5STEP(F4, b, c, d, a, in[13] + 0x4e0811a1, 21);
    MD5STEP(F4, a, b, c, d, in[4] + 0xf7537e82, 6);
    MD5STEP(F4, d, a, b, c, in[11] + 0xbd3af235, 10);
    MD5STEP(F4, c, d, a, b, in[2] + 0x2ad7d2bb, 15);
    MD5STEP(F4, b, c, d, a, in[9] + 0xeb86d391, 21);

    buf[0] += a;
    buf[1] += b;
    buf[2] += c;
    buf[3] += d;
}

static void md5_init(md5_context_t *ctx)
{
    ctx->buf[0] = 0x67452301;
    ctx->buf[1] = 0xefcdab89;
    ctx->buf[2] = 0x98badcfe;
    ctx->buf[3] = 0x10325476;

    ctx->bits[0] = 0;
    ctx->bits[1] = 0;
}

static void md5_update(md5_context_t *ctx, uint8_t *buf, uint32_t len)
{
    uint32_t t;

    /* Update bitcount */
    t = ctx->bits[0];
    
    if ((ctx->bits[0] = t + ((uint32_t)len << 3)) < t)
        ctx->bits[1]++;     /* Carry from low to high */
    
    ctx->bits[1] += len >> 29;

    t = (t >> 3) & 0x3f;    /* Bytes already in shsInfo->data */

    /* Handle any leading odd-sized chunks */
    if (t)
    {
        uint8_t *p = (uint8_t *)ctx->in + t;

        t = 64 - t;
	
        if (len < t)
	{
            j_memcpy(p, buf, len);
            return;
        }
	
        j_memcpy(p, buf, t);
        byte_reverse(ctx->in, 16);
        md5_transform(ctx->buf, ctx->in);
        buf += t;
        len -= t;
    }
    
    /* Process data in 64-byte chunks */
    while (len >= 64)
    {
        j_memcpy(ctx->in, buf, 64);
        byte_reverse(ctx->in, 16);
        md5_transform(ctx->buf, ctx->in);
        buf += 64;
        len -= 64;
    }

    /* Handle any remaining bytes of data. */
    j_memcpy(ctx->in, buf, len);
}

void md5_final(uint8_t digest[16], md5_context_t *ctx)
{
    unsigned count;
    uint8_t *p;

    /* Compute number of bytes mod 64 */
    count = (ctx->bits[0] >> 3) & 0x3F;

    /* Set the first char of padding to 0x80.  This is safe since there is
       always at least one byte free */
    p = (uint8_t *)ctx->in + count;
    *p++ = 0x80;

    /* Bytes of padding needed to make 64 bytes */
    count = 64 - 1 - count;

    /* Pad out to 56 mod 64 */
    if (count < 8)
    {
        /* Two lots of padding:  Pad the first block to 64 bytes */
        j_memset(p, 0, count);
        byte_reverse(ctx->in, 16);
        md5_transform(ctx->buf, ctx->in);

        /* Now fill the next block with 56 bytes */
        j_memset(ctx->in, 0, 56);
    }
    else
    {
        /* Pad block to 56 bytes */
        j_memset(p, 0, count - 8);
    }
    
    byte_reverse(ctx->in, 14);

    /* Append length in bits and transform */
    ctx->in[14] = ctx->bits[0];
    ctx->in[15] = ctx->bits[1];

    md5_transform(ctx->buf, ctx->in);
    
    byte_reverse(ctx->buf, 4);
    j_memcpy(digest, ctx->buf, 16);
    j_memset(ctx, 0, sizeof(ctx));  /* In case it's sensitive */
}

void hmac_md5(uint8_t *key, uint32_t key_len, uint8_t *data, uint32_t data_len,
    uint8_t *mac)
{
    md5_context_t context;
    uint8_t k_ipad[65]; /* inner padding - key XORd with ipad */
    uint8_t k_opad[65]; /* outer padding - key XORd with opad */
    uint8_t tk[16];
    int_t i;

    /* if key is longer than 64 bytes reset it to key = MD5(key) */
    if (key_len > 64)
    {
        md5_context_t ttcontext;

        md5_init(&ttcontext);
        md5_update(&ttcontext, key, key_len);
        md5_final(tk, &ttcontext);
	
        key = tk;
        key_len = 16;
    }

    /* the HMAC_MD5 transform looks like:
     *
     * MD5(K XOR opad, MD5(K XOR ipad, text))
     *
     * where K is an n byte key
     * ipad is the byte 0x36 repeated 64 times
     * opad is the byte 0x5c repeated 64 times
     * and text is the data being protected */

    /* start out by storing key in pads */
    j_memset(k_ipad, 0, sizeof(k_ipad));
    j_memset(k_opad, 0, sizeof(k_opad));
    
    j_memcpy(k_ipad, key, key_len);
    j_memcpy(k_opad, key, key_len);

    /* XOR key with ipad and opad values */
    for (i = 0; i < 64; i++)
    {
        k_ipad[i] ^= 0x36;
        k_opad[i] ^= 0x5c;
    }

    /* perform inner MD5 */
    md5_init(&context);                   /* init context for 1st pass */
    md5_update(&context, k_ipad, 64);     /* start with inner pad */
    md5_update(&context, data, data_len); /* then text of datagram */
    md5_final(mac, &context);             /* finish up 1st pass */

    /* perform outer MD5 */
    md5_init(&context);                   /* init context for 2nd pass */
    md5_update(&context, k_opad, 64);     /* start with outer pad */
    md5_update(&context, mac, 16);        /* then results of 1st hash */
    md5_final(mac, &context);             /* finish up 2nd pass */
}

void prf(uint8_t *key, int_t key_len, uint8_t *prefix, int_t prefix_len, 
    uint8_t *data, int_t data_len, uint8_t *output, int_t len)
{
    int_t i;
    uint8_t input[1024];
    int_t current_index = 0;
    int_t total_len;

    j_memcpy(input, prefix, prefix_len);
    input[prefix_len] = 0;
    j_memcpy(&input[prefix_len + 1], data, data_len);
    total_len = prefix_len + 1 + data_len;
    input[total_len] = 0;
    total_len++;
    
    for (i = 0; i < (len + 19) / 20; i ++)
    {
	hmac_sha1(input, total_len, key, key_len, &output[current_index]);
	current_index += 20;
	input[total_len - 1] ++;
    }
}

