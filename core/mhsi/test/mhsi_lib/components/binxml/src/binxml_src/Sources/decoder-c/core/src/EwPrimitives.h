/*
 *					NOTICE
 *
 * This source code is protected by copyright laws,
 * international copyright, patents, trade secrets and other
 * intellectual property rights.
 *
 * Except otherwise specified in the relevant written license
 * agreement duly executed between you and EXPWAY S.A., EXPWAY
 * S.A. shall retain all right, title, interest, ownership and
 * intellectual property rights in and to this source code.
 *
 * Whatever the rights granted to you in the license agreement,
 * you shall not, in any case, modify or create derivative
 * works of this source code in whole or part.
 *
 * You shall be responsible to take any appropriate security
 * measures to avoid such unauthorized actions.
 *
 * The present notice shall not be removed from the present
 * file nor altered.
 *
 * (c) EXPWAY S.A. - 2005
 */



/** Base decoder type declarations.
 *@file EwPrimitives.h
 */
#ifndef _EWPRIMITIVESH
#define _EWPRIMITIVESH

typedef char			EwChar;
typedef char			EwByte;
typedef unsigned char	EwUByte;
typedef short			EwShort;
typedef unsigned short	EwUShort;
typedef int				EwInt;
typedef unsigned int	EwUInt;
typedef double			EwDouble;
typedef float			EwFloat;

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

typedef EwU8 EwBool;
#define false (EwBool)0
#define true (EwBool)1

#endif
