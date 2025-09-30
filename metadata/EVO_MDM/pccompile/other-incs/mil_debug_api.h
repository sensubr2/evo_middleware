/*****************************************************************************\
  Copyright (C) 2006-7  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: milestones API macros include header file

  ===========================================================================

  Written by Ilan Cohen, Sergio Guetta, and Mike Miller
  12/1/2007
\*****************************************************************************/

#ifndef _MIL_DEBUG_API_
#define _MIL_DEBUG_API_

/*****************************************************************************\
	\Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "xtvtypes.h"
#include "xdebug_api.h"
#ifdef XDEBUG_MILESTONES
#include "mil_xtv_sub_components.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define _MIL_SOM	0x5Au

/* Universal Fields */
#define _MIL_MSG_SOM_POS	0
#define _MIL_MSG_LEN_POS	1
#define _MIL_MSG_SEQ_POS	2
#define _MIL_MSG_CHECKSUM_POS	3
#define _MIL_MSG_TYPE_POS	4

/* Message types */
#define _MIL_TYPE_DATA 0u
#define _MIL_TYPE_CONTROL 1u
#define _MIL_TYPE_USE_CHECKSUM 0x80u

/* Control Message Fields */
#define _MIL_MSG_CONTROL_ENDIAN_POS 	5
#define _MIL_MSG_CONTROL_START          6

/* The next fields are XULONG offsets, after the endian byte */
#define _MIL_MSG_CONTROL_TZ_LPOS	0
#define _MIL_MSG_CONTROL_TPS_LPOS	1
#define _MIL_MSG_CONTROL_TICKS_LPOS 2
#define _MIL_MSG_CONTROL_SECS_LPOS	3
#define _MIL_MSG_CONTROL_MILLI_LPOS	4

/* Back to Integer offsets (from the beginning) */
#define _MIL_MSG_CONTROL_CRC_BITMAP_POS	26

/* Data Message Fields */
#define _MIL_MSG_DATA_START 		5
/* The next fields are XULONG offsets, starting from _MIL_MSG_DATA_START (inclusive!)*/
#define _MIL_MSG_DATA_TICKS_LPOS	0
#define _MIL_MSG_DATA_TASK_ID_LPOS	1
/* Back to integer offsets */
#define _MIL_MSG_DATA_STAT_POS		13
#define _MIL_MSG_DATA_COMP_POS		17
#define _MIL_MSG_DATA_SUBCOMP_POS	18
#define _MIL_MSG_DATA_MIL_ID_POS	19
#define _MIL_MSG_DATA_PARAMS		20

/* Standard minimum lengths: */
/* DATA message: 4*ticks + 4*task + 4*status + Comp + SubComp + MilID */
#define _MIL_MSG_DATA_FIXED_SIZE 15
/* CONTROL message: endian + 4*(5 things) + CRC */
#define _MIL_MSG_CONTROL_FIXED_SIZE 22


/* Type used for passing either XULONG or pointers */
typedef XULONG p_type;

#define PUBFUNC
#define PKGFUNC
#define PRVFUNC static

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
#ifdef XDEBUG_MILESTONES
extern XUCHAR * mil_str_bitmap[];
extern int mil_max_milestones[];
#endif





/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void MIL_old_log(XUCHAR *mil_msg_p, XUCHAR seq_no,
		const void  * p1, const void  * p2, const void  * p3, const void  * p4,
		const void  * p5, const void  * p6, const void  * p7, const void  * p8);
/*!<
  \Description: Old style milestone function. Formerly used by the inefficient macros. Used by the verifier and EPG functions (since there's no performance issue here)
  \Parameters:
      \- mil_msg_p : Buffer
	  \- seq_no    : sequence number
	  \- p1 - p8   : void * to the data to be inserted
  \Returns: none
\*===========================================================================*/
/*===========================================================================*/
PUBFUNC void MIL_old_log2(XUCHAR *mil_msg_p, char * mil_id_str, XUCHAR seq_no,
		const void  * p1, const void  * p2, const void  * p3, const void  * p4,
		const void  * p5, const void  * p6, const void  * p7, const void  * p8);
/*!<
  \Description: Old style milestone function. Used by the "new" EPG functions (since there's no performance issue here)
  \Parameters:
      \- mil_msg_p : Buffer
	  \- seq_no    : sequence number
	  \- p1 - p8   : void * to the data to be inserted
  \Returns: none
\*===========================================================================*/

/*===========================================================================*/
/*lint -save -e960 */ /* var_args */
PUBFUNC void MIL_log(int num_args, XULONG stat, XULONG comp, XULONG sub_comp, XULONG mil_id, char * mil_id_str, ...);
/*lint -restore */
/*!<
  \Description: New style milestone function. 
  \Parameters:
    \- stat    : Status
	  \- comp    : Component
	  \- subcomp : Subcomponent
		\- mil_id  : Milestone ID
		\- ...     : Parameters
  \Returns: none
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC void MIL_Init(void);
/*!<
  \Description: Initialize the milestone module 
  \Parameters:
  \Returns: none
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC void MIL_Start(void);
/*!<
  \Description: Start the milestone module (and send the first control msg)
  \Parameters:
  \Returns: none
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS MIL_get_msg_no(XUCHAR * msg_no);
/*!<
  \Description: return a unique sequence number
  \Parameters:
  \Returns: sequence number
\*===========================================================================*/

/*===========================================================================*/
XSTATUS MIL_Register (XULONG comp, unsigned long private_data);
/*!<
  \Description: register a "CRC" to be sent in the control message"
  \Parameters: comp - Component [of enum type MS_COMP]
	             private_data - the "CRC"
  \Returns: XSTATUS_OK
\*===========================================================================*/


/* These are the actual macros */
#ifdef XDEBUG_MILESTONES
#define MIL_LOG_0(stat, mil_id) \
	MIL_log(0, (XULONG) (stat), (XULONG) MS_COMPONENTS_ID, (XULONG) MS_SUB_COMPONENTS_ID, (XULONG) mil_id, #mil_id)

#define MIL_LOG_1(stat, mil_id, p1) \
	MIL_log(1, (XULONG) (stat), (XULONG) MS_COMPONENTS_ID, (XULONG) MS_SUB_COMPONENTS_ID, (XULONG) mil_id, #mil_id, (p1))

#define MIL_LOG_2(stat, mil_id, p1, p2) \
	MIL_log(2, (XULONG) (stat), (XULONG) MS_COMPONENTS_ID, (XULONG) MS_SUB_COMPONENTS_ID, (XULONG) mil_id, #mil_id, (p1), (p2))

#define MIL_LOG_3(stat, mil_id, p1, p2, p3) \
	MIL_log(3, (XULONG) (stat), (XULONG) MS_COMPONENTS_ID, (XULONG) MS_SUB_COMPONENTS_ID, (XULONG) mil_id, #mil_id, (p1), (p2), (p3))

#define MIL_LOG_4(stat, mil_id, p1, p2, p3, p4) \
	MIL_log(4, (XULONG) (stat), (XULONG) MS_COMPONENTS_ID, (XULONG) MS_SUB_COMPONENTS_ID, (XULONG) mil_id, #mil_id, (p1), (p2), (p3), (p4))

#define MIL_LOG_5(stat, mil_id, p1, p2, p3, p4, p5) \
	MIL_log(5, (XULONG) (stat), (XULONG) MS_COMPONENTS_ID, (XULONG) MS_SUB_COMPONENTS_ID, (XULONG) mil_id, #mil_id, (p1), (p2), (p3), (p4), (p5))

#define MIL_LOG_6(stat, mil_id, p1, p2, p3, p4, p5, p6) \
	MIL_log(6, (XULONG) (stat), (XULONG) MS_COMPONENTS_ID, (XULONG) MS_SUB_COMPONENTS_ID, (XULONG) mil_id, #mil_id, (p1), (p2), (p3), (p4), (p5), (p6))

#define MIL_LOG_7(stat, mil_id, p1, p2, p3, p4, p5, p6, p7) \
	MIL_log(7, (XULONG) (stat), (XULONG) MS_COMPONENTS_ID, (XULONG) MS_SUB_COMPONENTS_ID, (XULONG) mil_id, #mil_id, (p1), (p2), (p3), (p4), (p5), (p6), (p7))

#define MIL_LOG_8(stat, mil_id, p1, p2, p3, p4, p5, p6, p7, p8) \
	MIL_log(8, (XULONG) (stat), (XULONG) MS_COMPONENTS_ID, (XULONG) MS_SUB_COMPONENTS_ID, (XULONG) mil_id, #mil_id, (p1), (p2), (p3), (p4), (p5), (p6), (p7), (p8))

#else  /* XDEBUG_MILESTONES */

#define MIL_LOG_0(stat, mil_id)

#define MIL_LOG_1(stat, mil_id, p1)

#define MIL_LOG_2(stat, mil_id, p1, p2)

#define MIL_LOG_3(stat, mil_id, p1, p2, p3)

#define MIL_LOG_4(stat, mil_id, p1, p2, p3, p4)

#define MIL_LOG_5(stat, mil_id, p1, p2, p3, p4, p5)

#define MIL_LOG_6(stat, mil_id, p1, p2, p3, p4, p5, p6)

#define MIL_LOG_7(stat, mil_id, p1, p2, p3, p4, p5, p6, p7)

#define MIL_LOG_8(stat, mil_id, p1, p2, p3, p4, p5, p6, p7, p8)

#endif /* XDEBUG_MILESTONES */

#endif /* _MIL_DEBUG_API_ */
