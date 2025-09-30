/*
	ijgslim.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_IJGJPEG_SLIM_H
#define SLIM_IJGJPEG_SLIM_H

#include <slim/libcore.h>


#ifndef NULL
#define NULL slim_nil
#endif
#define size_t slim_int
struct slim_ijgjpeg_file_dummy {
	int dummy;
};
#ifndef _FILE_DEFINED
typedef struct slim_ijgjpeg_file_dummy FILE;
#endif

#define MEMZERO(target,size)	slim_memset((void *)(target), 0, (size))
#define MEMCOPY(dest,src,size)	slim_memcpy((void *)(dest), (void *)(src), (size))

#define JFREAD(file,buf,sizeofbuf) ((size_t) 0)
#define JFWRITE(file,buf,sizeofbuf) ((size_t) 0)

#endif
