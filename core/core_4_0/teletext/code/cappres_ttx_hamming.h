#ifndef __CAPPRES_TTX_HAMMING_H__
#define __CAPPRES_TTX_HAMMING_H__


/* return the un-hammed 4-bit value at p[0], or -1
 * in case of unrecoverable error
 */
CAPPRES_API( int )
CAPPRES_TTX_hamm8( const unsigned char*  p );

/* return the two un-hammed 4-bit values at p[0] and p[1], or
 * -1 in case of unrecoverable error
 */
CAPPRES_API( int )
CAPPRES_TTX_hamm16( const unsigned char*  p );

/* return the unhammed 18-bits stored at p[0]..p[2],
 * or -1 in case of unrecoverable error
 */
CAPPRES_API( int )
CAPPRES_TTX_hamm24( const unsigned char* p );

/* */

#endif /* __CAPPRES_TTX_HAMMING_H__ */

