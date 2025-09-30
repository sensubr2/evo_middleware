#include "stdafx.h"


//int open(const char *filename, int oflag , int pmode);
BMOCK_FUNCTION(int, open, 2, 
			   (IN(const char *, filename),
			   IN(int, oflag)));


//int close(int handle);
BMOCK_FUNCTION(int, close, 1, (IN(int, handle)));

//int read(int handle, void *buffer, unsigned int count);
BMOCK_FUNCTION(int, read, 3,
			   (IN(int, handle),
			   RAW_MEM(OUT, void*, buffer, count),
			   IN(unsigned int, count)));

//int write(int handle, const void *buffer, unsigned int count);
BMOCK_FUNCTION(int, write, 3,
			   (IN(int, handle),
			   RAW_MEM(IN, const void*, buffer, count),
			   IN(unsigned int, count)));

//__int64 lseek(int handle, __int64 offset, int origin);
BMOCK_FUNCTION(__int64, lseek, 3,
			   (IN(int, handle),
			   IN(__int64, offset),
			   IN(int, origin)));

//__int64 tell(int handle);
BMOCK_FUNCTION(__int64, tell, 1, (IN(int, handle)));

//int eof(int handle);
BMOCK_FUNCTION(int, eof, 1, (IN(int, handle)));
