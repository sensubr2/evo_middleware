/*
	slim_parser_rssmod.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/www/ml/feed/dcel.h>
#include <slim/private/www/ml/feed/synel.h>
#include <slim/private/www/ml/feed/contel.h>

#ifdef SLIM_CONFIG_USE_RSS

/* Dublin Core Schema */

static TxxMLElementInfo *
DCSchema_DefaultFindElementByX(slim_char *in_s, slim_int in_len_or_id)
{
	if(in_s)
		return (TxxMLElementInfo *)DCElementInfo_CaseFindSS(in_s, in_len_or_id);
	else if(0 <= in_len_or_id && in_len_or_id < SLIM_TOKEN_DCEL_TOKENS)
		return (TxxMLElementInfo *)DCElementInfo_GetItem(in_len_or_id);
	return slim_nil;
}

static TxxMLAttrInfo *
DCSchema_DefaultFindAttrByX(slim_char *in_elem_s, slim_int in_elem_len_or_id, slim_char *in_s, slim_int in_len_or_id)
{
	return slim_nil;
}

static slim_bool
DCSchema_DefaultIsKnownNameSpace(slim_char *in_uri, slim_int in_len)
{
	TNSURIInfo *info;
	info = NSURIInfo_CaseFindSS(in_uri, in_len);
	return (info && TNSURIInfo_xxMLSchemaID(info) == SLIM_xxMLSCHEMA_DUBLIN_CORE);
}

void
TDCSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id)
{
	TxxMLSchema_Initialize(self, in_schema_id, SLIM_xxML_DUBLIN_CORE,
		DCSchema_DefaultFindElementByX, DCSchema_DefaultFindAttrByX,
		DCSchema_DefaultIsKnownNameSpace, slim_nil);
}

/* Syndication Schema */

static TxxMLElementInfo *
SynSchema_DefaultFindElementByX(slim_char *in_s, slim_int in_len_or_id)
{
	if(in_s)
		return (TxxMLElementInfo *)SynElementInfo_CaseFindSS(in_s, in_len_or_id);
	else if(0 <= in_len_or_id && in_len_or_id < SLIM_TOKEN_SYNEL_TOKENS)
		return (TxxMLElementInfo *)SynElementInfo_GetItem(in_len_or_id);
	return slim_nil;
}

static TxxMLAttrInfo *
SynSchema_DefaultFindAttrByX(slim_char *in_elem_s, slim_int in_elem_len_or_id, slim_char *in_s, slim_int in_len_or_id)
{
	return slim_nil;
}

static slim_bool
SynSchema_DefaultIsKnownNameSpace(slim_char *in_uri, slim_int in_len)
{
	TNSURIInfo *info;
	info = NSURIInfo_CaseFindSS(in_uri, in_len);
	return (info && TNSURIInfo_xxMLSchemaID(info) == SLIM_xxMLSCHEMA_SYNDICATION);
}

void
TSynSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id)
{
	TxxMLSchema_Initialize(self, in_schema_id, SLIM_xxML_SYNDICATION,
		SynSchema_DefaultFindElementByX, SynSchema_DefaultFindAttrByX,
		SynSchema_DefaultIsKnownNameSpace, slim_nil);
}

/* Content Schema */

static TxxMLElementInfo *
ContSchema_DefaultFindElementByX(slim_char *in_s, slim_int in_len_or_id)
{
	if(in_s)
		return (TxxMLElementInfo *)ContElementInfo_CaseFindSS(in_s, in_len_or_id);
	else if(0 <= in_len_or_id && in_len_or_id < SLIM_TOKEN_CONTEL_TOKENS)
		return (TxxMLElementInfo *)ContElementInfo_GetItem(in_len_or_id);
	return slim_nil;
}

static TxxMLAttrInfo *
ContSchema_DefaultFindAttrByX(slim_char *in_elem_s, slim_int in_elem_len_or_id, slim_char *in_s, slim_int in_len_or_id)
{
	return slim_nil;
}

static slim_bool
ContSchema_DefaultIsKnownNameSpace(slim_char *in_uri, slim_int in_len)
{
	TNSURIInfo *info;
	info = NSURIInfo_CaseFindSS(in_uri, in_len);
	return (info && TNSURIInfo_xxMLSchemaID(info) == SLIM_xxMLSCHEMA_CONTENT);
}

void
TContSchema_Initialize(TxxMLSchema *self, slim_int in_schema_id)
{
	TxxMLSchema_Initialize(self, in_schema_id, SLIM_xxML_CONTENT,
		ContSchema_DefaultFindElementByX, ContSchema_DefaultFindAttrByX,
		ContSchema_DefaultIsKnownNameSpace, slim_nil);
}

#endif /* SLIM_CONFIG_USE_RSS */
