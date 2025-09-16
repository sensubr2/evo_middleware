/* openclose.c
 */

#if !defined( _OPENCLOSE_ )
#define _OPENCLOSE_

#include "testsleep.c"
#if !defined( DEV_BASE )
 #define DEV_BASE "/dev/nds"
#endif

/* ---------------------------------------------------------------------------- */
int test_open( char* surf, int minor, int exp )
{
	int rc ;
	char dev[50];

	sprintf( dev, "%s/%s%d", DEV_BASE, surf, minor );
	rc = open( dev, O_RDWR );
	test_sleep(DLY);
	if( rc == exp
	 || (rc > 0 && exp == 0 )) {
		printf( "open(%d)\n", minor );
	}
	else {
		printf( "*E* open(%s) failed (%d<>%d)\n", dev, rc, exp );
		rc = 0 ;
	}
	test_sleep(DLY);
	return rc ;
}

/* ---------------------------------------------------------------------------- */
int test_close( int fd, int exp )
{
	int rc ;
	rc = close( fd );
	if( rc == exp ) {
		test_sleep(DLY);
		printf( "close(%d)\n", fd );
	 	rc = 1 ;
	}
	else {
		test_sleep(DLY);
		printf( "*E* close(%d) failed (errno= %d)\n", fd, errno );
		rc = 0 ;
	}
	test_sleep(DLY);
	return rc ;
}
#endif // _OPENCLOSE_
