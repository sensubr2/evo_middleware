/*
	loom_wchar_token.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/private/jsglue/wchar_token.h>

#ifdef SLIM_CONFIG_LOOM

#include <sii/string.h>

SLIM_BEGIN_C_LINKAGE

static sii_int
sii_uc_ss_slimcompat_hash(sii_wchar *in_s, sii_int in_chars)
{
    /* Note; The returned hash value must be same as slim_ss_hash() in range of sii_char charcters. */
    /* Ugh!: This hash computation ignores the high byte of sii_wchar charcters. */
	
    sii_int hash, c;
	
    hash = 0;
    while (in_chars > 0) {
        c = *in_s & 0xff;
        hash += (hash ^ (hash >> 1)) + 314159 * c;
        while (hash >= 516595003) {
            hash -= 516595003;
        }
        SII_UC_SS_INC(in_s, in_chars);
    }
    return hash;
}

/*
	<?hash-case sensitive>
*/
void *
TTokenDict_CaseFind_UC_SS(TTokenDict *self, sii_wchar *in_name, slim_byte *in_table, slim_short *in_table_index,
                          sii_wchar *in_s, slim_int in_slen)
{
	TToken *p;
	slim_int full_hash, hash;

	full_hash = sii_uc_ss_slimcompat_hash(in_s, in_slen);
	if (self->fTableSizeMask)
		hash = full_hash & self->fTableSizeMask;
	else
		hash = SLIM_POSITIVE_MOD(full_hash, self->fTableSize);
	full_hash &= SLIM_TOKEN_HASHMASK;
	hash = in_table_index[hash];
	while (hash != SLIM_TOKEN_NONEXT){
		p = (TToken*)(in_table + hash * self->fItemSize);
		if (full_hash == p->fHash && in_slen == p->fLength)
			if (sii_uc_ss_streq_ss(in_name + p->fOffset, in_slen, in_s, in_slen))
				return p;
		hash = p->fHashNext;
	}
	return slim_nil;
}

#endif	/* SLIM_CONFIG_LOOM */

SLIM_END_C_LINKAGE
