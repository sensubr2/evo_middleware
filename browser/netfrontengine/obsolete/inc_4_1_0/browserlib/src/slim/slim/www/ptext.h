/*
	ptext.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_PLAINTEXT_H
#define SLIM_WWW_PLAINTEXT_H

SLIM_BEGIN_C_LINKAGE

typedef struct TPTextParserClass_ TPTextParserClass;
struct TPTextParserClass_ {
	TContentParserClass fBase;
};

typedef struct TPTextPageMakerClass_ TPTextPageMakerClass;
struct TPTextPageMakerClass_ {
	TPageMakerClass fBase;
};

struct TPTextBox_Text_ {
	TOutlineItem_Text fBase;
	slim_pix fEditorTextNode;
};
typedef struct TPTextBox_Text_ TPTextBox_Text;



SLIM_END_C_LINKAGE
#endif
