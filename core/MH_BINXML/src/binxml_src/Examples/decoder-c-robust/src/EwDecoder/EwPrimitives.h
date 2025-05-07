/** Base decoder type declarations.
 *@file EwPrimitives.h
 */
#ifndef _EWPRIMITIVESH
#define _EWPRIMITIVESH

/*typedef unsigned char	EwChar;*/
typedef char			EwChar;
typedef unsigned char	EwByte;
typedef unsigned char	EwUByte;
typedef short			EwShort;
typedef unsigned short	EwUShort;
typedef int				EwInt;
typedef unsigned int	EwUInt;
typedef double			EwDouble;
typedef float			EwFloat;
#ifdef WIN32
typedef __int64			EwLong;
#else
typedef long			EwLong;
#endif

#ifndef NULL
    #define NULL 0
#endif

#define null 0

typedef unsigned char EwU8;
typedef unsigned short EwU16;
typedef unsigned int EwU32;

typedef signed char EwS8;
typedef signed short EwS16;
typedef signed int EwS32;

/*#ifndef __cplusplus*/
    typedef EwU8 EwBool;
    #define false (EwBool)0
    #define true (EwBool)1
/*#endif*/

#endif
