/*
	slim_fixed_string.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifndef SLIM_CONFIG_FIXEDSTRING_REPLACE_STRING


/* function */

#define TFixedString_LockX(s) ((iTFixedString *)slim_handle_lock((slim_handle)(s)))
#define TFixedString_UnlockX(s) (slim_handle_unlock((slim_handle)(s)))
#define TFixedString_LocateX(s) ((iTFixedString *)slim_handle_locate((slim_handle)(s)))
#define TFixedString_UnlocateX(s) (slim_handle_unlocate((slim_handle)(s)))

static slim_bool
FixedString_Remove(TFixedString in_obj)
{
	slim_int hash;
	TFixedString next, prev;
#ifdef SLIM_CONFIG_FIXEDSTRING_KEEP_PREV
	iTFixedString *ip2;
#else
	TFixedString p;
#endif
	iTFixedString *ip;

	SLIM_ENTER(FixedString_Remove);

#ifdef SLIM_CONFIG_DEBUG_FIXEDSTRING_DISTRIBUTION
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringDebugItems)--;
#endif

#ifdef SLIM_CONFIG_FIXEDSTRING_KEEP_PREV
	ip = TFixedString_LocateX(in_obj);
	prev = ip->fHashPrev;
	next = ip->fHashNext;
	if (prev != slim_nil) {
		ip2 = TFixedString_LocateX(prev);
		ip2->fHashNext = next;
		TFixedString_UnlocateX(prev);
	} else {
		/* the first entry */
#ifdef SLIM_CONFIG_FIXEDSTRING_KEEP_HASH
		hash = ip->fHashValue & SLIM_FIXEDSTRING_HASHMASK;
#else
		hash = slim_ss_hash(&ip->fString[0], ip->fLen) & SLIM_FIXEDSTRING_HASHMASK;
#endif
		SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringHashTable)[hash] = next;
	}
	if (next != slim_nil) {
		ip2 = TFixedString_LocateX(next);
		ip2->fHashPrev = prev;
		TFixedString_UnlocateX(next);
	}
	TFixedString_UnlocateX(in_obj);
	return slim_true;
#else /* end SLIM_CONFIG_FIXEDSTRING_KEEP_PREV, start !SLIM_CONFIG_FIXEDSTRING_KEEP_PREV */
	ip = TFixedString_LocateX(in_obj);
#ifdef SLIM_CONFIG_FIXEDSTRING_KEEP_HASH
	hash = ip->fHashValue & SLIM_FIXEDSTRING_HASHMASK;
#else
	hash = slim_ss_hash(&ip->fString[0], ip->fLen) & SLIM_FIXEDSTRING_HASHMASK;
#endif
	TFixedString_UnlocateX(in_obj);
	p = SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringHashTable)[hash];
	prev = slim_nil;
	while (p){
		ip = TFixedString_LocateX(p);
		next = ip->fHashNext;
		TFixedString_UnlocateX(p);
		if (in_obj == p){
			if (prev){
				ip = TFixedString_LocateX(prev);
				ip->fHashNext = next;
				TFixedString_UnlocateX(prev);
			}else{
				SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringHashTable)[hash] = next;
			}
			return slim_true;
		}
		prev = p;
		p = next;
	}
	SLIM_ASSERT(slim_false);
	return slim_false;
#endif /* end !SLIM_CONFIG_FIXEDSTRING_KEEP_PREV */
}

/* public */

void
FixedString_Initialize(void)
{
	SLIM_ENTER(FixedString_Initialize);

	slim_memset(SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringHashTable), 0, sizeof(TFixedString) * SLIM_FIXEDSTRING_HASHSIZE);
#ifdef SLIM_CONFIG_DEBUG_FIXEDSTRING_DISTRIBUTION
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringDebugFinds) = 0;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringDebugSkips) = 0;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringDebugMaxItems) = 0;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringDebugItems) = 0;
#endif
}

void
FixedString_Finalize(void)
{
	SLIM_ENTER(FixedString_Finalize);
#ifdef SLIM_CONFIG_DEBUG_FIXEDSTRING_DISTRIBUTION
	{
		slim_int d = 0;
		if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringDebugFinds) > 0) {
			d = SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringDebugSkips) * 100
				/ SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringDebugFinds);
		}
		SLIM_DP(("FixedString distribution: max=%d, average=%d.%02d (%d/%d)",
				 SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringDebugMaxItems), d / 100,
				 SLIM_POSITIVE_MOD(d, 100), SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringDebugSkips),
				 SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringDebugFinds)));
	}
#endif
}

slim_int
TFixedString_Use(TFixedString self, slim_int in_count)
{
	iTFixedString *iself;
	slim_int count;

	SLIM_ENTER(TFixedString_Use);

	count = in_count;
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	iself = TFixedString_LocateX(self);
	count += iself->fRefCount;
	iself->fRefCount = count;
	TFixedString_UnlocateX(self);
	if (count == 0) {
		FixedString_Remove(self);
		slim_handle_free((slim_handle)self);
	}
#else /* end SLIM_CONFIG_OMIT_NEWFSCHECK */
	iself = TFixedString_LocateX(self);
	count += iself->fRefCount;
	iself->fRefCount = count;
	TFixedString_UnlocateX(self);
	if (count <= 0){
		SLIM_ASSERT(count == 0);
		if (FixedString_Remove(self)){
			slim_handle_free((slim_handle)self);
		}else{
			SLIM_ASSERT(slim_false);
		}
	}
#endif /* end !SLIM_CONFIG_OMIT_NEWFSCHECK */
	return count;
}

SLIM_API void
(TFixedString_Delete)(TFixedString self)
{
 	TFixedString_Use(self, -1);
}

static slim_bool
slim_ssi_streq_ss(slim_char *in_s, slim_int in_slen, slim_char *in_t, slim_int in_tlen)
{
	if (in_slen != in_tlen)
		return slim_false;
	while (in_slen-- > 0) {
		if (slim_tolower(*in_s++) != *in_t++)
			return slim_false;
	}
	return slim_true;
}

TFixedString
FixedString_NewSSX(slim_char *in_s, slim_int in_len, slim_bool in_lower)
{
	TFixedString obj, cur, next, prev;
	iTFixedString *iobj;
	slim_char *s;
	slim_int full_hash, hash;
	slim_bool found;

	SLIM_ENTER(FixedString_NewSSX);

#ifdef SLIM_CONFIG_DEBUG_FIXEDSTRING_DISTRIBUTION
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringDebugFinds)++;
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringDebugSkips)++;
#endif
	/* calc hash value and search from hash table, hash list is sorted in shorter length is first */
	if (in_lower) {
		full_hash = slim_ss_ihash(in_s, in_len);
	} else {
		full_hash = slim_ss_hash(in_s, in_len);
	}
	hash = (full_hash & SLIM_FIXEDSTRING_HASHMASK);
	cur = SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringHashTable)[hash];
	prev = slim_nil;
	obj = slim_nil;
	while (cur != slim_nil) {
		iobj = TFixedString_LocateX(cur);
		if (in_len < iobj->fLen) {
			/* there isn't same string, insert between prev and cur */
			TFixedString_UnlocateX(cur);
			break;
		}
#ifdef SLIM_CONFIG_FIXEDSTRING_KEEP_HASH
		found = (full_hash == iobj->fHashValue && in_len == iobj->fLen);
#else
		found = (in_len == iobj->fLen);
#endif
		if (found) {
			if (in_lower) {
				found = slim_ssi_streq_ss(in_s, in_len, &iobj->fString[0], iobj->fLen);
			} else {
				found = slim_ss_streq_ss(in_s, in_len, &iobj->fString[0], iobj->fLen);
			}
			if (found) {
				/* find same string */
				TFixedString_UnlocateX(cur);
				obj = cur;
				break;
			}
		}
		next = iobj->fHashNext;
		TFixedString_UnlocateX(cur);
		prev = cur;
		cur = next;
#ifdef SLIM_CONFIG_DEBUG_FIXEDSTRING_DISTRIBUTION
		SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringDebugSkips)++;
#endif
	}

	if (obj != slim_nil) {
#ifdef SLIM_CONFIG_MEMORY_DEBUG
		slim_word from;
		void *addr;
		addr = TFixedString_LocateX(obj);
		from = slim_memory_block_from((slim_byte *)addr - SLIM_MEMORY_CHECKOW_BYTES);
		if ((((from >> 24) & 0xff) != (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom) & 0xff)) &&
			(((from >> 16) & 0xff) != (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom) & 0xff)) &&
			(((from >>  8) & 0xff) != (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom) & 0xff)) &&
			(((from >>  0) & 0xff) != (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom) & 0xff))) {
			from = (from << 8) | (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom) & 0xff);
			slim_memory_block_set_from((slim_byte *)addr - SLIM_MEMORY_CHECKOW_BYTES, from);
		}
		TFixedString_UnlocateX(obj);
#endif		
		TFixedString_Use(obj, 1);
		return obj;
	}

	/* allocate new TFixedString and insert between prev and cur */
	SLIM_FROM_PUSH(SLIM_STRING_FROM_TFIXEDSTRING);
	obj = (TFixedString)slim_handle_alloc(SLIM_OFFSETOF(iTFixedString, fString[0]) + in_len + 1);
	SLIM_FROM_POP();
	if (obj == slim_nil)
		return slim_nil;
	if (prev != slim_nil) {
		/* insert after prev */
		iobj = TFixedString_LocateX(prev);
		next = iobj->fHashNext;
		iobj->fHashNext = obj;
		TFixedString_UnlocateX(prev);
	} else {
		/* this is the first entry of hash */
		next = SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringHashTable)[hash];
		SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringHashTable)[hash] = obj;
	}
#ifdef SLIM_CONFIG_FIXEDSTRING_KEEP_PREV
	if (next != slim_nil) {
		iobj = TFixedString_LocateX(next);
		iobj->fHashPrev = obj;
		TFixedString_UnlocateX(next);
	}
#endif
	iobj = TFixedString_LocateX(obj);
	iobj->fHashNext = next;
#ifdef SLIM_CONFIG_FIXEDSTRING_KEEP_PREV
	iobj->fHashPrev = prev;
#endif
	iobj->fRefCount = 1;
	iobj->fLen = in_len;
#ifdef SLIM_CONFIG_FIXEDSTRING_KEEP_HASH
	iobj->fHashValue = full_hash;
#endif
	s = &iobj->fString[0];
	if (in_s != slim_nil) {
		if (in_lower) {
			slim_format_ss_case(s, in_s, in_len, slim_true);
		} else {
			slim_memcpy(s, in_s, in_len);
		}
		s[in_len] = 0;
	} else {
		slim_memset(s, 0, in_len + 1);
	}
	TFixedString_UnlocateX(obj);
#ifdef SLIM_CONFIG_DEBUG_FIXEDSTRING_DISTRIBUTION
	SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringDebugItems)++;
	if (SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringDebugMaxItems) < SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringDebugItems)) {
		SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringDebugMaxItems) = SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringDebugItems);
	}
#endif
	return obj;
}

SLIM_API TFixedString
(FixedString_NewSS)(slim_char *in_s, slim_int in_len)
{
 	return FixedString_NewSSX(in_s, in_len, slim_false);
}

SLIM_API TFixedString
FixedString_NewCS(slim_char *in_s)
{
	SLIM_ENTER(FixedString_NewCS);

	return FixedString_NewSS(in_s, slim_strlen(in_s));
}

SLIM_API TFixedString
FixedString_NewFS(TFixedString in_fs)
{
#ifdef SLIM_CONFIG_MEMORY_DEBUG
	slim_word from;
	void *addr;
	addr = TFixedString_LocateX(in_fs);
	from = slim_memory_block_from((slim_byte *)addr - SLIM_MEMORY_CHECKOW_BYTES);
	if ((((from >> 24) & 0xff) != (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom) & 0xff)) &&
		(((from >> 16) & 0xff) != (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom) & 0xff)) &&
		(((from >>  8) & 0xff) != (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom) & 0xff)) &&
		(((from >>  0) & 0xff) != (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom) & 0xff))) {
		from = (from << 8) | (SLIM_RESOLVE_GLOBAL_VAR(gSlim_MemoryFrom) & 0xff);
		slim_memory_block_set_from((slim_byte *)addr - SLIM_MEMORY_CHECKOW_BYTES, from);
	}
	TFixedString_UnlocateX(in_fs);
#endif		
	TFixedString_Use(in_fs, 1);
	return in_fs;
}

SLIM_API TFixedString
FixedString_NewTS(TString in_ts)
{
	TFixedString fs;
	slim_char *s;

	s = TString_Lock(in_ts);
	fs = FixedString_NewCS(s);
	TString_Unlock(in_ts);
	return fs;
}

#ifndef SLIM_CONFIG_FIXEDSTRING_KEEP_HASH
slim_int
TFixedString_Hash(TFixedString self)
{
	iTFixedString *ip;
	slim_int hash;
	
	SLIM_ENTER(FixedString_Hash);

	ip = TFixedString_LocateX(self);
	hash = slim_ss_hash(&ip->fString[0], ip->fLen);
	TFixedString_UnlocateX(self);
	return hash;
}
#endif

slim_bool
TFixedString_EqualTS(TFixedString self, TString in_s)
{
	slim_bool eq;
	iTFixedString *ip;

	SLIM_ENTER(TFixedString_EqualTS);

	ip = TFixedString_LocateX(self);
	eq = slim_ss_streq_ss(&ip->fString[0], ip->fLen, TString_Locate(in_s), TString_Length(in_s));
	TFixedString_UnlocateX(self);
	TString_Unlocate(in_s);
	return eq;
}

slim_bool
TFixedString_EqualSS(TFixedString self, slim_char *in_s, slim_int in_len)
{
	slim_bool eq;
	iTFixedString *ip;

	SLIM_ENTER(TFixedString_EqualSS);

	ip = TFixedString_LocateX(self);
	eq = slim_ss_streq_ss(&ip->fString[0], ip->fLen, in_s, in_len);
	TFixedString_UnlocateX(self);
	return eq;
}

slim_bool
TFixedString_IEqualSS(TFixedString self, slim_char *in_s, slim_int in_len)
{
	slim_bool eq;
	iTFixedString *ip;

	SLIM_ENTER(TFixedString_EqualSS);
	
	ip = TFixedString_LocateX(self);
	eq = slim_ss_istreq_ss(&ip->fString[0], ip->fLen, in_s, in_len);
	TFixedString_UnlocateX(self);
	return eq;
}

slim_bool
TFixedString_IEqualFS(TFixedString self, TFixedString in_fs)
{
	slim_bool eq;
	iTFixedString *ip1, *ip2;

	SLIM_ENTER(TFixedString_IEqualFS);

	/*
		if SLIM_CONFIG_FIXEDSTRING_REPLACE_STRING is undefined,
		fast check with TFixedString_EqualFS() is availavle.
	*/
	if (TFixedString_EqualFS(self, in_fs))
		return slim_true;

	ip1 = TFixedString_LocateX(self);
	ip2 = TFixedString_LocateX(in_fs);
	eq = slim_ss_istreq_ss(&ip1->fString[0], ip1->fLen, &ip2->fString[0], ip2->fLen);
	TFixedString_UnlocateX(in_fs);
	TFixedString_UnlocateX(self);
	return eq;
}

slim_bool
TFixedString_IsWhite(TFixedString in_str)
{
	slim_split_ss ss;
	SLIM_SPLIT_SS_SET(ss, TFixedString_Locate(in_str), TFixedString_Length(in_str));

	slim_ss_zapwhite(&ss.s, &ss.len);
	TFixedString_Unlocate(in_str);

	return ss.len == 0;
}

SLIM_API slim_int
(TFixedString_Length)(TFixedString self)
{
	return slim_handle_peek_int((slim_handle)self, SLIM_OFFSETOF(iTFixedString, fLen));
}

#ifdef SLIM_CONFIG_DEBUG
void
FixedString_DebugDump(void)
{
	slim_int i, ref, sz, sz2, entries;
	TFixedString p, next;
	iTFixedString *ip;
	slim_char *s;

	SLIM_ENTER(FixedString_DebugDump);

	SLIM_DP(("*** FixedString List ***"));
	sz = 0; sz2 = 0;
	for (i = 0; i < SLIM_FIXEDSTRING_HASHSIZE; i++){
		p = SLIM_RESOLVE_GLOBAL_VAR(gSlim_FixedStringHashTable)[i];
		entries = 0;
		while (p){
			ip = TFixedString_LocateX(p);
			next = ip->fHashNext;
			ref = ip->fRefCount;
			s = &ip->fString[0];
			sz += SLIM_OFFSETOF(iTFixedString, fString[0]) + slim_strlen(s) + 1;
			sz2 += (slim_strlen(s) + 1) * ref;
			TFixedString_UnlocateX(p);
			TFixedString_DebugDump(p, slim_true);
			p = next;
			entries++;
		}
		if (entries > 0)
			SLIM_DP(("-----hash=%02X;entries=%d-----", i, entries));
	}
	SLIM_DP(("[share/noshare=%d/%d (%d%%)]", sz, sz2, sz * 100 / sz2));
}

void
TFixedString_DebugDump(TFixedString self, slim_bool in_linebreak)
{
	iTFixedString *iself;
	slim_char *s;
	slim_int ref, hash;

	SLIM_ENTER(TFixedString_DebugDump);

	iself = TFixedString_LocateX(self);
	ref = iself->fRefCount;
	s = &iself->fString[0];
#ifdef SLIM_CONFIG_FIXEDSTRING_KEEP_HASH
	hash = iself->fHashValue;
#else
	hash = slim_ss_hash(s, iself->fLen);
#endif
	SLIM_DPW(("[\"%s\";self=%08X;ref=%d;hash=%08X(%02X)]", s, self, ref, hash, hash & SLIM_FIXEDSTRING_HASHMASK));
	if (in_linebreak)
		SLIM_DP((""));
	TFixedString_UnlocateX(self);
}
#endif

#else

slim_bool
TFixedString_EqualSS(TFixedString self, slim_char *in_s, slim_int in_len)
{
	return TString_EqualSS(self, in_s, in_len);
}

#endif
