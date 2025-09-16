/* findvideo.c
 */
#if !defined( _FIND_SURFACE_ )
 #define _FIND_SURFACE_

#include <stdio.h>
#include <fcntl.h>

#ifdef STBS
#include <stropts.h>
#else
#include <sys/ioctl.h>
#endif

#include "platform_config.h"
#include "surface.h"

#include "openclose.c"

	/* Find Nth surface of specified type */
int findSurface(
	uint32_t type,	// 0/Osd, SURFACE_CAP_IFRAME, or SURFACE_CAP_VIDEO
	int first )
{
	SurfaceCaps caps ;
	int fds, i ;

	for( i=0; i < NUM_SURFACE_DEVICES; i++ ) {

		if( (fds = test_open( "surface", i, 0 )) < 0 )
			return -1 ;

		if( ioctl( fds, SURFACE_GET_CAPS, &caps ) < 0 ) {
			printf( "*E* SURFACE_GET_CAPS(%d) failed %s\n", i, errno2String() );
			close(fds);
			return -2 ;
		}
		close(fds);

			/* If desired surface type (IFRAME, VIDEO or OSD)
			 *	return surface index
			 */
//Debug //printf( "0x%X - 0x%X - %d\n", caps.functionalityMask, type, first ); 

		if(   type == SURFACE_CAP_IFRAME
		  && (caps.functionalityMask & type)
		  &&  first == 0 ) {
			 return i ;
			--first ;
		}
		else if(  type == SURFACE_CAP_VIDEO
			  && (caps.functionalityMask & type)
			  &&  first == 0 ) {
				 return i ;
			--first ;
		}
		else if( !(caps.functionalityMask & ( SURFACE_CAP_IFRAME | SURFACE_CAP_VIDEO ))
			  &&  first == 0 ) {
				return i ;
			--first ;
		}
	}
	return -3 ;
}

int findStillSurface( int first )	// 0,1,2, ...
{
	return findSurface( SURFACE_CAP_IFRAME, first );
}
int findVideoSurface( int first )	// 0,1,2, ...
{
	return findSurface( SURFACE_CAP_VIDEO, first );
}

int findOsdSurface( int first )	// 0,1,2, ...
{
	return findSurface( 0 /*SURFACE_TYPE_OSD*/, first );
}
#endif
