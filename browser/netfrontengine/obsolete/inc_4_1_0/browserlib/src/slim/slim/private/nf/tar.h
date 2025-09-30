/*
	tar.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#ifndef SLIM_NF_TAR_H_PRIVATE
#define SLIM_NF_TAR_H_PRIVATE

#include <slim/basis/base.h>
#include <slim/private/nf/hstream.h>


typedef struct iTarArchive_ **TTarArchive;
typedef struct iTarDesc_ **TTarDesc;

typedef struct iTarArchive_ iTarArchive;
typedef struct iTarDesc_ iTarDesc;

struct iTarArchive_ {
	THStream fStream;
};

struct iTarDesc_ {
	TTarArchive fArchive;
	slim_int fHead;
	slim_int fSize;
	slim_int fCurrent; /* from content head */
};

#endif
