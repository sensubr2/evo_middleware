/*
	entityrslv.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_ENTITY_RESOLVER_H
#define SLIM_ENTITY_RESOLVER_H

SLIM_BEGIN_C_LINKAGE

struct TCDATAEntityResolverEntry_ {
	TFixedString fName;
	TFixedString fValue;
	slim_opaque fHashNext;
};
typedef struct TCDATAEntityResolverEntry_ TCDATAEntityResolverEntry;

#define SLIM_CDATAENTITYRESOLVER_FLAG_Strict	0x00000001

struct TCDATAEntityResolverExtKey_ {
	slim_split_ss fKey;
	slim_int fFlag;
};
typedef struct TCDATAEntityResolverExtKey_ TCDATAEntityResolverExtKey;

#define SLIM_ENTITY_RESOLVER_HASH_SIZE 16

struct TCDATAEntityResolver_ {
	TTree fTree;
	slim_pix fRoot;
	THash fHash;
	slim_opaque fHashTable[SLIM_ENTITY_RESOLVER_HASH_SIZE];
};
typedef struct TCDATAEntityResolver_ TCDATAEntityResolver;

SLIM_END_C_LINKAGE
#endif
