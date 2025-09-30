/*
	psavemht.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef PAGESAVE_MHT_H
#define PAGESAVE_MHT_H

SLIM_BEGIN_C_LINKAGE

#define SLIM_MIME_LINE_MAX_LEN (1024) /* near 1000 */

typedef slim_vhandle TMimeCodecData;

struct TMimePartPosInfo_ {
	slim_int fStartPos;
	slim_int fEndPos;
};
typedef struct TMimePartPosInfo_ TMimePartPosInfo;

typedef struct iTMimeMessageHeaderParameter_
{
	TString fName;
	TString fValue;
} iTMimeMessageHeaderParameter;
typedef iTMimeMessageHeaderParameter *piTMimeMessageHeaderParameter;
typedef iTMimeMessageHeaderParameter **TMimeMessageHeaderParameter;

typedef struct iTMimeMessageHeader_
{
	TString fName;
	TString fValue;
	TOpaqueList fParameters;
	slim_int fIsParseDone;
} iTMimeMessageHeader;
typedef iTMimeMessageHeader *piTMimeMessageHeader;
typedef iTMimeMessageHeader **TMimeMessageHeader;

typedef struct iTMimeHeader_
{
	TOpaqueList fMessageHeaders;
	slim_int fState;
	TMimeMessageHeader fMH;
} iTMimeHeader;
typedef iTMimeHeader *piTMimeHeader;
typedef iTMimeHeader **TMimeHeader;

typedef struct iTMimeContent_
{
	slim_int fRefCount;
	slim_int fSize;
	TMimeCodecData fBody;
} iTMimeContent;
typedef iTMimeContent *piTMimeContent;
typedef iTMimeContent **TMimeContent;

typedef struct iTMimeContainer_
{
	TMimeHeader fHeader;
	TMimeContent fContent;
} iTMimeContainer;
typedef iTMimeContainer *piTMimeContainer;
typedef iTMimeContainer **TMimeContainer;


typedef struct iTMimeContainerFactory_
{
	TTree fTree;
	slim_pix fRoot;
	slim_pix fParent;
	slim_pix fNow;
	TMimeHeader fHeader;
	TMimeContainer fContainer;
	slim_int fState;
	slim_bool fIsMultipart;
	TString fBoundary;
	slim_byte fBuffer[SLIM_MIME_LINE_MAX_LEN];
	slim_int fBufferLen;
	slim_int fCurPos;
	TMimePartPosInfo fPosInfo;
	void (*fNotifyCompletePartProc)(struct iTMimeContainerFactory_ *in_factory);
	slim_opaque fUserData;
} iTMimeContainerFactory;
typedef iTMimeContainerFactory *piTMimeContainerFactory;
typedef iTMimeContainerFactory **TMimeContainerFactory;

typedef void (*NotifyCompleteProc)(struct iTMimeContainerFactory_ *in_factory);

SLIM_END_C_LINKAGE
#endif
