/*
	slim_domainname.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>
#include <slim/private/token/hpstr.h>

#ifdef SLIM_CONFIG_USE_HTTP

typedef struct iTDomainHashNode_ iTDomainHashNode;
typedef struct iTDomainHashNode_ **TDomainHashNode;
struct iTDomainHashNode_ {
	TDomainHashNode fHashNext;
	slim_char fString[1];
};

#define TDomainHashNode_LockX(s) ((iTDomainHashNode *)slim_handle_lock((slim_handle)(s)))
#define TDomainHashNode_UnlockX(s) (slim_handle_unlock((slim_handle)(s)))
#define TDomainHashNode_LocateX(s) ((iTDomainHashNode *)slim_handle_locate((slim_handle)(s)))
#define TDomainHashNode_UnlocateX(s) (slim_handle_unlocate((slim_handle)(s)))

#define TDomainHashNode_Locate(self) (&((iTDomainHashNode *)slim_handle_locate((slim_handle)(self)))->fString[0])
#define TDomainHashNode_Unlocate(self) (slim_handle_unlocate((slim_handle)(self)))
#define TDomainHashNode_Lock(self)	(&((iTDomainHashNode *)slim_handle_lock((slim_handle)(self)))->fString[0])
#define TDomainHashNode_Unlock(self) (slim_handle_unlock((slim_handle)(self)))

static TDomainHashNode
DomainHashNode_NewSS(slim_char *in_domain, slim_int in_domain_len)
{
	TDomainHashNode obj;
	iTDomainHashNode *iobj;
	slim_char *s;

	obj = (TDomainHashNode)slim_handle_alloc(SLIM_OFFSETOF(iTDomainHashNode, fString[0]) + in_domain_len + 1);
	if (obj == slim_nil) {
		return slim_nil;
	}
	iobj = TDomainHashNode_LocateX(obj);
	iobj->fHashNext = slim_nil;
	s = &iobj->fString[0];
	if (in_domain != slim_nil) {
		slim_memcpy(s, in_domain, in_domain_len);
		s[in_domain_len] = 0;
	} else {
		slim_memset(s, 0, in_domain_len + 1);
	}
	TDomainHashNode_UnlocateX(obj);

	return obj;
}

static void
TDomainHashNode_Delete(TDomainHashNode in_node)
{
	slim_handle_free((slim_handle)in_node);
}


static slim_opaque
TDomainNameDB_HashKey(void *in_located_item)
{
	return (slim_opaque)&((iTDomainHashNode *)in_located_item)->fString[0];
}

static slim_int
TDomainNameDB_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	slim_char *key = (slim_char *)in_item_key;

	slim_format_ss_lower(key, key, slim_strlen(key));
	return slim_cs_hash(key);
}

static slim_int
TDomainNameDB_ExtHash(slim_opaque in_ext_key)
{
	slim_char *key = (slim_char *)in_ext_key;

	slim_format_ss_lower(key, key, slim_strlen(key));
	return slim_cs_hash(key);
}

static slim_bool
TDomainNameDB_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, 
						slim_opaque in_ext_key, slim_int in_full_hash)
{
	return slim_cs_istreq_cs((slim_char *)in_item_key, (slim_char *)in_ext_key);
}

static void *
TDomainNameDB_HashLock(slim_opaque in_item_coll, slim_opaque in_item)
{
	return TDomainHashNode_LockX((TDomainHashNode)in_item);
}

static void
TDomainNameDB_HashUnlock(slim_opaque in_item_coll, slim_opaque in_item)
{
	TDomainHashNode_UnlockX((TDomainHashNode)in_item);
}


/* domain level restriction for TLD */
#define SLIM_DOMAINNAMEDB_2LEVEL_TLD_START	(SLIM_TKID_HPSTR_com)
#define SLIM_DOMAINNAMEDB_2LEVEL_TLD_END		(SLIM_TKID_HPSTR_museum)
#define SLIM_DOMAINNAMEDB_3LEVEL_TLD_START	(SLIM_TKID_HPSTR_name)
#define SLIM_DOMAINNAMEDB_3LEVEL_TLD_END		(SLIM_TKID_HPSTR_zw)

/*
	in_domain[0] -- Top Level Domain
	in_domain[1] -- Second Level Domain
*/
static slim_int
DomainNameDB_DetermineDomainLevelRestriction(slim_split_ss *in_domain)
{
	slim_int i, rest;
	slim_bool found;

	/* IP Address */
	slim_ss_atoi(in_domain[0].s, in_domain[0].len, slim_nil, &rest);
	if (rest == 0) {
		return 4;
	}

	/* 2-Level TLD */
	for (i = SLIM_DOMAINNAMEDB_2LEVEL_TLD_START; i <= SLIM_DOMAINNAMEDB_2LEVEL_TLD_END; i++) {
		found = slim_ss_istreq_ss(
					in_domain[0].s, in_domain[0].len, 
					HTTPStringInfo_GetItemName(i), HTTPStringInfo_GetItemNameLen(i));
		if (found)
			return 2;
	}

	/* 3-Level TLD */
	for (i = SLIM_DOMAINNAMEDB_3LEVEL_TLD_START; i <= SLIM_DOMAINNAMEDB_3LEVEL_TLD_END; ++i) {
		found = slim_ss_istreq_ss(
					in_domain[0].s, in_domain[0].len, 
					HTTPStringInfo_GetItemName(i), HTTPStringInfo_GetItemNameLen(i));
		if (found)
			return 3;
	}

	/* check second level domain */
	return (in_domain[1].len > 2 ? 2 : 3);
}

static slim_bool
TDomainNameDB_IsPublicDomain(TDomainNameDB *self, slim_char *in_domain, slim_int in_domainlen)
{
	slim_char *buf;
	slim_split_ss ss1[2];
	slim_opaque find;

	if (in_domainlen <= 0)
		return slim_true;

	buf = slim_memory_alloc(in_domainlen + 1);
	if (buf == slim_nil) {
		return slim_true;
	}
	slim_memcpy(buf, in_domain, in_domainlen);
	buf[in_domainlen] = 0;
	find = THash_Find1(&self->fHashPublicDomains[SLIM_DOMAINNAMEDB_EXCLUDED_PUBLIC_DOMAIN], (slim_opaque)buf, slim_nil);
	if (find != slim_nil) {
		/* A domain excluded from public domain list is a private
		   domain. */
		slim_memory_free(buf);
		return slim_false;
	}

	find = THash_Find1(&self->fHashPublicDomains[SLIM_DOMAINNAMEDB_EXACT_PUBLIC_DOMAIN], (slim_opaque)buf, slim_nil);
	if (find != slim_nil) {
		slim_memory_free(buf);
		return slim_true;
	}

	/* Check the domain itself for the wildcard public domain list. */
	find = THash_Find1(&self->fHashPublicDomains[SLIM_DOMAINNAMEDB_WILDCARD_PUBLIC_DOMAIN], (slim_opaque)buf, slim_nil);
	if (find != slim_nil) {
		slim_memory_free(buf);
		return slim_true;
	}

	/* Strip the bottom level off. */
	SLIM_SPLIT_SS_SET(ss1[0], in_domain, in_domainlen);
	if (!slim_splboth_char(&ss1[0], SLIM_C('.'))) {
		/* If the domain has no dot in it, it's a TLD. It actually is
		   a private TLD because all public TLDs have been caught by
		   THash_Find1()s above. */
		slim_memory_free(buf);
		return slim_false;
	}

	/* Here we have an SLD or below, which is going to be checked for
	   the wildcard public domain list. */
	slim_memcpy(buf, ss1[0].s, ss1[0].len);
	buf[ss1[0].len] = 0;

	find = THash_Find1(&self->fHashPublicDomains[SLIM_DOMAINNAMEDB_WILDCARD_PUBLIC_DOMAIN], (slim_opaque)buf, slim_nil);
	slim_memory_free(buf);
	return find != slim_nil;
}


void
TDomainNameDB_Initialize(TDomainNameDB *self)
{
	THash_Initialize(
		&self->fHashPublicDomains[SLIM_DOMAINNAMEDB_EXACT_PUBLIC_DOMAIN],
		SLIM_DOMAINNAMEDB_EXACT_PUBLIC_DOMAIN_HASHSIZE,
		SLIM_OFFSETOF(iTDomainHashNode, fHashNext), slim_nil, slim_nil,
		TDomainNameDB_HashKey, TDomainNameDB_ItemHash,
		TDomainNameDB_ExtHash, TDomainNameDB_HashEqual,
		TDomainNameDB_HashLock, TDomainNameDB_HashUnlock,
		self->fHashTableExactPublicDomains);
	THash_Initialize(
		&self->fHashPublicDomains[SLIM_DOMAINNAMEDB_WILDCARD_PUBLIC_DOMAIN],
		SLIM_DOMAINNAMEDB_WILDCARD_PUBLIC_DOMAIN_HASHSIZE,
		SLIM_OFFSETOF(iTDomainHashNode, fHashNext), slim_nil, slim_nil,
		TDomainNameDB_HashKey, TDomainNameDB_ItemHash,
		TDomainNameDB_ExtHash, TDomainNameDB_HashEqual,
		TDomainNameDB_HashLock, TDomainNameDB_HashUnlock,
		self->fHashTableWildcardPublicDomains);
	THash_Initialize(
		&self->fHashPublicDomains[SLIM_DOMAINNAMEDB_EXCLUDED_PUBLIC_DOMAIN],
		SLIM_DOMAINNAMEDB_EXCLUDED_PUBLIC_DOMAIN_HASHSIZE,
		SLIM_OFFSETOF(iTDomainHashNode, fHashNext), slim_nil, slim_nil,
		TDomainNameDB_HashKey, TDomainNameDB_ItemHash,
		TDomainNameDB_ExtHash, TDomainNameDB_HashEqual,
		TDomainNameDB_HashLock, TDomainNameDB_HashUnlock,
		self->fHashTableExcludedPublicDomains);
}

void
TDomainNameDB_Finalize(TDomainNameDB *self)
{
	slim_int i, index, hash_sz;
	slim_opaque *hash_tbl;
	TDomainHashNode node, next;
	iTDomainHashNode *inode;
#ifdef SLIM_CONFIG_DEBUG
	slim_int node_count = 0, total_count = 0, level = 0, max_level = 0;
#endif

	for (index = 0; index < SLIM_DOMAINNAMEDB_PUBLIC_DOMAINS; index++) {
		switch (index) {
			case SLIM_DOMAINNAMEDB_EXACT_PUBLIC_DOMAIN:
				hash_sz = SLIM_DOMAINNAMEDB_EXACT_PUBLIC_DOMAIN_HASHSIZE;
				hash_tbl = self->fHashTableExactPublicDomains;
				break;
			case SLIM_DOMAINNAMEDB_WILDCARD_PUBLIC_DOMAIN:
				hash_sz = SLIM_DOMAINNAMEDB_WILDCARD_PUBLIC_DOMAIN_HASHSIZE;
				hash_tbl = self->fHashTableWildcardPublicDomains;
				break;
			case SLIM_DOMAINNAMEDB_EXCLUDED_PUBLIC_DOMAIN:
				hash_sz = SLIM_DOMAINNAMEDB_EXCLUDED_PUBLIC_DOMAIN_HASHSIZE;
				hash_tbl = self->fHashTableExcludedPublicDomains;
				break;
			default:
				hash_sz = 0;
				hash_tbl = slim_nil;
				SLIM_ASSERT(slim_false);
				break;
		}
#ifdef SLIM_CONFIG_DEBUG
		max_level = 0;
		level = 0;
		total_count = 0;
		node_count = 0;
#endif
		for (i = 0; i < hash_sz; i++) {
			node = (TDomainHashNode)(hash_tbl[i]);
#ifdef SLIM_CONFIG_DEBUG
			if (node != slim_nil) {
				node_count++;
			}
			if (max_level < level) {
				max_level = level;
			}
			level = 0;
#endif
			while (node != slim_nil) {
				inode = TDomainHashNode_LocateX(node);
				next = inode->fHashNext;
				TDomainHashNode_UnlocateX(node);
				TDomainHashNode_Delete(node);
				node = next;
#ifdef SLIM_CONFIG_DEBUG
				total_count++;
				level++;
#endif
			}
		}
		SLIM_DP(("Public domain total count: %d, hash conflict count %d, max sublist length %d", total_count, total_count - node_count, max_level));
		THash_Finalize(&self->fHashPublicDomains[index]);
	}
}

slim_int
TDomainNameDB_AddPublicDomain(TDomainNameDB *self, slim_char *in_domain, slim_int in_len, slim_int in_type)
{
	THash *hash;
	TDomainHashNode new_node;
	slim_int hash_value;
	slim_opaque find;

	if (in_type < SLIM_DOMAINNAMEDB_EXACT_PUBLIC_DOMAIN ||
		SLIM_DOMAINNAMEDB_EXCLUDED_PUBLIC_DOMAIN < in_type) {
		return SLIM_E_INVAL;
	}
	if (!in_domain || in_len <= 0) {
		return SLIM_E_OK;
	}

	hash = &self->fHashPublicDomains[in_type];

	new_node = DomainHashNode_NewSS(in_domain, in_len);
	if (!new_node) {
		return SLIM_E_NOMEM;
	}
	/* fill in hash table */
	find = THash_Find1(hash, (slim_opaque)TDomainHashNode_Lock(new_node), &hash_value);
	TDomainHashNode_Unlock(new_node);
	if (!find) {
		THash_Insert1(hash, (slim_opaque)new_node, TDomainHashNode_LockX(new_node), hash_value);
		TDomainHashNode_UnlockX(new_node);
	} else {
		TDomainHashNode_Delete(new_node);
	}
	return SLIM_E_OK;
}

slim_bool
TDomainNameDB_IsLegalDomainX(TDomainNameDB *self, slim_char *in_domain, slim_int in_domainlen, slim_bool in_script)
{
	/*
		"http://www.netscape.com/newsref/std/cookie_spec.html" states as follows.

			Only hosts within the specified domain can set a cookie for a domain.
			In addition, domain names must use at least two or three periods.
			Any domain in the COM, EDU, NET, ORG, GOV, MIL, and INT categories requires only two periods.
			all other domains require at least three periods.

		But, top-levele-domain isn't distinguished with many other browser.
		Therefore, If there are beyond two periods, we decide it legal domain.
	*/

	slim_int level, level_restrict;
	slim_split_ss ss[2], domain[2];

	SLIM_ENTER(TDomainNameDB_IsLegalDomainX);

	if (in_domainlen <= 0)
		return slim_false;

	if (in_domain[0] == SLIM_C('.')) {
		if (in_script) {
			/* ".xxx.com" is an invalid domain */
			return slim_false;
		} else {
			/* allow ".xxx.com" */
			in_domain++;
			in_domainlen--;

			/* "." and "..xxx.com" are invalid domains */
			if (in_domainlen <= 0 || in_domain[0] == SLIM_C('.')) {
				return slim_false;
			}
		}
	}

	level = 0;
	SLIM_SPLIT_SS_SET(ss[0], in_domain, in_domainlen);

	for (;;) {
		slim_rsplboth_char(&ss[0], SLIM_C('.'));
		if (ss[1].len <= 0) {
			/* "xxx..com" and "xxx.com." are invalid domains */
			return slim_false;
		}
		if (level == 0) {
			domain[0] = ss[1];	/* TLD */
		} else if (level == 1) {
			domain[1] = ss[1];	/* SLD */
		}
		level++;
		if (ss[0].len <= 0)
			break;
	}

	if (level < 2)
		return slim_false;

	level_restrict = DomainNameDB_DetermineDomainLevelRestriction(&domain[0]);
	if (level < level_restrict)
		return slim_false;

	/* search in Public domain list */
	return !TDomainNameDB_IsPublicDomain(self, in_domain, in_domainlen);
}

#endif /* SLIM_CONFIG_USE_HTTP */

