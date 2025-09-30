/*
	stream.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_NF_STRMIMPL_H
#define SLIM_NF_STRMIMPL_H

SLIM_BEGIN_C_LINKAGE

/*
 * VHandleStream
 */

typedef struct TVHandleStreamClass_ TVHandleStreamClass;
struct TVHandleStreamClass_ {
	TStreamClass fBase;
};

typedef struct TVHandleStream_ TVHandleStream;
struct TVHandleStream_ {
	TStream fBase;
	slim_vhandle fVHandle;    /* fixed size buffer */
	slim_int     fBufferSize; /* vhandle size */
	slim_int     fInflateUnit;
	slim_bool    fIsVHandleOwner;
};

typedef struct TTCPStream_ TTCPStream;
struct TTCPStream_ {
	TStream fBase;
	slim_int fDesc;
	slim_bool fWithClose;
};

typedef struct TTCPStreamClass_ TTCPStreamClass;
struct TTCPStreamClass_ {
	TStreamClass fBase;
};

SLIM_END_C_LINKAGE

#endif
