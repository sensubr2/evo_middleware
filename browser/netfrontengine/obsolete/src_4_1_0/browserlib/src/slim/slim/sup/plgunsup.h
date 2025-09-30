/*
	plgunsup.h
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SUP_PLGUNSUP_H
#define SUP_PLGUNSUP_H

SLIM_BEGIN_C_LINKAGE

slim_int Sup_ReplaceUnsupported(THTMLAttrBuilder *self,
					   THTMLElementInfo *in_info, 
					   slim_pix in_pix);
slim_bool TNSPlugin_RegisterUnsupportedClass(TNSPlugin *self);
slim_bool Sup_Unsupported_Initialize(TWWWPixelMap *in_pixelmap_large,
									 TWWWPixelMap *in_pixelmap_small,
									 slim_char *in_msg_large_1,
									 slim_char *in_msg_large_2,
									 slim_char *in_msg_small);
void Sup_Unsupported_Finalize(void);

SLIM_END_C_LINKAGE

#endif /* SUP_PLGFOCUS_H */
