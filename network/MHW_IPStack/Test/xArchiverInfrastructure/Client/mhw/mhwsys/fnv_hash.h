/*
 * Fowler / Noll / Vo Hash (FNV Hash)
 * http://www.isthe.com/chongo/tech/comp/fnv/
 *
 * This is an implementation of the algorithms posted above.
 * This file is placed in the public domain by Peter Wemm.
 *
 * $FreeBSD: src/sys/sys/fnv_hash.h,v 1.2.2.1 2001/03/21 10:50:59 peter Exp $
 */

#define FNV1_32_INIT ((unsigned int) 33554467UL)
#define FNV_32_PRIME ((unsigned int) 0x01000193UL)

static __inline unsigned int fnv_32_buf(const void *buf, net_size_t len, unsigned int hval) {
	const unsigned char *s = (const unsigned char *)buf;

	while (len-- != 0) {
		hval *= FNV_32_PRIME;
		hval ^= *s++;
	}
	return hval;
}

static __inline unsigned int fnv_32_str(const char *str, unsigned int hval) {
	const unsigned char *s = (const unsigned char *)str;
	unsigned int c;

	while ((c = *s++) != 0) {
		hval *= FNV_32_PRIME;
		hval ^= c;
	}
	return hval;
}

#ifdef NET_LONG_LONG

#define FNV1_64_INIT ((net_uint_64) 0xcbf29ce484222325ULL)
#define FNV_64_PRIME ((net_uint_64) 0x100000001b3ULL)

static __inline net_uint_64 fnv_64_buf(const void *buf, net_size_t len, net_uint_64 hval) {
	const unsigned char *s = (const unsigned char *)buf;

	while (len-- != 0) {
		hval *= FNV_64_PRIME;
		hval ^= *s++;
	}
	return hval;
}

static __inline net_uint_64 fnv_64_str(const char *str, net_uint_64 hval) {
	const  unsigned char*s = (const unsigned char *)str;
	unsigned int c;		 /* 32 bit on i386, 64 bit on alpha,ia64 */

	while ((c = *s++) != 0) {
		hval *= FNV_64_PRIME;
		hval ^= c;
	}
	return hval;
}

#endif




