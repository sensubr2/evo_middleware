/*
	slim_token.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/* API */

/*
	<?hash-case insensitive>
	use slim_ss_istreq_ss() [case insensitive comparation]
*/
void *
TTokenDict_FindSS(TTokenDict *self, slim_char *in_name, slim_byte *in_table, slim_short *in_table_index,
				  slim_char *in_s, slim_int in_slen)
{
	TToken *p;
	slim_int full_hash, hash;

	full_hash = slim_ss_ihash(in_s, in_slen);
	if (self->fTableSizeMask)
		hash = full_hash & self->fTableSizeMask;
	else
		hash = SLIM_POSITIVE_MOD(full_hash, self->fTableSize);
	full_hash &= SLIM_TOKEN_HASHMASK;
	hash = in_table_index[hash];
	while (hash != SLIM_TOKEN_NONEXT){
		p = (TToken*)(in_table + hash * self->fItemSize);
		if (full_hash == p->fHash && in_slen == p->fLength)
			if (slim_ss_istreq_ss(in_name + p->fOffset, in_slen, in_s, in_slen))
				return p;
		hash = p->fHashNext;
	}
	return slim_nil;
}

/*
	<?hash-case insensitive>
	use slim_ss_streq_ss() [case sensitive comparation]
	special function for <?generate-case-find 1>
*/
void *
TTokenDict_FindSS_CaseX(TTokenDict *self, slim_char *in_name, slim_byte *in_table, slim_short *in_table_index,
						slim_char *in_s, slim_int in_slen)
{
	TToken *p;
	slim_int full_hash, hash;

	full_hash = slim_ss_ihash(in_s, in_slen); 
	if (self->fTableSizeMask)
		hash = full_hash & self->fTableSizeMask;
	else
		hash = SLIM_POSITIVE_MOD(full_hash, self->fTableSize);
	full_hash &= SLIM_TOKEN_HASHMASK;
	hash = in_table_index[hash];
	while (hash != SLIM_TOKEN_NONEXT){
		p = (TToken*)(in_table + hash * self->fItemSize);
		if (full_hash == p->fHash && in_slen == p->fLength)
			if (slim_ss_streq_ss(in_name + p->fOffset, in_slen, in_s, in_slen))
				return p;
		hash = p->fHashNext;
	}
	return slim_nil;
}

/*
	<?hash-case sensitive>
	use slim_ss_streq_ss() [case sensitive comparation]
*/
void *
TTokenDict_CaseFindSS(TTokenDict *self, slim_char *in_name, slim_byte *in_table, slim_short *in_table_index,
					  slim_char *in_s, slim_int in_slen)
{
	TToken *p;
	slim_int full_hash, hash;

	full_hash = slim_ss_hash(in_s, in_slen);
	if (self->fTableSizeMask)
		hash = full_hash & self->fTableSizeMask;
	else
		hash = SLIM_POSITIVE_MOD(full_hash, self->fTableSize);
	full_hash &= SLIM_TOKEN_HASHMASK;
	hash = in_table_index[hash];
	while (hash != SLIM_TOKEN_NONEXT){
		p = (TToken*)(in_table + hash * self->fItemSize);
		if (full_hash == p->fHash && in_slen == p->fLength)
			if (slim_ss_streq_ss(in_name + p->fOffset, in_slen, in_s, in_slen))
				return p;
		hash = p->fHashNext;
	}
	return slim_nil;
}
