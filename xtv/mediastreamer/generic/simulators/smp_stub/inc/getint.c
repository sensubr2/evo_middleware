/*
 *  getint.c 
 */
/*
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <poll.h>
#include <time.h>
#include <sys/select.h>
#include <common.h>
*/

uint getInt( char *s, uint def ) {
	char in[10];
	printf( "%s [%d]:", s, def );
        (void) fgets(in, sizeof(in), stdin);
	if( 0 == strlen(in) )
		return def ;
	sscanf( in, "%d", &def );
	return def ;
}
uint getHex( char *s, uint def ) {
	char in[10];
	printf( "%s [0x%x]:", s, def );
        (void) fgets(in, sizeof(in), stdin);
	if( 0 == strlen(in) )
		return def ;
	sscanf( in, "%x", &def );
	return def ;
}

