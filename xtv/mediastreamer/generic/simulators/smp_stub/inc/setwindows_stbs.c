/* setwindows.c
 */
#if !defined( _SET_WINDOWS_ )
 #define _SET_WINDOWS_

#include "getint4.c"

void convertScalar( uint32_t* in )
{
	if( *in > 100 ) {
		printf( "*E* Value reduced to 100\n" );
		*in = 32767 ;
	}
	else if( *in == 100 )
		*in = 32767 ;
	else
		*in = ( (*in) * 32767 ) / 100 ;
}
int setWindows(
	uint32_t sfd, 				// sfd = open("surface0");
	SurfaceWindows* userSw )	// NULL or defaults
{
/**
 * From surface .h --
typedef struct {
    SurfaceInputWindow  input;
     uint32_t    type;
     Position    position;
     Dimension   dimension;
    SurfaceOutputWindow output;
     uint32_t    type;
     Position    position;
     Dimension   dimension;
} SurfaceWindows ;
*/
    uint32_t t1, t2 ;
	typedef struct {
		uint32_t def, min, max ;
	} winDef_t ;

    SurfaceWindows sw ;
	winDef_t *pWd ;
	static winDef_t scalar_defaults[] = {
		{   0, 0, 100 }, // x
		{   0, 0, 100 }, // y
		{ 100, 1, 100 }, // w
		{ 100, 1, 100 } // h
		}; 
	static winDef_t pixel_defaults[] = {
		{    0, 0, 1280 },	// x
		{    0, 0,  720 },	// y
		{ 1280, 0, 1280 },	// w
		{  720, 0,  720 }	// h
	};
 SurfaceWindows sw100;
#if 0
 = {
       { .type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR,
         .position.x = 0,
         .position.y = 0,
         .dimension.width  = 32767, /* 100% = 1280 */
         .dimension.height = 32767  /* 100% = 720 */
       },
       { .type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR,
         .position.x = 0,
         .position.y = 0,
         .dimension.width  = 32767, /* 100% = 1280 */
         .dimension.height = 32767  /* 100% = 720 */
       }
	};
#endif

	if( userSw == (void*)1 ) {	/* Reset to 100% */
			/* Copy 100% settings */
   sw100.input.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
   sw100.input.position.x = 0;
   sw100.input.position.y = 0;
   sw100.input.dimension.width  = 32767; /* 100% = 1280 */
   sw100.input.dimension.height = 32767;  /* 100% = 720 */
   sw100.output.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
   sw100.output.position.x = 0;
   sw100.output.position.y = 0;
   sw100.output.dimension.width  = 32767; /* 100% = 1280 */
   sw100.output.dimension.height = 32767;  /* 100% = 720 */

		sw = sw100 ;
	}
	else if( userSw != NULL ) {
		sw = *userSw ;
		if( sw.output.type == SURFACE_WINDOW_COORDINATE_TYPE_SCALAR ) {
			convertScalar( &sw.output.position.x );
		   	convertScalar( &sw.output.position.y );
		   	convertScalar( &sw.output.dimension.width );
		   	convertScalar( &sw.output.dimension.height );
		}
	
	}
	else {
		printf( "SURFACE_SET_WINDOWS parameters --\n" );
		printf( " Input:\n" );
		t1 = getInt4( "  Type [1/scalar 2/pixel]", 1, 1, 2 );
		if( t1 == SURFACE_WINDOW_COORDINATE_TYPE_SCALAR )
			pWd = scalar_defaults ;
		else
			pWd = pixel_defaults ;

		sw.input.type             = t1 ;
		sw.input.position.x       = getInt4( "  x", pWd[0].def, pWd[0].min, pWd[0].max );
		sw.input.position.y       = getInt4( "  y", pWd[1].def, pWd[1].min, pWd[1].max );
		sw.input.dimension.width  = getInt4( "  w", pWd[2].def, pWd[2].min, pWd[2].max );
		sw.input.dimension.height = getInt4( "  h", pWd[3].def, pWd[3].min, pWd[3].max );

		if( t1 == SURFACE_WINDOW_COORDINATE_TYPE_SCALAR ) {
			convertScalar( &sw.input.position.x );
		   	convertScalar( &sw.input.position.y );
		   	convertScalar( &sw.input.dimension.width );
		   	convertScalar( &sw.input.dimension.height );
		}
				// Error checks
	//		if( (x1 + w1) > 100
	//		 || (y1 + h1) > 100 ) 
	//			goto try2 ;

		printf( " Output:\n" );
		t2 = getInt4( "  Type [1/scalar 2/pixel]", 1, 1, 2 );
		if( t2 == SURFACE_WINDOW_COORDINATE_TYPE_SCALAR )
			pWd = scalar_defaults ;
		else
			pWd = pixel_defaults ;

	    sw.output.type = t2 ;
	    sw.output.position.x       = getInt4( "  x", pWd[0].def, pWd[0].min, pWd[0].max );
	    sw.output.position.y       = getInt4( "  y", pWd[1].def, pWd[1].min, pWd[1].max );
	    sw.output.dimension.width  = getInt4( "  w", pWd[2].def, pWd[2].min, pWd[2].max );
	    sw.output.dimension.height = getInt4( "  h", pWd[3].def, pWd[3].min, pWd[3].max );

		if( t2 == SURFACE_WINDOW_COORDINATE_TYPE_SCALAR ) {
	    	convertScalar( &sw.output.position.x );
	    	convertScalar( &sw.output.position.y );
	    	convertScalar( &sw.output.dimension.width );
	    	convertScalar( &sw.output.dimension.height );
		}
	}
	printf( "\nSURFACE_SET_WINDOWS: %d %d %d %d %d => %d %d %d %d %d\n",
		sw.input.type, sw.input.position.x, sw.input.position.y, sw.input.dimension.width, sw.input.dimension.height,
		sw.output.type, sw.output.position.x, sw.output.position.y, sw.output.dimension.width, sw.output.dimension.height );
		
    // Configure surface 0 (video)
    if( ioctl( sfd, SURFACE_SET_WINDOWS, &sw) < 0 ) {
        printf ("*E*, ioctl(SURFACE_SET_WINDOWS) %s\n", errno2String() );
		return 0 ;
    }
    return 1;
}
#endif
