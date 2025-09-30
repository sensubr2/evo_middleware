/*
	wbxmltkz.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WBXML_TOKENIZER_H_PRIVATE
#define SLIM_WBXML_TOKENIZER_H_PRIVATE

SLIM_BEGIN_C_LINKAGE


/*
 * StringTable
 */
#define TWBXMLStringTable_CharSet(self) ((self)->fCharSet)


/*
 * Tokenizer
 */

enum {
	SLIM_WBXMLTKNZ_STATE_HEADER,
	SLIM_WBXMLTKNZ_STATE_BODY,
	SLIM_WBXMLTKNZ_STATE_ELEMENT,
	SLIM_WBXMLTKNZ_STATE_END,
	SLIM_WBXMLTKNZ_STATEs
};


#define SLIM_WBXMLTKNZ_FLAG_IN_HEAD	0x00000001

#define TWBXMLTokenizer_SetFlag(self, flag) ((self)->fFlag |= (flag))
#define TWBXMLTokenizer_ClearFlag(self, flag) ((self)->fFlag &= ~(flag))
#define TWBXMLTokenizer_CheckFlag(self, flag) ((self)->fFlag & (flag))

#define TWBXMLTokenizer_CharSet(self) ((self)->fCharSet)
#define TWBXMLTokenizer_PublicID(self) ((self)->fPubID)
#define TWBXMLTokenizer_TermChar(self) ((self)->fTermChar)
#define TWBXMLTokenizer_StringTable(self) (&(self)->fStringTable)



SLIM_END_C_LINKAGE
#endif
