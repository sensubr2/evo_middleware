/*===========================================================================*/
/** @mainpage  meta_utl.h -- Meta Manager utility definitions
 *
 * This file contains all definitions required for access to the Meta Manager
 * utilities, plus other definitions that are required by all files in the Meta
 * Manager.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 * 
 * @author Eric Goldstein
 *
 * @date 6-06-04
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/

#ifndef META_UTL_H
#define META_UTL_H


/** @brief META_MAX_URL Define the maximum size (in bytes) of URL strings
*/
#define META_MAX_URL			200

#ifdef META_SUPPORT_FAST_DEBUG_TRACE
#define T_DBG(X) LOG_DBG_1(X)
#define LOG_DBG_1(X) LogDataToRAM  X
extern void LogDataToRAM(unsigned long  int filter,unsigned long  int parameter_def, const unsigned long  int key_identifier,  ... );
#endif

/*
  Define the debug format messages for the MDI.
  The macro FILE_NAME must be defined in each source file

  At most 8 parameters can be passed because of a limitation in XDEBUG.
*/
#ifndef META_NON_DEBUG
#define META_PRINT_0(level, text) MetaUtlPrintf(level, "MDI: f=%s l=%d:" text, FILE_NAME, __LINE__)
#define META_PRINT_1(level, text, p1) MetaUtlPrintf(level, "MDI: f=%s l=%d:" text, FILE_NAME, __LINE__, p1)
#define META_PRINT_2(level, text, p1, p2) MetaUtlPrintf(level, "MDI: f=%s l=%d:" text, FILE_NAME, __LINE__, p1, p2)
#define META_PRINT_3(level, text, p1, p2, p3) MetaUtlPrintf(level, "MDI: f=%s l=%d:" text, FILE_NAME, __LINE__, p1, p2, p3)
#define META_PRINT_4(level, text, p1, p2, p3, p4) MetaUtlPrintf(level, "MDI: f=%s l=%d:" text, FILE_NAME, __LINE__, p1, p2, p3, p4)
#define META_PRINT_5(level, text, p1, p2, p3, p4, p5) MetaUtlPrintf(level, "MDI: f=%s l=%d:" text, FILE_NAME, __LINE__, p1, p2, p3, p4, p5)
#define META_PRINT_6(level, text, p1, p2, p3, p4, p5, p6) MetaUtlPrintf(level, "MDI: f=%s l=%d:" text, FILE_NAME, __LINE__, p1, p2, p3, p4, p5, p6)
#define META_PRINT_7(level, text, p1, p2, p3, p4, p5, p6, p7) MetaUtlPrintf(level, "MDI: f=%s l=%d:" text, FILE_NAME, __LINE__, p1, p2, p3, p4, p5, p6, p7)
#define META_PRINT_8(level, text, p1, p2, p3, p4, p5, p6, p7, p8) MetaUtlPrintf(level, "MDI: f=%s l=%d:" text, FILE_NAME, __LINE__, p1, p2, p3, p4, p5, p6, p7, p8)
#else
#define META_PRINT_0(level, text) 
#define META_PRINT_1(level, text, p1) 
#define META_PRINT_2(level, text, p1, p2) 
#define META_PRINT_3(level, text, p1, p2, p3) 
#define META_PRINT_4(level, text, p1, p2, p3, p4) 
#define META_PRINT_5(level, text, p1, p2, p3, p4, p5) 
#define META_PRINT_6(level, text, p1, p2, p3, p4, p5, p6) 
#define META_PRINT_7(level, text, p1, p2, p3, p4, p5, p6, p7) 
#define META_PRINT_8(level, text, p1, p2, p3, p4, p5, p6, p7, p8) 
#endif /* META_NON_DEBUG */

/*
  Define the debug format messages in the MDI for the RASP high.
  The file and line are received from the RASP high and thus there is no need
  to add them again.
  The macro FILE_NAME must be defined in each source file
*/
#ifndef META_NON_DEBUG
#define META_RASP_PRINT_0(level, text) MetaUtlPrintf(level, "RHI: " text)
#define META_RASP_PRINT_1(level, text, p1) MetaUtlPrintf(level, "RHI: " text, p1)
#define META_RASP_PRINT_2(level, text, p1, p2) MetaUtlPrintf(level, "RHI: " text, p1, p2)
#define META_RASP_PRINT_3(level, text, p1, p2, p3) MetaUtlPrintf(level, "RHI: " text, p1, p2, p3)
#define META_RASP_PRINT_4(level, text, p1, p2, p3, p4) MetaUtlPrintf(level, "RHI: " text, p1, p2, p3, p4)
#define META_RASP_PRINT_5(level, text, p1, p2, p3, p4, p5) MetaUtlPrintf(level, "RHI: " text, p1, p2, p3, p4, p5)
#define META_RASP_PRINT_6(level, text, p1, p2, p3, p4, p5, p6) MetaUtlPrintf(level, "RHI: " text, p1, p2, p3, p4, p5, p6)
#define META_RASP_PRINT_7(level, text, p1, p2, p3, p4, p5, p6, p7) MetaUtlPrintf(level, "RHI: " text, p1, p2, p3, p4, p5, p6, p7)
#define META_RASP_PRINT_8(level, text, p1, p2, p3, p4, p5, p6, p7, p8) MetaUtlPrintf(level, "RHI: " text, p1, p2, p3, p4, p5, p6, p7, p8)
#define META_RASP_PRINT_9(level, text, p1, p2, p3, p4, p5, p6, p7, p8, p9) MetaUtlPrintf(level, "RHI: " text, p1, p2, p3, p4, p5, p6, p7, p8, p9)
#else
#define META_RASP_PRINT_0(level, text) 
#define META_RASP_PRINT_1(level, text, p1) 
#define META_RASP_PRINT_2(level, text, p1, p2) 
#define META_RASP_PRINT_3(level, text, p1, p2, p3) 
#define META_RASP_PRINT_4(level, text, p1, p2, p3, p4) 
#define META_RASP_PRINT_5(level, text, p1, p2, p3, p4, p5) 
#define META_RASP_PRINT_6(level, text, p1, p2, p3, p4, p5, p6) 
#define META_RASP_PRINT_7(level, text, p1, p2, p3, p4, p5, p6, p7) 
#define META_RASP_PRINT_8(level, text, p1, p2, p3, p4, p5, p6, p7, p8) 
#define META_RASP_PRINT_9(level, text, p1, p2, p3, p4, p5, p6, p7, p8, p9) 
#endif /* META_NON_DEBUG */

#ifndef META_NON_DEBUG
#define META_PRINT_TO_SERIAL_AND_DISK_0(level, text) MetaUtlPrintToSerialAndDisk(level, "MDI: f=%s l=%d:" text, FILE_NAME, __LINE__)
#define META_PRINT_TO_SERIAL_AND_DISK_1(level, text, p1) MetaUtlPrintToSerialAndDisk(level, "MDI: f=%s l=%d:" text, FILE_NAME, __LINE__, p1)
#define META_PRINT_TO_SERIAL_AND_DISK_2(level, text, p1, p2) MetaUtlPrintToSerialAndDisk(level, "MDI: f=%s l=%d:" text, FILE_NAME, __LINE__, p1, p2)
#define META_PRINT_TO_SERIAL_AND_DISK_3(level, text, p1, p2, p3) MetaUtlPrintToSerialAndDisk(level, "MDI: f=%s l=%d:" text, FILE_NAME, __LINE__, p1, p2, p3)
#else
#define META_PRINT_TO_SERIAL_AND_DISK_0(level, text) 
#define META_PRINT_TO_SERIAL_AND_DISK_1(level, text, p1) 
#define META_PRINT_TO_SERIAL_AND_DISK_2(level, text, p1, p2) 
#define META_PRINT_TO_SERIAL_AND_DISK_3(level, text, p1, p2, p3) 
#endif

/** @brief the flush period for the automatic buffers' flushes in milliseconds
*/
#define META_FLUSH_PERIOD		15000

/*
	Define casting to void, this casting will be used when function gets unused 
	parameter. Calling this function will silence the compiler form warning
	about unused parameter.
*/
#define UNUSED_ARGUMENT(x) (void)x

/******************** TYPE DEFINITIONS ****************************************/

/** @brief Define types used by the Porting Layer, but which aren't defined in porting.h.
 */
typedef void			   *META_OS_SEMAPHORE;
typedef unsigned long		META_OS_PROCESS_HANDLE;

/** @brief define types that are used throughout the Metadata, but need not be exported
  to functions outside it.
 */
typedef	XULONG				META_BUFFER_OFF;	/*!< @brief offset within buffer	*/

typedef	XUSHORT				META_PID;			/*!< @brief MPEG-2 stream PID		*/
#define META_INVALID_PID	0xffff				/*!< @brief invalid PID value		*/

#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
#define DISK_SECTOR_UNIT		4096
#else
#define DISK_SECTOR_UNIT		512
#endif

#define META_MAX_SCR_STREAMS		16

/** @brief Many "handles" are used by the Meta Manager.  For all of them, define
*	1)	an invalid or undefined handle; and
*	2)	the base handle value, for use in converting between handles and array
*		indices.
*/
#define META_NULL_HANDLE	0
#define META_BASE_HANDLE	(META_NULL_HANDLE + 1)

/** @brief The range of the master context handles is 
*  META_BASE_HANDLE ... META_PLAY_BASE_HANDLE - 1.
*  The range of the play context handles is META_PLAY_BASE_HANDLE ... 0xffffffff
*/
#define META_PLAY_BASE_HANDLE		0x80000000

/** @brief returns TRUE if the given context is a master context
 */
#define META_IS_MASTER_HANDLE(contextHandle) \
	((contextHandle >= META_BASE_HANDLE) && !(META_PLAY_BASE_HANDLE & contextHandle))

/** @brief returns TRUE if the given context is a play context
 */
#define META_IS_PLAY_HANDLE(contextHandle) 	(META_PLAY_BASE_HANDLE & contextHandle)

/** @brief ensures that the given context handle is a master context, i.e. in the range
*  META_BASE_HANDLE ... META_PLAY_BASE_HANDLE - 1.
*  The do ... while(0) is for enabling the usage of the semicolon when calling 
*  the macro
*/
#define META_ENSURE_MASTER(contextHandle) \
do \
{ \
	if(!META_IS_MASTER_HANDLE(contextHandle)) \
	{   \
		META_PRINT_1 (META_MESSAGE_ERROR,  \
			  "META_ENSURE_MASTER con %#x: expected Master Handle given Play Handle", \
			   contextHandle); \
		return(META_FAIL_INVALID_CONTEXT); \
	}\
} while(0)
	
/** @brief ensures that the given context handle is a play context, i.e. in the range
*  META_PLAY_BASE_HANDLE ... 0xffffffff.
*  The do ... while(0) is for enabling the usage of the semicolon when calling 
*  the macro
*/
#define META_ENSURE_PLAY(contextHandle)	\
do \
{ \
	if(!META_IS_PLAY_HANDLE(contextHandle)) \
	{   \
		META_PRINT_1 (META_MESSAGE_ERROR,  \
			  "META_ENSURE_PLAY con %#x: expected Play Handle given Master Handle", \
			   contextHandle); \
		return(META_FAIL_INVALID_CONTEXT); \
	}\
} while(0)

/** @brief returns TRUE if the given META_ACTION_TYPE use files,  
	(in BDL we don't create MDI files).
*/

#define META_ARE_FILES_USED_IN_REC(actionType) \
		(actionType != META_ACTION_TYPE_BDL)

/** @defgroup enums Enumerations 
 *
 * @{
 */

/** @brief define Context modes as a bit mask, since a Context may be active in more than
*  one of these modes at a time.
*/
enum
{
	META_NULL_MODE		= 0,	/*!< @brief Context not active in any mode */
	META_RECORD_MODE	= 1,	/*!< @brief */
	META_PLAY_MODE		= 2,	/*!< @brief */
	META_LIVE_MODE		= 4		/*!< @brief */
};

typedef unsigned int META_CONTEXT_MODES;

/** @brief define action type to distinguish between those types in functions
*   that have different implementation for different action types.
*/
typedef enum _META_ACTION_TYPE
{
	META_ACTION_TYPE_UNDEF 		= 0,		/*!< @brief undefined action type */
	META_ACTION_TYPE_RECORD		= 1,		/*!< @brief record action type		*/
	META_ACTION_TYPE_PLAYBACK	= 2,		/*!< @brief playback action type		*/
	META_ACTION_TYPE_PDL		= 4,		/*!< @brief progressive download action type */
	META_ACTION_TYPE_BDL        = 8,        /*!< @brief broadcast download action type */
	META_ACTION_TYPE_TRANCODING	= 16,		/*!< @brief transcoding record action type */
	META_ACTION_TYPE_LAST					/*!< @brief Last value*/
} META_ACTION_TYPE;

/** @} 
    * End of group belonging
    */

/** @brief define a type that is a given Context's offset with an array of
*  META_MAX_CONTEXTS elements.  Such an offset may be used with the Meta Manager.
*/
typedef	XUCHAR				META_CONTEXT_OFF;

/** @brief define a buffer for MetaUtlXi64ToHex to store an ASCII hex string.  Its length
*  must be consistent with the format string in the function.
*/
#define META_HEX64_LENGTH 20
typedef char				META_HEX64[META_HEX64_LENGTH];

/** @brief define a buffer for a (null-terminated) url
 */
typedef char		META_URL[META_MAX_URL];

/** @brief define a buffer for the (null-terminated) peer address on the network.
 */
typedef char		META_NET_PEER_ADDRESS[META_MAX_URL];

/** @brief define a buffer for the (null-terminated) network activity.
 */
typedef char		META_NET_ACTIVITY[META_MAX_URL];

 /*!< @addtogroup enums Enumerations
   *  @{
   */

/** @brief Define the different files that will be opened for Metadata Variables, and
  also the ones that will have buffers for windowing into them.
 */
typedef enum _META_CONTEXT_FILE
{
	META_INDEX_FILE,					/*!< @brief  */
	META_VALUES_FILE,					/*!< @brief  */
	META_ASSIGNMENTS_FILE,				/*!< @brief  */
	META_DESC_FILE,						/*!< @brief  */
	META_VALUES2_FILE,					/*!< @brief  */
	META_ASSIGNMENTS2_FILE,				/*!< @brief  */
	META_DESC2_FILE,					/*!< @brief  */
	META_DESC3_FILE,					/*!< @brief  */
	META_NUM_CONTEXT_BUFFERS			/*!< @brief  */
} META_CONTEXT_FILE;

typedef enum _META_PLAYBACK_TYPE
{
	META_PLAYBACK_INVALID = 0,			/*!< @brief  */
	META_PLAYBACK_STANDALONE,			/*!< @brief  */
	META_PLAYBACK_SERVER,				/*!< @brief  */
	META_PLAYBACK_CLIENT				/*!< @brief  */
} META_PLAYBACK_TYPE;

/*! @} */

/** @brief Define a macro to map a buffer type to its primary or secondary file number.
*	buffer	- a META_CONTEXT_FILE value < META_NUM_CONTEXT_BUFFERS
*	primary	- True for primary file, False for secondary
*  Also define a macro for the maximum number of files per Context.
*/
#define META_BUFFER_FILE_NUM(buffer,primary)	((buffer) * 2 + !(primary))
#define META_NUM_CONTEXT_FILES					(META_NUM_CONTEXT_BUFFERS * 2)

/** @defgroup structs Structs
 *
 * @{
 */

/** @brief define a field in a structure: a handle (identifier) for the field, along with
*  its size and byte offset within the structure.  This is used for converting a
*  structure to and from MSB format by the functions declared below.
*/
typedef struct _STRUCT_FIELD_DESC
{
	XUCHAR					fieldHandle;	/*!< @brief identifies field in structure */
	XUCHAR					fieldLength;	/*!< @briefnumber of bytes in field */
	XUSHORT					fieldOffset;	/*!< @brief -> field within structure */
} STRUCT_FIELD_DESC;

/** @} 
    * End of group belonging
    */

 /*!< @addtogroup enums Enumerations
   *  @{
   */

/** @brief define field types, which are stored in the 2 most significant bits of the
*  handle.
*	- Required integer, which must be recognized by MetaUtlMsbToStruct;
*	- Optional integer, which need not be recognized;
*	- Optional-if-zero integer, which need not be recognized if value is 0;
*	- Variable-length byte string, which need not be recognized.
*  For each type, define a base value for its fields' handles.
*/
typedef enum _STRUCT_FIELD
{
	STRUCT_FIELD_TYPE_REQ	= 0x00,				/*!< @brief  */		
	STRUCT_FIELD_INT_BASE,						/*!< @brief  */
	STRUCT_FIELD_TYPE_OPT	= 0x40,				/*!< @brief  */
	STRUCT_FIELD_OPT_BASE,						/*!< @brief  */
	STRUCT_FIELD_TYPE_VAR	= 0x80,				/*!< @brief  */
	STRUCT_FIELD_VAR_BASE,						/*!< @brief  */
	STRUCT_FIELD_TYPE_OPT0	= 0xc0,				/*!< @brief  */
	STRUCT_FIELD_OPT0_BASE,						/*!< @brief  */
	STRUCT_FIELD_OPT0_PLACE_HOLDER1,	/* THIS IS A PLACE HOLDER THAT SHOULD NOT BE USED */
	STRUCT_FIELD_OPT0_PLACE_HOLDER2         /* THIS IS A PLACE HOLDER THAT SHOULD NOT BE USED */
}STRUCT_FIELD;
/*! @} */

#define STRUCT_FIELD_TYPE_MASK	0xc0

/*!< @addtogroup enums Enumerations
  *  @{
  */

typedef enum _META_CONTROL_STATE
{
	META_CONTROL_NONE = 0,				/*!< @brief  */
	META_CONTROL_ACTIVE,				/*!< @brief  */
	META_CONTROL_TERMINATING,			/*!< @brief  */
	META_CONTROL_TERMINATED				/*!< @brief  */
} META_CONTROL_STATE;




 /** @brief Define META_STATUS codes for use within the component, but that need not be
 *  visible outside it.  They must start after the range allocated for externally
 *  visible codes defined in meta_def.h.
 */
enum
{
	META_STATUS_INT_BASE = 0x100,	/*!< @brief end of range for externally visible	*/
	META_FAIL_INVALID_GROUP,		/*!< @brief invalid Group ID					*/
	META_FAIL_INVALID_VARIABLE,		/*!< @brief invalid Variable ID					*/
	META_FAIL_INVALID_ASSIGNMENT,	/*!< @brief invalid Assignment ID				*/
	META_FAIL_INVALID_BUFFER_TYPE,	/*!< @brief invalid buffer number				*/
	META_FAIL_INVALID_CONTEXT_MODE,	/*!< @brief invalid mode parameter				*/
	META_FAIL_NAME_TOO_LONG,		/*!< @brief supplied name is too long			*/
	META_FAIL_NAME_BLOCK_FULL,		/*!< @brief out of room for group/variable names*/
	META_FAIL_TOOMANY_GROUP_LEVELS,	/*!< @brief groups nested too far				*/
	META_FAIL_TOOMANY_GROUPS,		/*!< @brief too many groups defined				*/
	META_FAIL_TOOMANY_VARIABLES,	/*!< @brief too many variables defined			*/
	META_FAIL_BUFFER_TOO_SHORT,		/*!< @brief buffer too small for required data	*/
	META_FAIL_BUFFER_NOT_ALLOC,		/*!< @brief buffer not allocated when should be	*/
	META_FAIL_BUFFER_ALREADY_ALLOC,	/*!< @brief buffer allocated when shouldn't be	*/
	META_FAIL_DATA_TOO_LONG,		/*!< @brief variable value too long for buffer	*/
	META_FAIL_DATA_NOT_IN_BUFFER,	/*!< @brief requested data outside Play Window	*/
	META_FAIL_FILE_NOT_OPEN,		/*!< @brief file not open when should be		*/
	META_FAIL_FILE_ALREADY_OPEN,	/*!< @brief file open when shouldn't be			*/
	META_FAIL_INVALID_TIME,			/*!< @brief invalid time						*/
	META_FAIL_INVALID_PACKET_NUM,	/*!< @brief invalid packet number				*/
	META_FAIL_INVALID_CONNECTION,	/*!< @brief invalid XConnection specified		*/
	META_FAIL_TOOMANY_SCR_PIDS,		/*!< @brief scrambled PIDs in one Connection	*/
	META_FAIL_INVALID_PID,			/*!< @brief PID not defined in this context		*/
	META_FAIL_TOOMANY_ASSIGNMENTS,	/*!< @brief too many Assignments in Context		*/
	META_FAIL_INVALID_DESCRIPTOR,	/*!< @brief invalid internal Metadata Desc.		*/
	META_FAIL_KEY_PERIOD_NO_PECM,	/*!< @brief no PECM was stored for a Key Period	*/
	META_FAIL_TOOMANY_ECM_PIDS,		/*!< @brief ECM PIDs in one Connection			*/
	META_FAIL_INVALID_RASP_NOTIFY,	/*!< @brief invalid RASP High Level Notification*/
	META_FAIL_MSB_BUFFER_TOO_SHORT,	/*!< @brief for structure's fields being stored	*/
	META_FAIL_INVALID_MSB_DATA,		/*!< @brief buffer contents not valid MSB		*/
	META_FAIL_TOOMANY_NOTIFY_REG,	/*!< @brief notification registrations			*/
	META_FAIL_INVALID_NOTIFY_REG,	/*!< @brief parm in notification registration	*/
	META_FAIL_OUT_OF_FILE_RANGE,	/*!< @brief read/write past file boundary		*/
	META_STATUS_FILES_NOT_CUT,		/*!< @brief files not cut, when Recording Cut	*/
	META_FAIL_FILE_NOT_FOUND,		/*!< @brief file not found						*/
	META_FAIL_NOTHING_WRITTEN,		/*!< @brief no data was written					*/
	META_FAIL_TOOMANY_CANDIDATES,	/*!< @brief too many GOP candidates				*/
	META_FAIL_SOURCE_URL_NOT_FOUND,	/*!< @brief source url not found				*/
	META_FAIL_NO_PLAY_TYPE,			/*!< @brief can not determine the playback type */
	META_FAIL_INVALID_STRING,		/*!< @brief string parsing failed				*/
	META_FAIL_NSL_ERROR,			/*!< @brief NSL operation failed				*/
	META_FAIL_INVALID_MODULE_ID,	/*!< @brief module ID is invalid				*/
	META_FAIL_INVALID_KEY_PERIOD,	/*!< @brief no valid key period was found		*/
	META_FAIL_MORE_DATA_NEEDED,		/*!< @brief the available data is not sufficient*/
									/*!< @brief to provide the requested service	*/
	META_FAIL_INVALID_CONDITION,	/*!< @brief condition param has invalid value	*/
	META_FAIL_TOOMANY_BOOKMARKS,	/*!< @brief PECM bookmarks						*/
	META_FAIL_INVALID_VALUE			/*!< @brief value is invalid					*/
};


/** @brief scrambling polarity types */
enum
{
	SCRAMBLING_EVEN = 0,			/*!< @brief  */
	SCRAMBLING_ODD,					/*!< @brief  */
	SCRAMBLING_NONE,				/*!< @brief  */
	SCRAMBLING_UNDEFINED			/*!< @brief  */
};

/** @brief the policy according to which assignment should be created*/
typedef enum _META_STORE_POLICY
{
	META_STORE_POLICY_INVALID = 0,			/*!< @brief  invalid value */
	META_STORE_POLICY_DEFAULT,				/*!< @brief  default value - 
												 don't allow to store an assignment
												 on the same packet
											*/
	META_STORE_POLICY_ALLOW_SAME_PACKET		/*!< @brief  allow to store an assignment
											     on the same packet	- by adding 1 to
												 the last stored packet number
											*/
} META_STORE_POLICY;
/*! @} */

/*!< @addtogroup structs Structs
   *  @{
   */

typedef enum _RECORD_STATE
{
    META_RECORD_STATE_UNDEF  = 0,	   /*!< @brief undefined record state */
	META_RECORD_STATE_STARTING,
	META_RECORD_STATE_STARTED,
	META_RECORD_STATE_CLOSING
} META_RECORD_STATE;

/** @brief define a master context info common to all modules.
 */
typedef struct _MASTER_CONTEXT_INFO
{
	META_CONTEXT			masterConHandle;	/*!< @brief  */	
	META_CONTEXT_MODES		contextModes;		/*!< @brief META_RECORD_MODE,
												   META_PLAY_MODE or both
												 */
	unsigned int			playbackCounter;	/*!< @brief the number of play contexts
												   associated with this master 
												   context
												 */
	META_CONTEXT			playConHandle;		/*!< @brief the play context used by the
												   master context for minimal 
												   play buffer
												 */
	META_ACTION_TYPE		actionType;			/*!< @brief to distinguish
													between record, playback
													and PDL
												*/
	META_RECORD_STATE       recordState;        /*!< @brief current state of recording */
	
	META_CONTENT_ENCRYPTION_TYPE contentEncryptionType; /*whether content is CA or DRM encrypted */
													
} MASTER_CONTEXT_INFO;

/** @brief Define a play context info common to all modules. 	
 */
typedef struct _PLAY_CONTEXT_INFO
{
	META_CONTEXT		playConHandle;      /*!< @brief  */
	META_CONTEXT		masterConHandle;	/*!< @brief the master context associated with this
										   play context	 */
	META_PLAYBACK_TYPE	playType;			/*!< @brief  */										   
}PLAY_CONTEXT_INFO;

/*! @} */

/**
 * @defgroup structs Structs 
 *
 * @{
 */

typedef struct _STB_RECORD_PARAMS
{
	XULONG			indexWinWid;		/*!< @brief Index Entries in buffer for writing to file			*/
	XULONG			groupLevels;		/*!< @brief max levels of Groups that may be defined			*/
	XULONG			maxGroups;			/*!< @brief max Groups that may be defined						*/
	XULONG			maxVars;			/*!< @brief max Variables that may be defined					*/
	XULONG			nameBlockLen;		/*!< @brief length of block to store Group and Variable names	*/
	XULONG			assignBufWid;		/*!< @brief Assignments in Record Assignments Buffer			*/
	XULONG			assignWinWid;		/*!< @brief Assignments in buffer for writing to file			*/
	XULONG			valueWinWid;		/*!< @brief bytes in buffer for writing to Values file			*/
	const char	   *versionId;			/*!< @brief version string to store in Metadata files			*/
} STB_RECORD_PARAMS;

typedef struct _STB_PLAY_PARAMS
{
	XULONG			indexWinWid;		/*!< @brief Index Entries in buffer for writing to file			*/
	XULONG			assignWinWid;		/*!< @brief Assignments in buffer for writing to file			*/
	XULONG			valueWinWid;		/*!< @brief bytes in buffer for writing to Values file			*/
} STB_PLAY_PARAMS;

/** @} 
    * End of group belonging
    */

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/**
 * @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief Meta Manager print facility level setting
 *
 *   This function sets the message printing facility to print messages, on the
 *   debug console, only from a specified minimum level.
 *
 *   This function should be called at the beginning of the Meta Manager
 *  initialization sequence, because until it is, *no* messages will be printed.
 *  
 *	 @param[in] level				specifies the level, as defined above
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlPrintfSetLevel	(META_MESSAGE_LEVEL		level);

/*===========================================================================*/
/** @brief Meta Manager utilities
 *
 *   This function initializes the utilities.
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlInit	(void);

/*===========================================================================*/
/** @brief Set the control state of the MDI
 *
 *   This function set the control state of the MDI
 *
 *   @param[in] state		the new state
 *
 *   @return META_SUCCESS 
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlSetControlState (META_CONTROL_STATE state);

/*===========================================================================*/
/** @brief Get the control state of the MDI
 *
 *   This function get the control state of the MDI
 *
 *   @return META_SUCCESS 
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlGetControlState (META_CONTROL_STATE *pState);

/*===========================================================================*/
/** @brief gives permission to start a recording or playback
 *
 *   This function gives permission to start a recording or playback
 *
 *	 If we are not terminating, a recording or playback can start
 *
 *   @param[out] pCanOpen		XTRUE if can open a new context, either for 
 *								or for playback, otherwise XFALSE.
 *	
 *   @return META_SUCCESS 
 */
/*===========================================================================*/
META_STATUS MetaUtlCanOpenNewContext (XBOOL *pCanOpen);

/*===========================================================================*/
/** @brief Returns true if we can terminate
 *
 *   This function returns true if we can terminate.
 *
 *	 If there are no active contexts then we can terminate.
 *
 *   @param[out] pCanTerminate	returns XTRUE if can terminate, otherwise XFALSE.
 *	
 *   @return META_SUCCESS 
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlCanTerminate	(XBOOL *pCanTerminate);

/*===========================================================================*/
/** @brief Allocate a new Master Context Handle
 *
 *   This function assigns a new Master Context Handle, and stores it in the 
 *   appropriate entry in the MasterContextInfo array.
 *
 *   @param[out] pMasterConHandle	if META_SUCCESS, set to new Context Handle	
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlAllocMasterContextHandle	(META_CONTEXT	*pMasterConHandle);

/*===========================================================================*/
/** @brief Allocate a new Play Context Handle
 *
 *   This function assigns a new Play Context Handle, and stores it in the 
 *   appropriate entry in the PlayContextInfo array.
 *
 *	 @param[in]  masterConHandle	The Master Context associated with the Play Context
 *
 *	 @param[in]  playType			the playback type
 *
 *   @param[out] pPlayConHandle		if META_SUCCESS, set to new Context Handle
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlAllocPlayContextHandle	(META_CONTEXT	masterConHandle,
											 META_CONTEXT	*pPlayConHandle,
											 META_PLAYBACK_TYPE playType);

/*===========================================================================*/
/** @brief Deallocate a Master Context Handle
 *
 *   This function removes a Master Context Handle from its entry in the 
 *   MasterContextInfo array.
 *
 *	 @param[in]  masterConHandle		Master Context Handle
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlDeallocMasterContextHandle	(META_CONTEXT	masterConHandle);

/*===========================================================================*/
/** @brief Deallocate a Play Context Handle
 *
 *   This function removes a Play Context Handle from its entry in the 
 *   PlayContextInfo array.
 *
 *	 @param[in]  playConHandle		Play Context Handle
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlDeallocPlayContextHandle	(META_CONTEXT	playConHandle);

/*===========================================================================*/
/** @brief Acquire Context Semaphore
 *
 *   This function acquires a Master Context's semaphore or the Context Control
 *   Semaphore.
 *
 *	 @param[in]  masterConHandle		Master Context number or META_NULL_HANDLE
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlAcquireContextSem	(META_CONTEXT			masterConHandle);

/*===========================================================================*/
/** @brief Release Context Semaphore
 *
 *   This function releases a Master Context's semaphore or the Context Control
 *   Semaphore.
 *
 *	 @param[in]  masterConHandle		Master Context number or META_NULL_HANDLE
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlReleaseContextSem	(META_CONTEXT			masterConHandle);

/*===========================================================================*/
/** @brief Acquire Synch Semaphore
 *
 *   This function acquires the synch semaphore.
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlAcquireSynchSem(void);

/*===========================================================================*/
/** @brief Release Synch Semaphore
 *
 *   This function releases the synch semaphore.
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlReleaseSynchSem(void);

/*===========================================================================*/
/** @brief Return a Master Context's Info
 *
 *   This function looks up the Master Context Info for a specified Master 
 *   Context Handle.
 *
 *	 @param[in]  masterConHandle		Master Context Handle
 *	 @param[in]  shouldAcquire		    If XTRUE, the master context semaphore is acquired 
 *									    and released, 
 *										If XFALSE, This function assumes that it is called 
 *										with the Master context semaphore already acquired.
 *
 *   @param[out] pMasterConInfo			if META_SUCCESS, set to Master Context's Info
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlGetMasterContextInfo	(META_CONTEXT			masterConHandle,
										 XBOOL					shouldAcquire,
										 MASTER_CONTEXT_INFO    *pMasterConInfo);

/*===========================================================================*/
/** @brief Return a Play Context's Info
 *
 *   This function looks up the Play Context Info for a specified Play 
 *   Context Handle.
 *
 *** No semaphore is acquired so if the play driver calls with a play context  
 *** for which it has already called to stop play, there may be a race condition 
 *** and the consequence is not clear. The call to stop play will not necessarily
 *** stop the play immediately, only when the attach count at meta_sup reaches 
 *** zero the play is stopped.
 *
 *	 @param[in]  playConHandle	Play Context Handle
 *
 *   @param[out] pPlayConInfo		if META_SUCCESS, set to Play Context's Info
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlGetPlayContextInfo	(META_CONTEXT			playConHandle,
										 PLAY_CONTEXT_INFO		*pPlayConInfo);

/*===========================================================================*/
/** @brief Attach to a Master Context, for Record or Play
 *
 *   This function "attaches" to a Master Context 
 *
 *** This function assumes that it is called with the Master context 
 *** semaphore already acquired.
 *
 *	 @param[in]  masterConHandle			Master Context number
 *	 @param[in]  contextMode				META_RECORD_MODE or META_PLAY_MODE
 *   @param[in]  playConHandle				If META_RECORD_MODE, the Play Context of the
 *											Master Context.
 *   @param[in]	 actionType					action type for this context
 *
 *   @return META_SUCCESS if successful, failure if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlRecordPlayAttach	(META_CONTEXT			masterConHandle,
									 unsigned int			contextMode,
									 META_CONTEXT			playConHandle,
									 META_ACTION_TYPE		actionType);

/*===========================================================================*/
/** @brief Detach from a Master Context, for Record or Play
 *
 *   This function "detaches" from a Master Context that the caller previously
 *   "attached" to.  
 *
 *** This function assumes that it is called with the Master context 
 *** semaphore already acquired.
 *
 *	 @param[in]  masterConHandle			Master Context number
 *	 @param[in]  contextMode				META_RECORD_MODE or META_PLAY_MODE
 *
 *   @return META_SUCCESS if successful, failure if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlRecordPlayDetach	(META_CONTEXT			masterConHandle,
									 unsigned int			contextMode);



/*===========================================================================*/
/** @brief Set a recording's state
 *
 *** This function acquires the Master context semaphore
 *
 *	 @param[in]  masterConHandle			Master Context number
 *	 @param[in]  recordState				record state to set
 *
 *   @return META_SUCCESS if successful, failure if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlSetRecordState   	(META_CONTEXT			masterConHandle,
										 META_RECORD_STATE	    recordState);

/*===========================================================================*/
/** @brief gets the next Play Context associated with the specified Master Context
 *
 *   This function get the next Play Context associated with the specified Master
 *   Context start searching from the given offset.
 *
 *** This function assumes that it is called with the Master context
 *** already acquired.
 *
 *	 @param[in]   masterConHandle		Master Context number
 *	 @param[in]   pOffset				The offset from which Play Contexts should
 *										be searched for.
 *
 *   @param[out] pOffset				if META_SUCCESS, the offset of the next Play Context
 *   @param[out] pPlayConHandle		if META_SUCCESS, the next Play Context
 *
 *   @return META_SUCCESS if successful,
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlGetNextPlayContext	(META_CONTEXT			masterConHandle,
										 META_CONTEXT_OFF	   *pOffset,
									     META_CONTEXT		   *pPlayConHandle);

/*===========================================================================*/
/** @brief Return a Master Context's Offset
 *
 *   This function looks up the Master Context Offset for a specified Master 
 *   Context Handle.
 *
 *	 @param[in]  masterConHandle	    Master Context Handle
 *
 *   @param[out] pContextOff			if META_SUCCESS, set to new Context's Offset
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlGetMasterContextOffset	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_OFF	   *pContextOff);

/*===========================================================================*/
/** @brief Return a Play Context's Offset
 *
 *   This function looks up the Play Context Offset for a specified Play 
 *   Context Handle.
 *
 *	 @param[in]  playConHandle	Play Context Handle
 *
 *   @param[out] pContextOff			if META_SUCCESS, set to new Context's Offset
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlGetPlayContextOffset	(META_CONTEXT			playConHandle,
										 META_CONTEXT_OFF	   *pContextOff);

/*===========================================================================*/
/** @brief Generate an MSB Header from a structure
 *
 *   This function generate an MSB Header for use by in
 *	 converting a structure to MSB format.  It also returns the lengths of the
 *	 resulting header and MSB structure.
 *
 *	 For each field, we store in the header
 *		fieldHandle		1 byte
 *		fieldLength		1 byte
 *
 *
 *	 @param[in]  pFieldDescs				array of field descriptors,
 *											terminated by one with null fieldHandle
 *	 @param[in]  pHeadBuffer				-> where to store the MSB Header {SIZEPARAM(bufferLength) SIZECONST(UNDEFINED)}
 *	 @param[in]	 bufferLength		    	length of pHeadBuffer
 *
 *   @param[out] pHeadLength				-> total length of MSB Header, if META_SUCCESS
 *	 @param[out] pMsbLength				    -> total length of MSB strings, if META_SUCCESS
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlStructToMsbHead	(const STRUCT_FIELD_DESC	   *pFieldDescs,
									 XUCHAR						   *pHeadBuffer,
									 unsigned int					bufferLength,
									 unsigned int				   *pHeadLength,
									 unsigned int				   *pMsbLength);

/*===========================================================================*/
/** @brief Convert a structure to MSB format
 *
 *   This function converts (some or all of) a structure to MSB format, with each
 *   field a separate MSB string.  The strings are stored according to the Field
 *   Descriptors; they can be accessed in conjuction with the MSB Header generated
 *   by MetaUtlStructToMsbHead above.
 *
 *	  - Integer fields are converted to MSB format.
 * 	  - Variable-length byte string fields are simply copied.
 *
 *	 @param[in]  pStruct					-> the structure
 *						
 *	 @param[in]  pFieldDescs				array of field descriptors,
 *											terminated by one with null fieldHandle
 *
 *	 @param[in]	 pMsbBuffer				 	-> where to store the MSB strings  {SIZEPARAM(bufferLength) SIZECONST(UNDEFINED)}
 *
 *   @param[in]  bufferLength			    length of pMsbBuffer
 *
 *   @return META_SUCCESS if successful,failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlStructToMsb	(const void					   *pStruct,
								 const STRUCT_FIELD_DESC	   *pFieldDescs,
								 XUCHAR						   *pMsbBuffer,
								 unsigned int					bufferLength);

/*===========================================================================*/
/** @brief Convert a structure from MSB format
 *
 *   This function converts (some or all of) a structure from MSB format, with
 *   each field a separate MSB string.
 *
 *	  - Integer fields are converted from MSB format.
 *	  - Variable-length byte string fields are simply copied.
 *
 *
 *	 @param[in]  pMsbBuffer			    	-> MSB strings for the structure
 *						
 *	 @param[in]  pHeadBuffer				-> MSB Header for the structure {SIZEPARAM(headLength) SIZECONST(UNDEFINED)}
 *
 *	 @param[in]  headLength					total length of MSB Header
 *
 *	 @param[in]	 pFieldDescs				array of field descriptors,
 *											terminated by one with null fieldHandle
 *
 *   @param[in]  pStruct					-> the stored fields have been retrieved
 *
 *   @return META_SUCCESS if successful,failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlMsbToStruct	(const XUCHAR				   *pMsbBuffer,
								 const XUCHAR				   *pHeadBuffer,
								 unsigned int					headLength,
								 void						   *pStruct,
								 const STRUCT_FIELD_DESC	   *pFieldDescs);

/*===========================================================================*/
/** @brief Convert msb head to msb length
 *
 *   This function converts an msb head to the length of msb struct itself.
 *
 *	 @param[in]  pMsbHead			-> the MSB header struct {SIZEPARAM(msbHeadSize) SIZECONST(UNDEFINED)}
 *						
 *	 @param[in]  msbHeadSize		size of MSB header in bytes
 *
 *	 @param[out] pMsbLength			length of the MSB struct
 *
 *   @return META_SUCCESS if successful,failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlMsbHeadToMsbLen  (XUCHAR					   *pMsbHead,
									 unsigned int				msbHeadSize,
									 unsigned int			   *pMsbLength);

/*===========================================================================*/
/** @brief Convert an integer to MSB format
 *
 *   This function converts an integer to a string of bytes, Most Significant
 *   Byte first, from native format of the specified length.
 *
 *	 @param[in]  pInt					-> the native-format integer
 *						
 *	 @param[in]  pMsbBuffer				-> where to store the MSB string {SIZEPARAM(length) SIZECONST(UNDEFINED)}
 *   @param[in]  length					length of both formats
 *
 *	 @param[out] pMsbBuffer				-> MSB string, if META_SUCCESS
 *
 *   @return META_SUCCESS if successful,failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlIntToMsb	(const void				   *pInt,
							 XUCHAR					   *pMsbBuffer,
							 unsigned int				length);

/*===========================================================================*/
/** @brief Convert an integer from MSB format
 *
 *   This function converts an integer from a string of bytes, Most Significant
 *   Byte first, to native format of the specified length.
 *
 *	 @param[in]  pMsbBuffer				-> the MSB string {SIZEPARAM(msbLength) SIZECONST(UNDEFINED)}
 *						
 *	 @param[in]  msbLength				number of bytes in the MSB string
 *
 *   @param[in]  pInt					-> where to store the native-format integer
 *
 *	 @param[in]  intLength				length of the native-format type
 *
 *	 @param[out] pInt					-> native-format integer, if META_SUCCESS {SIZEPARAM(intLength) SIZECONST(UNDEFINED)}
 *
 *   @return META_SUCCESS if successful,failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlMsbToInt	(const XUCHAR			   *pMsbBuffer,
							 unsigned int				msbLength,
							 void					   *pInt,
							 unsigned int				intLength);

/*===========================================================================*/
/** @brief Returns the offset of the given field handle in the 
 *		   struct according to the given MSB header.
 *
 *   This function returns the offset of the given field handle in the 
 *	 struct according to the given MSB header.
 *						
 *	 @param[in]  pHeadBuffer		MSB Header for the structure {SIZEPARAM(headLength) SIZECONST(UNDEFINED)}
 *
 *	 @param[in]	 headLength			total length of MSB Header
 *
 *   @param[in]  reqFieldHandle		The requested field hanlde
 *
 *	 @param[out] pOffset			-> the offset of the field, if META_SUCCESS
 *
 *   @return META_SUCCESS if successful,
 *
 *   @return META_FAIL_INVALID_DESCRIPTOR if the reqFieldHandle is not found
 */
/*===========================================================================*/
META_STATUS MetaUtlGetFieldOffset	(const XUCHAR				   *pHeadBuffer,
									 unsigned int					headLength,
									 XUCHAR							reqFieldHandle,
									 unsigned int				   *pOffset);

/*===========================================================================*/
/** @brief Convert a 64-bit integer to ASCII hex
 *
 * This function converts a 64-bit integer to an ASCII string of hex digits,
 * suitable for inclusion in a debug message.  The function returns a pointer to
 * the string, excluding leading 0s; either this pointer or the full buffer can
 * be used as a printf argument.
 *
 * THIS FUNCTION IS ONLY USED FOR DEBUG MESSAGES!!!!!!!!!!!
 *
 *	 @param[in]  int64					the 64-bit integer
 *						
 *	 @param[out] hex64					the hex string
 *
 *   @return the hex string, excluding leading 0s
 *
 */
/*===========================================================================*/
char *MetaUtlXi64ToHex	(XI64						int64,
						 META_HEX64					hex64);

/*===========================================================================*/
/** @brief Return time since last call
 *
 * This function returns the elapsed time, in milliseconds, since a previous
 * call.  The time of each call is saved in a static variable allocated by the
 * caller, allowing multiple clients for this function.
 *
 *	 @param[in]  pLastCallTime			-> time set by this function at previous call
 *						
 *	 @param[out] pLastCallTime			-> time for next call to this function
 *
 *   @return the number of milliseconds since the last call
 *
 */
/*===========================================================================*/
XULONG MetaUtlMsecSinceLast	(XULONG					   *pLastCallTime);

/*===========================================================================*/
/** @brief Allocate a block of memory
 *
 *   This function allocates a block of memory of the specified size.  A block is
 *   taken from the free list of blocks of that size; if none is available, a new
 *   one is allocated by calling MetaMwMemAlloc.  If there is no header for blocks
 *   of that size, one is allocated.
 *
 *	 @param[in]  minAlloc				minimum number of bytes in the block
 *						
 *	 @param[out] ppBuffer				-> allocated block, if META_SUCCESS
 *
 *   @return META_SUCCESS if block allocated,failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaMemAlloc	(XULONG					minAlloc,
							 void				  **ppBuffer);

/*===========================================================================*/
/** @brief free a block of memory
 *
 *   This function frees a block of memory allocated by MetaMemAlloc, returning it
 *   to the free list for its size.  The function also clears the user pointer to
 *   the block, to help prevent erroneous use of the block later on.
 *
 *	 @param[in]  ppBuffer				-> location of pointer to block
 *						
 *	 @param[out] ppBuffer				NULL
 *
 *   @return META_SUCCESS if memory freed,failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaMemFree		(void				  **ppBuffer);

#ifndef META_NON_DEBUG

/*===========================================================================*/
/** @brief Print a formatted message on the debug console
 *
 * This function formats and prints a message on the debug console.  The
 * message is preceded by an introductory string, for easier identification.
 *
 * The function takes a parameter indicating its severity level.  The message is
 * *not* printed unless MetaMessageLevel indicates that messages of that level
 * should be printed.  Because this is a run-time parameter, messages at a
 * given level can be enabled or disabled at run time.
 *
 *	 @param[in]  messageLevel		severity level of the message
 *
 *	 @param[in]  formatString		standard C formatting string
 *				...					arguments to be formatted						
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlPrintf	(META_MESSAGE_LEVEL		messageLevel,
							 const char			   *formatString, ...);

/*===========================================================================*/
/** @brief This function is the same than the previous one except that it uses special
 *  XDEBUG macros to send prints to the serial port and to the disk together.
 *
 *	 @param[in]  messageLevel		severity level of the message
 *
 *	 @param[in]  formatString		standard C formatting string
 *				...					arguments to be formatted						
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlPrintToSerialAndDisk	(META_MESSAGE_LEVEL		messageLevel,
										 const char			   *formatString, ...);
#endif

/*===========================================================================*/
/** @brief Set a variable's value to an invalid value
 *
 *   This function sets a variable's value to an invalid 64 bit value.
 *
 *	 @param[in]  varToSet		64 bit variable to set				
 *
 *   @return META_SUCCESS
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlSetInvalidUI64 (XI64 *varToSet);

/*===========================================================================*/
/** @brief Tests whether a variable's value is set
 *         to an invalid value
 *
 *	This function tests whether a 64 bit variable's value is set to an invalid
 *	value
 *
 *	 @param[in]  varToSet		64 bit variable to set				
 *
 *   @return XTRUE if value is invalid
 *   @return XFALSE if value is not invalid
 */
/*===========================================================================*/
XBOOL MetaUtlTestInvalidUI64	(XI64 *varToTest);

#ifdef HR20
/*===========================================================================*/
/** @brief Parse string and extract address and activity
 *
 *   This function parses the input string and stores in the supplied address and
 *   activity strings the relevant sections.  If not found this function returns
 *   a failure.
 *
 *	 @param[in]  pString		string to parse
 *
 *	 @param[in]  pAddress		string to hold address part of the string
 *
 *	 @param[in]	 pActivity		string to hold activity part of the string
 *
 *   @return META_SUCCESS if address and activity found, 
 *
 *	 @return META_FAIL_DATA_NOT_IN_BUFFER if failed to find address and activity
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlGetAddrAct(const char   *pString,
							  char		   *pAddress,
							  char		   *pActivity);
#endif

#ifdef HR20
/*===========================================================================*/
/** @brief Parse string and extract path
 *
 *   This function parses the input string and stores in the supplied path string
 *   the relevant section.  If not found this function returns a failure.
 *
 *	 @param[in]  pString		string to parse
 *
 *	 @param[in]  pPath			string to hold the path part of the string
 *
 *   @return META_SUCCESS if address and activity found, 
 *
 *	 @return META_FAIL_DATA_NOT_IN_BUFFER if failed to find address and activity
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlGetPath(	const char	   *pString,
							char		   *pPath);

#endif
#ifdef HR20
/*===========================================================================*/
/** @brief Parse string and attrib and val pair
 *
 *   This function parses the input string and returns one pair of attribute and
 *   value.  
 *
 *	  NOTES:	
 *	
 *	  1) The input is overwritten as part of the parsing
 *	  2) Caller should initialize cursor with 0
 *	  3) For tagname attrib is returned as ""
 *
 *	  Tag must be of the form:
 *	  Parm1="val1" Parm2="val2" ... ParmN="valN"
 *
 *	 @param[in]   url				string to parse
 *
 *	 @param[out]  attrib			pointer to where attribute starts
 *	 @param[out]  value				pointer to where value starts
 *	 @param[out]  cont				where to continue parsing from for next pair
 *
 *   @return META_SUCCESS if a pair of attrib/value found
 *
 *	 @return META_FAIL_DATA_NOT_IN_BUFFER if failed to find a pair
 *
 *	 @return META_FAIL_INVALID_STRING if error occured
 */
/*===========================================================================*/
META_STATUS MetaUtlParseUrl(char  *url,
							char  *attrib, 
							char  *value,
							char **cont);
#endif

#ifdef HR20
/*===========================================================================*/
/** @brief Return if dest_url string is to display
 *
 *   This function parses the input dest_url string and returns whether the 
 *   destination is to local display.
 *
 *	 @param[in]   dest_url		dest_url string to parse
 *
 *   @return META_SUCCESS if local display is found
 *
 *	 @return META_FAIL_DATA_NOT_IN_BUFFER if failed to find local display
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlGetDisplay(const char		   *dest_url);

#endif
/*===========================================================================*/
/** @brief Set the playback type of the playback context
 *
 *	 @param[in]  playConHandle	playback context
 *
 *   @param[in] PlayType		the playback type of the context
 *
 *   META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaUtlSetPlaybackType(META_CONTEXT			playConHandle,
								   META_PLAYBACK_TYPE	playType);

/*===========================================================================*/
/** @brief Get the playback type of the playback context
 *
 *	 @param[in]   playConHandle			playback context
 *
 *   @param[out] pPlayType		the playback type of the context
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaUtlGetPlaybackType(META_CONTEXT			playConHandle,
								   META_PLAYBACK_TYPE  *pPlayType);

/*===========================================================================*/
/** @brief  flush all the active recordings.
 *
 * This function perform flashes on all the existing recordings. It will be
 * called by meta_sup, as the result of MSG_FLUSH_ALL message
 * from the MetaSupFlushTimer, called by MetaUtlFlushTimer.
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaUtlFlushAll(void);

/*===========================================================================*/
/** @brief  set the content encryption type.
 *
 *   @param[in]  masterConHandle	meta content context
 *
 *   @param[in] encryptionType		the encryption type of the content
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaUtlSetContentEncryptionType(META_CONTEXT masterConHandle,
											META_CONTENT_ENCRYPTION_TYPE	encryptionType);

/*===========================================================================*/
/** @brief  get the content encryption type.
 *
 *   @param[in]  masterConHandle	meta content context
 *
 *   @param[out] encryptionType		the encryption type of the content 
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaUtlGetContentEncryptionType(META_CONTEXT masterConHandle,
											META_CONTENT_ENCRYPTION_TYPE	*pEncryptiontype);

#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief Convert status to a string
 *
 *	 @param[in]		statString			
 *
 *   @return		the status, coverted to a string
 *
 */
/*===========================================================================*/
const char *MetaUtlStatusToString(int statString);
#endif

/*===========================================================================*/
/** @brief Show status of Meta Manager utilities
 *
 *  This function is called, for test purposes, to show the utility's status.
 *  The function supports multitasking.
 *
 *   @param[in]  fullStat		 indicates how much status info to print
 *
 */
/*===========================================================================*/
META_STATUS MetaUtlStat	(int				fullStat);

/*===========================================================================*/
/** @brief Set the content encryption type of the playback context
 *
 *	 @param[in]  playConHandle	playback context
 *
 *   @param[in] encryptionType		the content encryption type of the context
 *
 *   META_SUCCESS if successful, failure status otherwise
 */

/*===========================================================================*/


META_STATUS MetaUtlSetPlaybackEncryptionType(META_CONTEXT playConHandle,
											META_CONTENT_ENCRYPTION_TYPE	encryptionType);


/*===========================================================================*/
/** @brief Get the content encryption type of the playback context
 *
 *	 @param[in]   playConHandle			playback context
 *
 *   @param[out] pEncryptionType		the content encryption type of the context
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */

/*===========================================================================*/

META_STATUS MetaUtlGetPlaybackEncryptionType(META_CONTEXT playConHandle,
											META_CONTENT_ENCRYPTION_TYPE	*pEncryptionType);


 
/** @} 
    * End of group belonging
    */

#endif
