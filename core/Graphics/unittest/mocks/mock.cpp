#include "stdafx.h"
#include "testcases.h"
#include <blitter.h>
using namespace bmock;

static int getBufferLength( int request ) 
{
	if( request == BLITTER_GET_CAPS_EX_VERSIONS )
		return sizeof( uint32_t );
	else if( request == BLITTER_GET_CAPS_EX )
		return sizeof( BlitterCapsEx );
	else if( request == BLITTER_GET_FORMAT_CONSTRAINTS )
		return sizeof( BlitterPixelFormatConstraints );
	else if ( request == BLITTER_GET_OPERATION_CAPS )
		return sizeof( BlitterOperationCaps );	
	else 
		return sizeof ( uint32_t );
}

/* Mock function for open function with prototype "int open(char *pathname, int flags);"*/
BMOCK_FUNCTION(int, open, 2,(IN(char *, pathname), IN(int, flags)))

/* Mock function for ioctl function with prototype "int ioctl(int fd, int request, void * versions);"*/
BMOCK_FUNCTION(int, ioctl, 3,(IN(int ,fd), IN(int, request), RAW_MEM(IN_OUT, void *const,outbuf, 100)))
BMOCK_FUNCTION (int32_t, getDALPixelFormat, 1, (IN(uint32_t ,davinciPixelFormat)))
BMOCK_FUNCTION(OS_EVENT *, OSSemCreate, 1,(IN(unsigned short int ,cnt)))
BMOCK_FUNCTION (void *, daVinciHEAP_allocate, 2, (IN(int, size), IN(int, user)))
BMOCK_FUNCTION (int8_t, GenUtil_GetSystemPixelFormat, 0,())
