/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XDEBUG - debug mesasages library API

  ===========================================================================

\*****************************************************************************/

#ifndef _XDEBUG_EXTERNAL_H_
#define _XDEBUG_EXTERNAL_H_

#define _XDEBUG_H_															 /* xdebug.h should never be called after xdebug_api.h */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */

#ifdef __cplusplus
extern          "C" {
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* Debug Levels */
#define XDEBUG_LEVEL_FATAL				(0uL)
#define XDEBUG_LEVEL_ERROR				(1uL)
#define XDEBUG_LEVEL_WARNING			(2uL)
#define XDEBUG_LEVEL_CAUTION			(3uL)
/* DTV - this is called NOTICE */
#define XDEBUG_LEVEL_MILESTONE		(4uL)
/* DTV - this is called DEBUG */
#define XDEBUG_LEVEL_LOW_REPORT		(5uL)
/* DTV - this is called API */
#define XDEBUG_LEVEL_HIGH_REPORT	(6uL)
#define XDEBUG_LEVEL_ALL_OLD			(7uL)

#define XDEBUG_LEVEL_MSG					(8uL)
#define XDEBUG_LEVEL_API					(9uL)
#define XDEBUG_LEVEL_EVN					(10uL)

#define XDEBUG_LEVEL_UD_0					(11uL)	/* Per internal User Definition */
#define XDEBUG_LEVEL_UD_1					(12uL)
#define XDEBUG_LEVEL_UD_2					(13uL)
#define XDEBUG_LEVEL_UD_3					(14uL)
#define XDEBUG_LEVEL_UD_4					(15uL)

#ifndef XDEBUG_BIT_ID
#define	XDEBUG_BIT_ID(g)		( ((XULONG)1) << g)
#endif /* XDEBUG_BIT_ID */

/* Level Flags */
#define XDEBUG_BINARY_DATA_FLAG			(0x80000000uL)	/* Binary data will be printed specially (eventually UDP
																								   for the Milestones -- currently, it's dumped to the serial port */
#define XDEBUG_UART_MSG_FLAG				(0x40000000uL)	/* If this flag is set in msg_flag, it will be written also to UART (it is important in case D2D is used) */

#define XDEBUG_NO_ENCRYPT_FLAG			(0x20000000uL)	/* If this flag is set, do not encrypt this message */

#define XDEBUG_NO_STACK_CK_FLAG			(0x10000000uL)	/* If this flag is set, do no stack check will be done */

#define XDEBUG_POPUP_EPG_FLAG				(0x10000000uL)	/* In case of EPG only, will be used for POPUP usage */

#define XDEBUG_ENCRYP_DONE_FLAG			(0x08000000uL)	/* Encryption was done on this msg */

#define XDEBUG_LABU_MSG_FLAG				(0x04000000uL)	/* like XDEBUG_UART_MSG_FLAG, but only in case of LAB debugging, while XDEBUG_UART_MSG_FLAG will be used in the field as well. (for example for "WAD" EPG msgs) */
#define XDEBUG_TO_DO_ENCRYPTION			(XDEBUG_NO_ENCRYPT_FLAG | XDEBUG_ENCRYP_DONE_FLAG)

#define XDEBUG_RAW_MSG_FLAG					(0x02000000uL)	/* This msg shuld be printed RAW - no new lines or headers */

#define XDEBUG_TIME_STAMP_FLAG			(0x01000000uL)	/* This msg has the time stamp info */

#define XDEBUG_ABORT_FLAG           (0x00800000uL)  /* This message is an abort */

#define XDEBUG_KERNEL_CONTEXT_FLAG  (0x00400000uL)  /* The message is coming in the kernel context; don't use reentrent protection */

/* Group names for XTV and NON-XTV components */
#ifndef XTVSER_CONFIG_PROJECT_DIRECTV
/* Do not remove this comment: START_GROUPS */
#define	XDEBUG_G_PSC	0u			 /* PSC only */
#define XDEBUG_G_XSET	2u			 /* XSETUP */
#define XDEBUG_G_PSCD 3u			 /* PSC - PSCHED */
#define XDEBUG_G_PSCM	XDEBUG_G_PSCD	/* XDEBUG_G_PSCM should not be used any more; replaced by PSCD */
#define XDEBUG_G_PVR	4u			 /* PSC - PVR */
#define XDEBUG_G_PANL	5u			 /* PSC - PANEL */
#define	XDEBUG_G_RCM	6u
#define	XDEBUG_G_MDI	7u			 /* MDX */
#define	XDEBUG_G_OCP	8u			 /* coreporting */
#define	XDEBUG_G_BRIG	9u			 /* EPG Bridge */
#define	XDEBUG_G_XUTL	10u		 /* XUTILS */
#define	XDEBUG_G_XPSH	11u		 /* XPUSH */
#define	XDEBUG_G_EPG	12u		 /* EPG */
#define	XDEBUG_G_BDOM	13u		 /* MLC and ML2 */
#define	XDEBUG_G_CRID	14u
#define	XDEBUG_G_REMB	15u		 /* REMBOOK */
#define	XDEBUG_G_XDB	16u		 /* XDB DBASE */
#define	XDEBUG_G_XOS	17u		 /* XOSGLUE (unused) */
#define	XDEBUG_G_XDEV	18u		 /* XDEVICEMAN */
#define	XDEBUG_G_SERS	19u		 /* SERIES */
#define XDEBUG_G_HIST	21u		 /* REMBOOK - History */
#define	XDEBUG_G_DBG	22u		 /* XDEBUG internal debugging */
#define	XDEBUG_G_SSP	23u
#define	XDEBUG_G_XTVP	24u		 /* XTV Project */
#define XDEBUG_G_XBGT	25u		 /* BGTask */
#define XDEBUG_G_XCLT	26u		 /* XCLIENT */
#define	XDEBUG_G_VER	27u		 /* VERIFIER */
#define	XDEBUG_G_OTV	28u		 /* OpenTV (o_printf) */
#define XDEBUG_G_STB	29u		 /* STB drivers;  (PVR1 - NEC MMAC)  */
#define XDEBUG_G_HARM	30u		 /* Unused for now */
#define	XDEBUG_G_MS	  31u		 /* Media Streamer - currently not in use with harm */
#define XDEBUG_G_SQLITE3 32u
#define	XDEBUG_G_RIPC	33u		 /* XRIPC */

#define XDEBUG_G_PDM	34u
#define XDEBUG_G_PDLM	35u
#define XDEBUG_G_PDB	36u
#define XDEBUG_G_XDAT	37u	 /* XDAT test tool */
#define XDEBUG_G_MSP	38u	 /* MSP External client */
#define XDEBUG_G_XRPC	39u
#define XDEBUG_G_DSIM	40u
#define XDEBUG_G_IMPEXP	41u
#define XDEBUG_G_CTM_FT	42u
#define XDEBUG_G_ASHI	43u /* ASHI VGKey */
#define XDEBUG_G_RCH	44u /* RCH (ASHI) */
#define XDEBUG_G_SVP	45u /* SVP */
#define XDEBUG_G_ST_MGR	46u /* Stream Manager */
/* Do not remove this comment: END_GROUPS */
#else												 /* XTVSER_CONFIG_PROJECT_DIRECTV */

#define	XDEBUG_G_PSC	0			 /* PSC only */
#define XDEBUG_G_CTLG	1			 /* PSC - CATALOG */
#define XDEBUG_G_XSET	2			 /* PSC - MISC, XSETUP */
#define XDEBUG_G_PVR	3			 /* PSC - PVR */
#define XDEBUG_G_PANL	4			 /* PSC - PANEL */
#define	XDEBUG_G_MDI	6			 /* MDX */
#define	XDEBUG_G_OCP	7			 /* coreporting */
#define XDEBUG_G_XDAT	8	 /* XDAT test tool */
#define	XDEBUG_G_XUTL	9			 /* XUTILS */
#define	XDEBUG_G_XPSH	10		 /* XPUSH */
#define	XDEBUG_G_EPG	11		 /* EPG */
#define	XDEBUG_G_CRID	13
#define	XDEBUG_G_XDB	15		 /* XDB DBASE */
#define	XDEBUG_G_XOS	16		 /* XOSGLUE */
#define	XDEBUG_G_XDEV	17		 /* XDEVICEMAN */
#define	XDEBUG_G_SERS	18		 /* SERIES */
#define	XDEBUG_G_XFS	19		 /* XTVFS */
#define	XDEBUG_G_DBG	21		 /* XDEBUG internal debugging */
#define	XDEBUG_G_XSEG	22
#define XDEBUG_G_STB	23		 /* STB drivers;  (PVR1 - NEC MMAC)  */
#define	XDEBUG_G_SUPP	24		 /* SUPPRESS (XPUSHCORE) */
#define XDEBUG_G_HARM	25
#define XDEBUG_G_XBGT	26		 /* BGTask */
#define XDEBUG_G_XCLT	27		 /* XCLIENT */

#define	XDEBUG_G_XRPC	29

#define	XDEBUG_G_RSV0	30		 /* Reserved for LAB/FLD testing */
#define	XDEBUG_G_RSV1	31		 /* Reserved for LAB/FLD testing */

#define XDEBUG_SUB_G_DEFAULT	0	/* Should be used for the basic GROUP mask */

#define XDEBUG_SUB_G_RSV0		30	/* Reserved for LAB/FLD testing */
#define XDEBUG_SUB_G_RSV1		31	/* Reserved for LAB/FLD testing */

/* Components that don't exist in dtv */

#endif											 /* XTVSER_CONFIG_PROJECT_DIRECTV */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/*lint -save -e960 */ /* var_args */
int XDEBUG_Printf(unsigned char group_id, unsigned long level_flags, const char *format, ...);
/*lint -restore */
/* !<
  \Description: Prints a debug message via XDebug
  \Parameters:
      \- group_id - one of the XDEBUG_G_xxx above (from 0 - 31)
      \- level_flags : The message flag(s) (At least an XDEBUG_LEVEL_* + 0 or more XDEBUG_*_FLAG's)
      \- Format : printf compatible format string
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
int XDEBUG_Abort(unsigned char do_abort, const char *text, char *fileName, int lineNum);
/*!<
  \Description: print message text and abort execution
  \Parameters:
      \- do_abort : whether or not to halt the STB 
      \- text : message text
      \- fileName : __FILE__ macro at calling line
      \- lineNum : __LINE__ macro at calling line
  \Returns: does not return (unless Aborts are disabled)
\*===========================================================================*/

#ifdef __cplusplus
}
#endif
#endif /*_XDEBUG_API_H_*/
