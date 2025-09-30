/*
	slim_token_svgda0.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#include <slim/libcore.h>
#include <slim/private/www/ml/svg/svgda.h>

SLIM_ROM slim_char cSlim_TokenName_SVGDA[] = {
	105,100,  0,102,105,114,115,116, 69,108,101,109,101,110,116, 67,
	104,105,108,100,  0,108, 97,115,116, 69,108,101,109,101,110,116,
	 67,104,105,108,100,  0,110,101,120,116, 69,108,101,109,101,110,
	116, 83,105, 98,108,105,110,103,  0,112,114,101,118,105,111,117,
	115, 69,108,101,109,101,110,116, 83,105, 98,108,105,110,103,  0,
	118,105,101,119,112,111,114,116,  0, 99,117,114,114,101,110,116,
	 83, 99, 97,108,101,  0, 99,117,114,114,101,110,116, 84,114, 97,
	110,115,108, 97,116,101,  0, 99,117,114,114,101,110,116, 82,111,
	116, 97,116,101,  0,108,111, 99, 97,108, 78, 97,109,101,  0,112,
	 97,114,101,110,116, 78,111,100,101,  0,110, 97,109,101,115,112,
	 97, 99,101, 85, 82, 73,  0,
};

SLIM_ROM TSVGDOMAttributeInfo cSlim_Token_SVGDA[] = {
{ { SLIM_TKOFF_SVGDA_id, 45575, SLIM_TKID_SVGDA_currentScale, SLIM_TKID_SVGDA_id, SLIM_TKLEN_SVGDA_id } },
{ { SLIM_TKOFF_SVGDA_firstElementChild, 65037, SLIM_TKID_SVGDA_lastElementChild, SLIM_TKID_SVGDA_firstElementChild, SLIM_TKLEN_SVGDA_firstElementChild } },
{ { SLIM_TKOFF_SVGDA_lastElementChild, 21053, SLIM_TOKEN_NONEXT, SLIM_TKID_SVGDA_lastElementChild, SLIM_TKLEN_SVGDA_lastElementChild } },
{ { SLIM_TKOFF_SVGDA_nextElementSibling, 53974, SLIM_TOKEN_NONEXT, SLIM_TKID_SVGDA_nextElementSibling, SLIM_TKLEN_SVGDA_nextElementSibling } },
{ { SLIM_TKOFF_SVGDA_previousElementSibling, 59132, SLIM_TOKEN_NONEXT, SLIM_TKID_SVGDA_previousElementSibling, SLIM_TKLEN_SVGDA_previousElementSibling } },
{ { SLIM_TKOFF_SVGDA_viewport, 24931, SLIM_TOKEN_NONEXT, SLIM_TKID_SVGDA_viewport, SLIM_TKLEN_SVGDA_viewport } },
{ { SLIM_TKOFF_SVGDA_currentScale, 46599, SLIM_TOKEN_NONEXT, SLIM_TKID_SVGDA_currentScale, SLIM_TKLEN_SVGDA_currentScale } },
{ { SLIM_TKOFF_SVGDA_currentTranslate, 45332, SLIM_TOKEN_NONEXT, SLIM_TKID_SVGDA_currentTranslate, SLIM_TKLEN_SVGDA_currentTranslate } },
{ { SLIM_TKOFF_SVGDA_currentRotate, 32962, SLIM_TOKEN_NONEXT, SLIM_TKID_SVGDA_currentRotate, SLIM_TKLEN_SVGDA_currentRotate } },
{ { SLIM_TKOFF_SVGDA_localName, 57903, SLIM_TOKEN_NONEXT, SLIM_TKID_SVGDA_localName, SLIM_TKLEN_SVGDA_localName } },
{ { SLIM_TKOFF_SVGDA_parentNode, 37646, SLIM_TKID_SVGDA_namespaceURI, SLIM_TKID_SVGDA_parentNode, SLIM_TKLEN_SVGDA_parentNode } },
{ { SLIM_TKOFF_SVGDA_namespaceURI, 38014, SLIM_TOKEN_NONEXT, SLIM_TKID_SVGDA_namespaceURI, SLIM_TKLEN_SVGDA_namespaceURI } },
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_SVGDA[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_SVGDA_currentRotate,
	SLIM_TKID_SVGDA_viewport,
	SLIM_TKID_SVGDA_currentTranslate,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_SVGDA_nextElementSibling,
	SLIM_TKID_SVGDA_id,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TKID_SVGDA_previousElementSibling,
	SLIM_TKID_SVGDA_firstElementChild,
	SLIM_TKID_SVGDA_parentNode,
	SLIM_TKID_SVGDA_localName,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_SVGDA = {
	sizeof(TSVGDOMAttributeInfo), 16, 15
};

TSVGDOMAttributeInfo *
SVGDOMAttributeInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_SVGDA,
		(slim_char *)cSlim_TokenName_SVGDA, (slim_byte *)cSlim_Token_SVGDA,
		(slim_short *)cSlim_TokenHashTable_SVGDA, in_s, in_slen);
}
