/*
	eblchannel.h
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*!
*	\file eblchannel.h
*	\brief EBLChannel.h
*/

#ifndef EBL_CHANNEL_H
#define EBL_CHANNEL_H

#include "ebl.h"

SLIM_BEGIN_C_LINKAGE

typedef struct iTEBLChannel_ iTEBLChannel;
struct iTEBLChannel_ {
	iTContentChannel fBase;
};

typedef iTEBLChannel **TEBLChannel;

typedef slim_int (*EBLChannel_WriteContentProc)(iTEBLChannel *base,
												TContentSpec in_spec,
												slim_split_ss *in_ss,
												slim_opaque in_userdata,
												slim_int *out_mimetype);

typedef struct TEBLChannelClass_ TEBLChannelClass;
struct TEBLChannelClass_
{
	TContentChannelClass		fBase;
	EBLChannel_WriteContentProc fWriteContent;
	hEBL						ebl;
};

slim_int iTEBLChannel_writeDefaultContent(iTEBLChannel *in_channel,
										  TContentSpec in_spec,
										  slim_split_ss *in_ss,
										  slim_opaque in_userdata,
										  slim_int *out_mimetype);

slim_bool EBLChannel_initialize(hEBL ebl, TEBLChannelClass *in_class,
					  TMIMEInfoClass *in_mime_class,
					  TURLSchemeInfoClass *in_scheme_class);
void EBLChannel_finalize(TEBLChannelClass *in_class);

SLIM_END_C_LINKAGE
#endif
