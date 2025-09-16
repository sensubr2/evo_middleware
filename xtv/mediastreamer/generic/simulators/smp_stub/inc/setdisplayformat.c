
#if !defined( _GETINT4_ )
#include "getint4.c"
#endif

int setDisplayFormat( uint32_t sfd )
{
	uint32_t fmt ;
/*  SURFACE_DISPLAY_FORMAT_NO_REFORMAT    (0)
 *  SURFACE_DISPLAY_FORMAT_PAN_AND_SCAN   (1)
 *  SURFACE_DISPLAY_FORMAT_LETTERBOX      (2)
 *  SURFACE_DISPLAY_FORMAT_CENTRE_CUT_OUT  (3)
*/
	printf( "SURFACE_SET_DISPLAY_FORMAT\n" );
	printf( "\t 0: NO_REFORMAT\n"
			"\t	1: PAN_AND_SCAN\n"
			"\t	2: LETTER_BOX\n"
			"\t	3: CENTRE_CUT_OUT\n" );
	fmt = getInt4( " Format", 0, 0, 3 );

    if( ioctl( sfd, SURFACE_SET_DISPLAY_FORMAT, &fmt) < 0 ) {
        printf ("*E*, ioctl(SURFACE_SET_DISPLAY_FORMAT) %s\n", errno2String() );
		return 0 ;
    }
    return 1;
}
