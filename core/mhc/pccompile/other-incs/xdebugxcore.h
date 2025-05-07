/*****************************************************************************\
  Copyright (C) 2006  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XDEBUG - debug mesasages library API to Core

  ===========================================================================
  VSS file:    $Workfile:   xdebugxcore.h  $    $Revision:   1.2  $
  VSS last change:    $Author:   cerqueia  $    $Date:   Jan 08 2007 11:52:20  $    $Modtime:   Jan 08 2007 11:51:42  $

\*****************************************************************************/


#ifndef _XDEBUG_X_CORE_H_
#define _XDEBUG_X_CORE_H_


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/* Destinations to control debug output (bitmask) */
#define XDEBUG_DESTINATION_NULL      (0x00000000uL)
#define XDEBUG_DESTINATION_HDD       (0x00000001uL)
#define XDEBUG_DESTINATION_SERIAL    (0x00000002uL)
#define XDEBUG_DESTINATION_PRINTF    (0x00000004uL)
#define XDEBUG_DESTINATION_RAM       (0x00000008uL)


/* Sub-modules in XTV Services to enable/disable debug output (bitmask) */
#define XDEBUG_GROUP_PSC             (0x00000001uL)
#define XDEBUG_GROUP_UNUSED_BIT1     (0x00000002uL)
#define XDEBUG_GROUP_UNUSED_BIT2     (0x00000004uL)
#define XDEBUG_GROUP_UNUSED_BIT3     (0x00000008uL)
#define XDEBUG_GROUP_PANEL           (0x00000010uL)
#define XDEBUG_GROUP_UNUSED_BIT5     (0x00000020uL)
#define XDEBUG_GROUP_METADATA        (0x00000040uL)
#define XDEBUG_GROUP_UNUSED_BIT7     (0x00000080uL)
#define XDEBUG_GROUP_UNUSED_BIT8     (0x00000100uL)
#define XDEBUG_GROUP_XUTILS          (0x00000200uL)
#define XDEBUG_GROUP_XPUSH           (0x00000400uL)
#define XDEBUG_GROUP_UNUSED_BIT11    (0x00000800uL)
#define XDEBUG_GROUP_UNUSED_BIT12    (0x00001000uL)
#define XDEBUG_GROUP_UNUSED_BIT13    (0x00002000uL)
#define XDEBUG_GROUP_UNUSED_BIT14    (0x00004000uL)
#define XDEBUG_GROUP_XDB             (0x00008000uL)
#define XDEBUG_GROUP_XOSGLUE         (0x00010000uL)
#define XDEBUG_GROUP_DEVICEMAN       (0x00020000uL)
#define XDEBUG_GROUP_UNUSED_BIT18    (0x00040000uL)
#define XDEBUG_GROUP_XTVFS           (0x00080000uL)
#define XDEBUG_GROUP_UNUSED_BIT20    (0x00100000uL)
#define XDEBUG_GROUP_UNUSED_BIT21    (0x00200000uL)
#define XDEBUG_GROUP_XSEG            (0x00400000uL)
#define XDEBUG_GROUP_UNUSED_BIT23    (0x00800000uL)
#define XDEBUG_GROUP_SUPPRESS        (0x01000000uL)
#define XDEBUG_GROUP_UNUSED_BIT25    (0x02000000uL)
#define XDEBUG_GROUP_UNUSED_BIT26    (0x04000000uL)
#define XDEBUG_GROUP_UNUSED_BIT27    (0x08000000uL)
#define XDEBUG_GROUP_UNUSED_BIT28    (0x10000000uL)
#define XDEBUG_GROUP_UNUSED_BIT29    (0x20000000uL)
#define XDEBUG_GROUP_UNUSED_BIT30    (0x40000000uL)
#define XDEBUG_GROUP_UNUSED_BIT31    (0x80000000uL)

/* Info regarding size and number of debug logs supported in HDD (circular buffer) */
#define XDEBUG_MAX_HDD_LOGS                     (42u)
#define XDEBUG_HDD_LOGS_CIRC_BUFFER_GAP         (2u)
#define XDEBUG_ONE_MEGA_BYTE                    (1048576uL)
#define XDEBUG_HDD_LOG_SIZE                     (XDEBUG_ONE_MEGA_BYTE  * 50u) /* 50 Megabytes */
#define XDEBUG_MAX_SIZE_OF_HDD_DEBUG            ((XDEBUG_MAX_HDD_LOGS - XDEBUG_HDD_LOGS_CIRC_BUFFER_GAP) * XDEBUG_HDD_LOG_SIZE)

/* Max size for message given to XDebug to be stored in HDD log */
#define XDEBUG_HDD_MAX_MSG_LENGTH               (255u)

typedef XSTATUS (*Xdebug_callback)(XULONG msg_len, XCHAR* msg);


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
extern void XMW_set_callback(Xdebug_callback callback);
/*!<
  \Description: Configures callback for Core to store debug in HDD.
  \Called_By XDebug
  \Parameters
     \in Xdebug_callback  callback
  \Returns
		- void 
*//*===========================================================================*/


/*===========================================================================*/
extern XSTATUS XDEBUG_cleanup(void);
/*!<
  \Description: Deletes all logs in HDD.
  \Called_By Core
  \Parameters: none
  \Returns
		- #XSTATUS_OK             Upon successful completion.
        - Other #XSTATUS value if an error occurred.
*//*===========================================================================*/


/*===========================================================================*/
extern XULONG XDEBUG_get_first(void);
/*!<
  \Description: Gets index of oldest HDD log (circular system of 22 logs).
  \Called_By Core
  \Parameters: none
  \Returns
		- int: log index (values from 0 to 21)
*//*===========================================================================*/


/*===========================================================================*/
extern XULONG XDEBUG_get_current(void); 
/*!<
  \Description: Gets index of current HDD log (circular system of 22 logs).
  \Called_By Core
  \Parameters: none
  \Returns
		- int: log index (values from 0 to 21)
*//*===========================================================================*/


/*===========================================================================*/
extern XSTATUS XDEBUG_OpenDebugLog(XULONG log, XI64 *debug_log_size);
/*!<
  \Description: Opens log in HDD for reading.
  \Called_By Core
  \Parameters
     \int log 				log index
     \out debug_log_size 	log size (64 bits), see XTVFS
  \Returns
		- #XSTATUS_OK             Upon successful completion.
        - Other #XSTATUS value if an error occurred.
*//*===========================================================================*/


/*===========================================================================*/
extern XSTATUS XDEBUG_ReadDebugLog(XULONG log, XCHAR *debug_string_buffer, XULONG buffer_size, XULONG *bytes_read);
/*!<
  \Description: Reads from HDD log.
  \Called_By Core
  \Parameters
     \int log 					log index
     \int debug_string_buffer 	pointer to buffer to store data
     \int buffer_size 			max size to be read
     \out bytes_read 			number of bytes stored in the buffer
  \Returns
		- #XSTATUS_OK             Upon successful completion.
        - Other #XSTATUS value if an error occurred.
*//*===========================================================================*/


/*===========================================================================*/
extern XSTATUS XDEBUG_SeekDebugLog(XULONG log, XFS_SEEK_MODE seek_mode, XI64 offset, XI64 *new_offset);
/*!<
  \Description: Seeks withing HDD log.
  \Called_By Core
  \Parameters
     \int log					log index
     \int seek_mode				seek mode (see XTVFS)
     \int offset				requested offset (64 bits)
     \out new_offset			real offset after seek (64 bits)
  \Returns
		- #XSTATUS_OK             Upon successful completion.
        - Other #XSTATUS value if an error occurred.
*//*===========================================================================*/


/*===========================================================================*/
extern XSTATUS XDEBUG_CloseDebugLog(XULONG log); 
/*!<
  \Description: Closes debug log in HDD.
  \Called_By Core
  \Parameters
     \int log					log index
  \Returns
		- #XSTATUS_OK             Upon successful completion.
        - Other #XSTATUS value if an error occurred.
*//*===========================================================================*/


/*===========================================================================*/
extern XULONG XDEBUG_read_dest(void);
/*!<
  \Description: Reads debug output destination.
  \Called_By Core
  \Parameters: none
  \Returns:
		- dest	   bitmask with enabled destinations (XDEBUG_DESTINATION_xxx)
*//*===========================================================================*/


/*===========================================================================*/
extern void XDEBUG_write_dest(XULONG dest);
/*!<
  \Description: Sets destination debug output destination.
  \Called_By Core
  \Parameters
     \in dest		bitmask with enabled destinations (XDEBUG_DESTINATION_xxx)
  \Returns: none
*//*===========================================================================*/


/*===========================================================================*/
extern XSTATUS XDEBUG_write_ctlg_freq(XULONG catalog_freq);
/*!<
  \Description: Configures PSC catalog debug output frequency in XDebug.
  \Called_By Core
  \Parameters
     \int catalog_freq	PSC Catalog debug output frequency in seconds
  \Returns
		- #XSTATUS_OK             Upon successful completion.
        - Other #XSTATUS value if an error occurred.
*//*===========================================================================*/


/*===========================================================================*/
extern XULONG XDEBUG_read_ctlg_freq(void);
/*!<
  \Description: Gets PSC catalog debug output frequency.
  \Called_By Core
  \Parameters: none
  \Returns
		- int 	debug output frequency in seconds
*//*===========================================================================*/


/*===========================================================================*/
extern XUCHAR XDEBUG_read_level(void);
/*!<
  \Description: Reads debug severity level for XTV Services (all subcomponents).
  \Called_By Core
  \Parameters: none
  \Returns
  		- int	severity level (see LQQ350)
  - #XSTATUS_OK             Upon successful completion.
        - Other #XSTATUS value if an error occurred.
*//*===========================================================================*/


/*===========================================================================*/
extern void XDEBUG_write_level(XUCHAR level);
/*!<
  \Description: Sets debug severity level for XTV Services (all subcomponents).
  \Called_By Core
  \Parameters
     \int level	severity level (see LQQ350)
  \Returns: none
*//*===========================================================================*/

extern void XDEBUG_write_group_level(XULONG group_id, XUCHAR level);
/*!<
  \Description: Sets debug severity level for XTV Services per component
  \Called_By Core
  \Parameters
	 \XULONG group_id Group to write
     \int level	severity level (see LQQ350)
  \Returns: none
*//*===========================================================================*/

extern void XDEBUG_write_group_active(XULONG group_id, XBOOL active);
/*!<
  \Description: Set individual XTV component debug to active or non active
  \Called_By Core
  \Parameters
	 \XULONG group_id Group to write
     \int active - XTRUE or XFALSE
  \Returns: none
*//*===========================================================================*/

extern void XDEBUG_read_group_level(XULONG group_id, XUCHAR *level);
/*!<
  \Description: Get individual XTV component debug level
  \Called_By Core
  \Parameters
	 \XULONG group_id Group to read
     \XUCHAR *level severity level (see LQQ350)
  \Returns: none
*//*===========================================================================*/

extern void XDEBUG_read_group_active(XULONG group_id, XBOOL *active);
/*!<
  \Description: Get whether individual XTV component is active or not
  \Called_By Core
  \Parameters
	 \XULONG group_id Group to read
     \int active - XTRUE or XFALSE
  \Returns: none
*//*===========================================================================*/

/*===========================================================================*/
extern XULONG XDEBUG_read_groups_enabling(void);
/*!<
  \Description: Gets bitmask with status of debug in different XTV Services modules (0: enabled, 1: disabled)
  \Called_By Core
  \Parameters: none
  \Returns
  		- long	bitmask (XDEBUG_GROUP_xxx)
*//*===========================================================================*/


/*===========================================================================*/
extern void XDEBUG_write_groups_enabling(XULONG enabling);
/*!<
  \Description: Sets bitmask with status of debug in different XTV Services modules (0: enabled, 1: disabled).
  \Called_By Core
  \Parameters
  	 \int enabling	bitmask (XDEBUG_GROUP_xxx)
  \Returns: none
*//*===========================================================================*/

/*===========================================================================*/
extern void XTVServicesMWDebugInit(void);
/*!<
  \Description: Calls XDEBUG_Init
  \Called_By Core
  \Parameters
  \Returns: none
*//*===========================================================================*/

/*===========================================================================*/
extern XSTATUS XDEBUG_GetLogLine(XULONG log, char * line) ;
/*!<
  \Description: Gets a single log message from disk
  \Called_By Core
  \Parameters
  	 \XULONG log log file index
	 \char * line buffer to read into. Must point to a buffer that has at least XDEBUG_HDD_MAX_MSG_LENGTH bytes
  \Returns: none
*//*===========================================================================*/


#endif /*_XDEBUG_X_CORE_H_*/

