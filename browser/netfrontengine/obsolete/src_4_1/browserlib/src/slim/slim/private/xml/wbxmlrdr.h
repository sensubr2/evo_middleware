/*
	wbxmlrdr.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#ifndef SLIM_WBXML_READER_H_PRIVATE
#define SLIM_WBXML_READER_H_PRIVATE

#include <slim/libinet.h>

SLIM_BEGIN_C_LINKAGE

/*
 * BinaryXMLReader
 */
#define TBinaryXMLReader_Class(self) ((TBinaryXMLReaderClass *)(self)->fBase.fClass)
#define TBinaryXMLReader_CharSet(self) TBinaryXMLReader_GetCharacterEncoding((self))

SLIM_END_C_LINKAGE

#endif
