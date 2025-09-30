/*
	slim_token_xmlaittel0.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/token/xmlaittel.h>

SLIM_ROM slim_char cSlim_TokenName_XMLAITTEL[] = {
	 97,112,112, 78, 97,109,101,  0, 97,112,112,108,105, 99, 97,116,
	105,111,110,  0, 97,112,112,108,105, 99, 97,116,105,111,110, 66,
	111,117,110,100, 97,114,121,  0, 97,112,112,108,105, 99, 97,116,
	105,111,110, 68,101,115, 99,114,105,112,116,111,114,  0, 97,112,
	112,108,105, 99, 97,116,105,111,110, 73,100,101,110,116,105,102,
	105,101,114,  0, 97,112,112,108,105, 99, 97,116,105,111,110, 76,
	105,115,116,  0, 97,112,112,108,105, 99, 97,116,105,111,110, 76,
	111, 99, 97,116,105,111,110,  0, 97,112,112,108,105, 99, 97,116,
	105,111,110, 83,112,101, 99,105,102,105, 99, 68,101,115, 99,114,
	105,112,116,111,114,  0, 97,112,112,108,105, 99, 97,116,105,111,
	110, 84,114, 97,110,115,112,111,114,116,  0, 97,112,112,108,105,
	 99, 97,116,105,111,110, 85,115, 97,103,101, 68,101,115, 99,114,
	105,112,116,111,114,  0,
};

SLIM_ROM TAITXMLElementInfo cSlim_Token_XMLAITTEL[] = {
{ { SLIM_TKOFF_XMLAITTEL_appName, 50555, SLIM_TOKEN_NONEXT, SLIM_TKID_XMLAITTEL_appName, SLIM_TKLEN_XMLAITTEL_appName } },
{ { SLIM_TKOFF_XMLAITTEL_application, 18134, SLIM_TOKEN_NONEXT, SLIM_TKID_XMLAITTEL_application, SLIM_TKLEN_XMLAITTEL_application } },
{ { SLIM_TKOFF_XMLAITTEL_applicationBoundary, 16961, SLIM_TKID_XMLAITTEL_applicationSpecificDescriptor, SLIM_TKID_XMLAITTEL_applicationBoundary, SLIM_TKLEN_XMLAITTEL_applicationBoundary } },
{ { SLIM_TKOFF_XMLAITTEL_applicationDescriptor, 16111, SLIM_TOKEN_NONEXT, SLIM_TKID_XMLAITTEL_applicationDescriptor, SLIM_TKLEN_XMLAITTEL_applicationDescriptor } },
{ { SLIM_TKOFF_XMLAITTEL_applicationIdentifier, 18466, SLIM_TKID_XMLAITTEL_applicationLocation, SLIM_TKID_XMLAITTEL_applicationIdentifier, SLIM_TKLEN_XMLAITTEL_applicationIdentifier } },
{ { SLIM_TKOFF_XMLAITTEL_applicationList, 64476, SLIM_TKID_XMLAITTEL_applicationUsageDescriptor, SLIM_TKID_XMLAITTEL_applicationList, SLIM_TKLEN_XMLAITTEL_applicationList } },
{ { SLIM_TKOFF_XMLAITTEL_applicationLocation, 61306, SLIM_TOKEN_NONEXT, SLIM_TKID_XMLAITTEL_applicationLocation, SLIM_TKLEN_XMLAITTEL_applicationLocation } },
{ { SLIM_TKOFF_XMLAITTEL_applicationSpecificDescriptor, 30233, SLIM_TOKEN_NONEXT, SLIM_TKID_XMLAITTEL_applicationSpecificDescriptor, SLIM_TKLEN_XMLAITTEL_applicationSpecificDescriptor } },
{ { SLIM_TKOFF_XMLAITTEL_applicationTransport, 15861, SLIM_TOKEN_NONEXT, SLIM_TKID_XMLAITTEL_applicationTransport, SLIM_TKLEN_XMLAITTEL_applicationTransport } },
{ { SLIM_TKOFF_XMLAITTEL_applicationUsageDescriptor, 16924, SLIM_TOKEN_NONEXT, SLIM_TKID_XMLAITTEL_applicationUsageDescriptor, SLIM_TKLEN_XMLAITTEL_applicationUsageDescriptor } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_XMLAITTEL[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_XMLAITTEL_applicationBoundary,
	SLIM_TKID_XMLAITTEL_applicationIdentifier,
	SLIM_TKID_XMLAITTEL_appName,
	SLIM_TKID_XMLAITTEL_applicationList,
	SLIM_TKID_XMLAITTEL_applicationTransport,
	SLIM_TKID_XMLAITTEL_application,
	SLIM_TKID_XMLAITTEL_applicationDescriptor,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_XMLAITTEL = {
	sizeof(TAITXMLElementInfo), 8, 7
};

TAITXMLElementInfo *
AITXMLElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_XMLAITTEL,
		(slim_char *)cSlim_TokenName_XMLAITTEL, (slim_byte *)cSlim_Token_XMLAITTEL,
		(slim_short *)cSlim_TokenHashTable_XMLAITTEL, in_s, in_slen);
}
