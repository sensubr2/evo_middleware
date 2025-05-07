/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Phase One API
*  Task/Module Name    :    GUI
*  File Name           :
*  Author              :    Peter Rogers
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.7  $$Author:   hallp  $$Date:   Jul 22 2004 10:55:52  $
*
******************************************************************************/

/* this is used to configure how the gui is built */

/* used in gui */
#ifdef DOUBLEBYTE_CHARSET_USED
#define OSDOBJ_POOL_BLOCK_SIZE 132	/* Keep structs aligned on word boundaries for 32 bit machines */	
#else
#define OSDOBJ_POOL_BLOCK_SIZE 68	/* Keep structs aligned on word boundaries for 32 bit machines */	
#endif

#define OSDOBJ_POOL_NUM_BLOCKS 300  /* JamesW increased from 170 for Ikonic+. If >9 programs were booked then there was insufficient 
                                       memory to allocate new strings and bits of the booked program list didn't display */

/* used in osdobj.h */
#define LIST_EXTRA_DATA 16

/* used in guipool.c */
#define NUM_POOLS 1

/* used in textobj.c */
#define NUM_LANG_TABLES 10

/* used in strnobj.c */
#define STRING_LENGTH (OSDOBJ_POOL_BLOCK_SIZE-4)

/* used in numobj.c */
#define MAX_DIGITS 10

/* tag types used in tag header */
#define OBJECT      1
#define LIST_TAG    2

/* include to turn on full validation of input parameters */
/* #define VALIDATE_INPUT */

/* IKONIC_MIN_FEATURES */

#undef BUILD_H_SCROLL_16C
#define BUILD_H_PROG_16C
#undef BUILD_V_SCROLL_16C
#define BUILD_V_PROG_16C

#undef BUILD_2BITOSD_BITMAPS
#undef BUILD_2BIT_TO_16C_BITMAPS

#define BUILD_MOVING_HL_LIST
#define BUILD_STATIC_HL_LIST

#if	defined(NORTH_AMERICAN_CABLE) || defined(SPACE_TV_FEATURES)
#define BUILD_REFRESH_LIST
#else
#undef BUILD_REFRESH_LIST
#endif /* defined(NORTH_AMERICAN_CABLE) || defined(SPACE_TV_FEATURES) */

#undef BUILD_2BPP_DRAWING

#define BUILD_RL1_COMP
#define BUILD_LC1_COMP




