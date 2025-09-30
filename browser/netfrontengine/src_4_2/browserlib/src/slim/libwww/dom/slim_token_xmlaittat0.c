/*
	slim_token_xmlaittat0.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/token/xmlaittat.h>

SLIM_ROM slim_char cSlim_TokenName_XMLAITTAT[] = {
	 65,108,103,111,114,105,116,104,109,  0, 85, 82, 73,  0,
};

SLIM_ROM TAITXMLAttributeInfo cSlim_Token_XMLAITTAT[] = {
{ { SLIM_TKOFF_XMLAITTAT_Algorithm, 1093, SLIM_TOKEN_NONEXT, SLIM_TKID_XMLAITTAT_Algorithm, SLIM_TKLEN_XMLAITTAT_Algorithm } },
{ { SLIM_TKOFF_XMLAITTAT_URI, 16294, SLIM_TOKEN_NONEXT, SLIM_TKID_XMLAITTAT_URI, SLIM_TKLEN_XMLAITTAT_URI } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_XMLAITTAT[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_XMLAITTAT_Algorithm,
	SLIM_TKID_XMLAITTAT_URI,
	SLIM_TOKEN_NONEXT,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_XMLAITTAT = {
	sizeof(TAITXMLAttributeInfo), 4, 3
};

TAITXMLAttributeInfo *
AITXMLAttributeInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_XMLAITTAT,
		(slim_char *)cSlim_TokenName_XMLAITTAT, (slim_byte *)cSlim_Token_XMLAITTAT,
		(slim_short *)cSlim_TokenHashTable_XMLAITTAT, in_s, in_slen);
}
