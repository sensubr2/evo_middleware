/*===========================================================================*/
/** @mainpage  meta_def.h -- Meta Manager basic definitions
 *
 * This file contains definitions that are required by all files in the Meta
 * Manager, and by all files that include calls to functions in the Meta Manager.
 * 
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 * @author Eric Goldstein
 *
 * @date 12/27/04
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/

#ifndef _INC_META_DEF
#define _INC_META_DEF

/** @brief Define identification string for the Hello message */
#define _INC_META_DEF_HELLO	"$Workfile: Meta_def.h $"

#include "xtvtypes.h"	/* Use standard XTV types. */


/******************** TYPE DEFINITIONS ****************************************/

/** @brief Define types that are used in external APIs.
*/
typedef	XULONG			META_CONTEXT;		/*!< @brief META_CONTEXT define a Context Handle		*/
typedef	XI64			META_TIME;			/*!< @brief META_TIME define a time, in milliseconds	*/
typedef	XI64			META_PACKET_NUM;	/*!< @brief META_PACKET_NUM define a Packet Number		*/
typedef	XI64			META_FILE_OFF;		/*!< @brief META_FILE_OFF define an offset within file	*/
typedef XI64			META_PTS;			/*!< @brief META_PTS defines a PTS (Presentation Time Stamp) value */


/** @defgroup enums Enumerations 
 *
 * @{
 */

/** @brief The available entry types. Type is a bit mask.
*/
enum
{
	META_ENTRY_TYPE_UNDEFINED	= 0,    /*!< @brief undefined type, shouldn't be used	*/	
    META_ENTRY_TYPE_TIME        = 1,    /*!< @brief time-based (periodic) generation	*/
	META_ENTRY_TYPE_IFRAME		= 2,	/*!< @brief start of I-frame (GOP)				*/
	META_ENTRY_TYPE_APOINT		= 4,	/*!< @brief access point in the stream, 
										     identified by random access indicator
											 in MPEG4									*/
	META_ENTRY_TYPE_PFRAME		= 8,	/*!< @brief start of P-frame					*/
	META_ENTRY_TYPE_PTS			= 16	/*!< @brief valid PTS value						*/
};

typedef unsigned int META_ENTRY_TYPE;

/** @brief The condition types of entry queries.
*/
typedef enum _META_CONDITION_TYPE
{
	META_CONDITION_UNDEFINED		= 0,    /*!< @brief undefined type, shouldn't be used	*/	
	META_CONDITION_ADVISE_SCAN_MODE 		/*!< @brief Scan mode, used when advice range
														is used								*/
} META_CONDITION_TYPE;

/** @brief The playback range mode.
*/
typedef enum _META_PLAYBACK_RANGE_MODE
{
	META_PLAYBACK_RANGE_MODE_INVALID   = 0, /* @brief undefined type, shouldn't be used */	
	META_PLAYBACK_RANGE_MODE_NORMAL,		/* @brief Normal mode */
	META_PLAYBACK_RANGE_MODE_ADVISE			/* @brief Advise mode */
} META_PLAYBACK_RANGE_MODE;

/** @brief The levels of debug messages that should be printed by the component.
  A message's level can be set to 0 at run time, to suppress printing.
 */
typedef enum _META_MESSAGE_LEVEL
{
	META_MESSAGE_ALL = 1,	/* @brief All debug is printed					*/
	META_MESSAGE_DEBUG,		/* @brief Normal debug is printed				*/
	META_MESSAGE_WARN,
	META_MESSAGE_ERROR,		/* @brief Only errors are printed				*/
	META_MESSAGE_FATAL,
	META_MESSAGE_REQUIRED,	/* @brief Only required information is printed	*/
	META_MESSAGE_NONE		/* @brief No debug is printed					*/
} META_MESSAGE_LEVEL;

/** @brief The errors reported asynchronously by the Metadata.
 */
typedef enum _META_ERROR_TYPE
{
	META_ERROR_CONTEXT_FAILURE
} META_ERROR_TYPE;

/** @brief A list of reasons for the MDI to call fnRecordErrorNotify during the
	       recording.
           One of the following will be returned by a call to MetaGetLastError.
*/
typedef enum _META_ERROR_REASON
{
	META_ERROR_REASON_NO_ERROR = 0,						/*!< @brief no error during the recording	*/
	META_ERROR_REASON_LOW_LEVEL_DRIVER_FATAL_FAILURE,	/*!< @brief Unrecoverable device error		*/
	META_ERROR_REASON_LOW_LEVEL_DRIVER_FAILURE,			/*!< @brief Recoverable device error		*/
	META_ERROR_REASON_FATAL_INTERNAL_FAILURE,			/*!< @brief Unrecoverable MDI error			*/
	META_ERROR_REASON_INTERNAL_FAILURE					/*!< @brief Recoverable MDI error			*/
} META_ERROR_REASON;

/** @brief Return statuses for the MDI.
 */
typedef int					META_STATUS;
 
enum 
{
	META_SUCCESS = 0,					/*!< @brief success								*/
	META_FAILURE,						/*!< @brief general failure						*/
	META_FAIL_INTERNAL,					/*!< @brief general internal Metadata error		*/
	META_NOT_READY,						/*!< @brief Metadata not ready -- wait			*/
	META_FAIL_FILE_SYSTEM,				/*!< @brief general file system error			*/
	META_FAIL_NO_AVAIL_CONTEXT,			/*!< @brief no more available context handles	*/
	META_FAIL_INVALID_CONTEXT,			/*!< @brief invalid context handle parameter	*/
	META_FAIL_RTOS,						/*!< @brief Real Time Services error			*/
	META_WARN_BEFORE_BEGIN,				/*!< @brief A warning that the position is 
													before first index					*/
	META_WARN_AFTER_END,				/*!< @brief A warning that the position is 
													after last index					*/
	META_FAIL_INDEX_ENTRY_NOT_FOUND,	/*!< @brief no index entry was found			*/
	META_FAIL_NO_CLIENT_SUPPORT,		/*!< @brief operation not supported on client 
													playback							*/
	META_FAIL_WRONG_RANGE_MODE,			/*!< @brief operation invalid with current 
													range mode							*/
	META_FAIL_RASP_HIGH_LEVEL,			/*!< @brief RASP High returned error status 
													that couldn't be classified to any
													of the below						*/
	META_FAIL_FATAL_CANNOT_OPEN_DEVICE, /*!< @brief a hardware device open failure		*/
	META_FAIL_FATAL_CANNOT_CLOSE_DEVICE,/*!< @brief a hardware device close failure		*/
	META_FAIL_FATAL_DEVICE_IO_ERROR,	/*!< @brief hardware device I/O error			*/
	META_FAIL_RASP_STOP_ERROR,			/*!< @brief Generic error during stopping 
													a recording							*/
	META_FAIL_FATAL_DEVICE_FAILURE,		/*!< @brief other fatal hardware device error	*/
	META_RASP_OVERFLOW,					/*!< @brief RASP overflow detected				*/
	META_ASYNCHRONOUS,					/*!< @brief The notification will be received 
													asynchronously						*/
	META_IN_USE,						/*!< @brief General status that indicates that 
													the resource/action is alreay 
													used/performed						*/
/* These error codes are used only when network is enabled */
#ifdef XTVSER_FEATURE_SAM
	META_FAIL_IP_ACCESS_DENIED,
	META_FAIL_IP_MAX_SESSION_REACHED,
	META_FAIL_IP_SERVER_ERROR,
	META_FAIL_IP_NETWORK_DOWN,
	META_FAIL_IP_REQUEST_TIMEOUT,
	META_FAIL_IP_CONNECTION_ERROR
#endif	
	/* Add more return codes above this line, as needed. */
};

/** @} 
    * End of group belonging
    */

/** @defgroup structs Structs 
 *
 * @{
 */
 
/** @brief An entry in the stream.
 */
typedef struct _META_ENTRY
{
	META_PACKET_NUM		packetNum;      /*!< @brief The packet number associated with the entry	*/ 
	META_TIME			time;			/*!< @brief The time, in milliseconds, associated with
													the entry									*/
	XULONG				frameLength;	/*!< @brief The length of the frame in packets if the
													type is a frame, 0 otherwise				*/
	META_ENTRY_TYPE   	type;			/*!< @brief The entry's type							*/
	XUSHORT             reserved;		/*!< @brief reserved for future use						*/
	META_PTS			pts;			/*!< @brief The pts value								*/
} META_ENTRY;


/** @brief Scan mode condition.
 */
typedef struct _META_CONDITION_SCAN_MODE
{
	META_PACKET_NUM			basePacketNumber;	/*!< @brief The packet number of the last packet 
															intended to be played before jumping
															to the new position					*/
	unsigned int			minEntryCount;		/*!< @brief The minimum number of entries to
															return								*/
} META_CONDITION_SCAN_MODE;

/** @brief All conditions.
 */
typedef	union _CONDITION_PARAMS
{
	META_CONDITION_SCAN_MODE	scanMode;	/*!< @brief The scan mode condition */
}CONDITION_PARAMS;

/** @brief The condition of entry queries.
 */
typedef struct _META_CONDITION
{
	META_CONDITION_TYPE	   conditionType;		/*!< @brief The condition type		*/
	CONDITION_PARAMS       conditionParams;		/*!< @brief The condition itself	*/
}META_CONDITION;

typedef struct _ASSIGNMENT_DATA
{
	const char		*dataBuffer; 
	unsigned int	dataLength; /* length of data */
	META_PACKET_NUM	dataPacketNumber; /* packet number when assigned */
} ASSIGNMENT_DATA;

/** @} 
    * End of group belonging
    */

/** @brief A generic type for a File Directory, which will be passed to the
	Metadata for use in locating its files. A given platform may use a
	variable/structure of up to XULONG size, or a pointer to a larger
	structure, which could be cast to META_FILE_DIR when passed as an argument.
 */
typedef	XULONG				META_FILE_DIR;


/** @brief A generic type for a content encryption type, which will be passed to the
	Metadata for knowing the encryption type of the content,whether CA or DRM 
	during playback
 */
typedef enum _META_CONTENT_ENCRYPTION_TYPE
{
	META_CONTENT_ENCRYPTION_TYPE_INVALID = 0,			
	META_CONTENT_ENCRYPTION_TYPE_CA,	
	META_CONTENT_ENCRYPTION_TYPE_DRM,
	META_CONTENT_ENCRYPTION_TYPE_LAST
} META_CONTENT_ENCRYPTION_TYPE;




/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief  XTV Services (Metadata) initialization
 *
 *  This function is called to start up XTV Services (Metadata).
 *	
 *	  
 *	@param[in] messageLevel	The level of debug, this parameter has no effect
 *							if XDEBUG is used
 *	  
 *	@return META_STATUS
 */
/*===========================================================================*/	
META_STATUS MetaInit	(META_MESSAGE_LEVEL		messageLevel);
	

/** @} 
    * End of group belonging
    */

#endif  /* _INC_META_DEF */
