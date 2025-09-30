#ifndef  _MHWGENERIC_H_
#define  _MHWGENERIC_H_

/*
 * Copyright (c) CANAL+ Technologies All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : References
**
**  COMPONENT    : MhwGeneric.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: MhwGeneric.h,v 1.1 2006/05/03 16:07:52 lelalem Exp $
**
**  CREATION     : 25 Juin 1998 (15:05) 
**  AUTHOR       : Denis CHOULETTE (dchoulet)
**
**  MODIFICATION : 01 Fevrier 2005 (12:07) 
**  BY           : Fabrice LE PAVEC (flepavec)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  COMMENTS     :
**
*/

/* Generic information */

#define	target_sparc	    1
#define	target_st20		    2
#define	target_st20tp4		3
#define target_mcf5206      4
#define target_av7110       5
#define target_r3900        6
#define target_i386			7
#define target_mcf5307      8
#define target_arm16        9
#define target_arm32        10
#define target_win32		11
#define target_68340		12
#define target_i386_VCC	    target_win32 /* deprecated */
#define target_mcf5407      14
#define target_mcf5407_3g   15
#define target_ppc401       16
#define target_r5400        17
#define target_st40         18
#define target_st20tp4_dcu_1_8 19
#define target_r4100        20
#define target_ppc405       21
#define target_st40_18b     22
#define target_st40_18p1    23
#define target_arm920    	24
#define target_st20tp4_dcu_1_9 25
#define target_arm2_5_1     26
#define target_ppc403		27
#define target_sh4linux		28

#define	project_MediaOne	1
#define	project_Jupiter		2
#define	project_ChengHong	3
#define	project_MediaWeb	4
#define project_CSatG2      5
#define project_Orbit       6
#define project_WinFirst	7
#define project_MHCE		8
#define project_CSatG2v1    9
#define project_Orbitv1    	10
#define project_BGCTV_FT    11
#define project_BGCTV    12
#define project_IPBOX    13

/* Compiler specific informations */

#ifndef	__GNUC__
#	define	__attribute__(SOMETHING)
#endif

#if 0
/* Inutile pour l'instant...*/
#ifdef _MSC_VER
#	ifndef	DLIAPI
#		error DLIAPI must be defined for windows compiler
#	endif	/* DLIAPI */
#	ifndef	GRLAPI
#		error GRLAPI must be defined for windows compiler
#	endif	/* DLIAPI */
#else	/* ! _MSC_VER */
#	define	DLIAPI
#	define	GRLAPI
#endif	/* _MSC_VER */
#endif

/*
 * The following defines allows to define a copyright string
 * and to create a 'no-op' utilisation of the variable to avoid
 * optimizer suppression.
 * VALUE should be ????  but MUST be in the .c file
 */

#define	MHW_INDENT_STRING	s_IdentString

#define	MHW_DEFINE_IDENT_STRING(VALUE)		\
static volatile const char *MHW_INDENT_STRING = VALUE

#define	MHW_USE_IDENT_STRING	\
if (MHW_INDENT_STRING == (char *)NULL) \
	(void)sprintf((char *)NULL, "%s", MHW_INDENT_STRING);

#endif /*_MHWGENERIC_H_*/
