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



#ifndef _EWCONFIGH
#define _EWCONFIGH
/*
 This file contains the adjustable parameters and settings.
*/

/* VERSION of Portable BiM decoder */
#define PBD_VERSION					1
/*Maximal number of namespaces supported by this version PBD*/
#define MAX_NAMESPACES				256

/* INITial length of the dynamic structures */
#define	STACK_DEFAULT_SIZE			1024 /* in bytes, really each operation works with 4 bytes in same time.*/
#define	STRING_BUFFER_DEFAULT_SIZE	2048
#define INITIAL_DYN_PREFIX_SIZE		5
/**
 *  FEATUREs supported by the decoder.
 */
#define CONFIG_FEATURE_SKIP_HARDWARE	0
#define CONFIG_FEATURE_SKIP				1
#define CONFIG_FEATURE_SUBTYPING		1

#define CONFIG_FEATURE_MIXED			1

/**
 *  compatibility byte
 */
#define EW_COMPATIBILITY_BYTE ((EwChar)+1)

#endif
