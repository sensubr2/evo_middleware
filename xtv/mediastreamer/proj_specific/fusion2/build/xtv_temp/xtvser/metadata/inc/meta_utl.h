/*******************************************************************************
 *
 * meta_utl.h -- Meta Manager utility definitions
 *
 * This file contains all definitions required for access to the Meta Manager
 * utilities, plus other definitions that are required by all files in the Meta
 * Manager.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 6-06-04 9:35 $
 *					 $Revision: 26 $
 *
 ******************************************************************************/

/*
  Defien the maximum size (in bytes) of URL strings
*/
#define META_MAX_URL			200
/******************** TYPE DEFINITIONS ****************************************/

/*
  Define types used by the Porting Layer, but which aren't defined in porting.h.
 */
typedef void			   *META_OS_SEMAPHORE;
typedef unsigned long		META_OS_PROCESS_HANDLE;

/*
  Define types that are used throughout the Metadata, but need not be exported
  to functions outside it.
 */
typedef	XULONG				META_BUFFER_OFF;	/* offset within buffer		*/

typedef	XUSHORT				META_PID;			/* MPEG-2 stream PID		*/
#define META_INVALID_PID	0xffff				/* invalid PID value		*/

/*
  Many "handles" are used by the Meta Manager.  For all of them, define
	1)	an invalid or undefined handle; and
	2)	the base handle value, for use in converting between handles and array
		indices.
 */
#define META_NULL_HANDLE	0
#define META_BASE_HANDLE	(META_NULL_HANDLE + 1)

/*
  The range of the master context handles is 
  META_BASE_HANDLE ... META_PLAY_BASE_HANDLE - 1.
  The range of the play context handles is META_PLAY_BASE_HANDLE ... 0xffffffff
 */
#define META_PLAY_BASE_HANDLE		0x80000000

/*
  Returns TRUE if the given context is a master context
 */
#define META_IS_MASTER_HANDLE(contextHandle) \
	((contextHandle >= META_BASE_HANDLE) && !(META_PLAY_BASE_HANDLE & contextHandle))

/*
  Returns TRUE if the given context is a play context
 */
#define META_IS_PLAY_HANDLE(contextHandle) 	(META_PLAY_BASE_HANDLE & contextHandle)

/*
  Ensures that the given context handle is a master context, i.e. in the range
  META_BASE_HANDLE ... META_PLAY_BASE_HANDLE - 1.
  The do ... while(0) is for enabling the usage of the semicolon when calling 
  the macro
 */
#define META_ENSURE_MASTER(contextHandle) \
do \
{ \
	if(!META_IS_MASTER_HANDLE(contextHandle)) \
	{   \
		MetaUtlPrintf(META_MESSAGE_ERROR,  \
			  "META_ENSURE_MASTER file %s line %d con %u: expected Master Handle given Play Handle", \
			   __FILE__, __LINE__, contextHandle); \
		return(META_FAIL_INVALID_CONTEXT); \
	}\
} while(0)
	
/*
  Ensures that the given context handle is a play context, i.e. in the range
  META_PLAY_BASE_HANDLE ... 0xffffffff.
  The do ... while(0) is for enabling the usage of the semicolon when calling 
  the macro
 */
#define META_ENSURE_PLAY(contextHandle)	\
do \
{ \
	if(!META_IS_PLAY_HANDLE(contextHandle)) \
	{   \
		MetaUtlPrintf(META_MESSAGE_ERROR,  \
			  "META_ENSURE_PLAY file %s line %d con %u: expected Play Handle given Master Handle", \
			   __FILE__, __LINE__, contextHandle); \
		return(META_FAIL_INVALID_CONTEXT); \
	}\
} while(0)

/*
  Define Context modes as a bit mask, since a Context may be active in more than
  one of these modes at a time.
 */
typedef enum
{
	META_NULL_MODE		= 0,	/* Context not active in any mode */
	META_RECORD_MODE	= 1,
	META_PLAY_MODE		= 2,
	META_LIVE_MODE		= 4
} META_CONTEXT_MODES;

/*
  Define a type that is a given Context's offset with an array of
  META_MAX_CONTEXTS elements.  Such an offset may be used with the Meta Manager.
*/
typedef	XUCHAR				META_CONTEXT_OFF;

/*
  Define a buffer for MetaUtlXi64ToHex to store an ASCII hex string.  Its length
  must be consistent with the format string in the function.
 */
#define META_HEX64_LENGTH 20
typedef char				META_HEX64[META_HEX64_LENGTH];

/*
  Define a buffer for a (null-terminated) url
 */
typedef char		META_URL[META_MAX_URL];

/*
  Define a buffer for the (null-terminated) peer address on the network.
 */
typedef char		META_NET_PEER_ADDRESS[META_MAX_URL];

/*
  Define a buffer for the (null-terminated) network activity.
 */
typedef char		META_NET_ACTIVITY[META_MAX_URL];

/*
  Define the different files that will be opened for Metadata Variables, and
  also the ones that will have buffers for windowing into them.
 */
typedef enum
{
	META_INDEX_FILE,
	META_VALUES_FILE,
	META_ASSIGNMENTS_FILE,
	META_DESC_FILE,
	META_VALUES2_FILE,
	META_ASSIGNMENTS2_FILE,
	META_NUM_CONTEXT_BUFFERS
} META_CONTEXT_FILE;

typedef enum
{
	META_PLAYBACK_INVALID = 0,
	META_PLAYBACK_STANDALONE,
	META_PLAYBACK_SERVER,
	META_PLAYBACK_CLIENT
} META_PLAYBACK_TYPE;

/*
  Define a macro to map a buffer type to its primary or secondary file number.
	buffer	- a META_CONTEXT_FILE value < META_NUM_CONTEXT_BUFFERS
	primary	- True for primary file, False for secondary
  Also define a macro for the maximum number of files per Context.
 */
#define META_BUFFER_FILE_NUM(buffer,primary)	((buffer) * 2 + !(primary))
#define META_NUM_CONTEXT_FILES					(META_NUM_CONTEXT_BUFFERS * 2)

/*
  Define a field in a structure: a handle (identifier) for the field, along with
  its size and byte offset within the structure.  This is used for converting a
  structure to and from MSB format by the functions declared below.
 */
typedef struct
{
	XUCHAR					fieldHandle;	/* identifies field in structure */
	XUCHAR					fieldLength;	/* number of bytes in field */
	XUSHORT					fieldOffset;	/* -> field within structure */
} STRUCT_FIELD_DESC;

/*
  Define field types, which are stored in the 2 most significant bits of the
  handle.
	- Required integer, which must be recognized by MetaUtlMsbToStruct;
	- Optional integer, which need not be recognized;
	- Optional-if-zero integer, which need not be recognized if value is 0;
	- Variable-length byte string, which need not be recognized.
  For each type, define a base value for its fields' handles.
 */
enum
{
	STRUCT_FIELD_TYPE_REQ	= 0x00,
	STRUCT_FIELD_INT_BASE,
	STRUCT_FIELD_TYPE_OPT	= 0x40,
	STRUCT_FIELD_OPT_BASE,
	STRUCT_FIELD_TYPE_VAR	= 0x80,
	STRUCT_FIELD_VAR_BASE,
	STRUCT_FIELD_TYPE_OPT0	= 0xc0,
	STRUCT_FIELD_OPT0_BASE
};
#define STRUCT_FIELD_TYPE_MASK	0xc0

/*
  Define META_STATUS codes for use within the component, but that need not be
  visible outside it.  They must start after the range allocated for externally
  visible codes defined in meta_def.h.
 */
enum
{
	META_STATUS_INT_BASE = 0x100,	/* end of range for externally visible	*/
	META_FAIL_INVALID_GROUP,		/* invalid Group ID						*/
	META_FAIL_INVALID_VARIABLE,		/* invalid Variable ID					*/
	META_FAIL_INVALID_ASSIGNMENT,	/* invalid Assignment ID				*/
	META_FAIL_INVALID_BUFFER_TYPE,	/* invalid buffer number				*/
	META_FAIL_INVALID_CONTEXT_MODE,	/* invalid mode parameter				*/
	META_FAIL_NAME_TOO_LONG,		/* supplied name is too long			*/
	META_FAIL_NAME_BLOCK_FULL,		/* out of room for group/variable names	*/
	META_FAIL_TOOMANY_GROUP_LEVELS,	/* groups nested too far				*/
	META_FAIL_TOOMANY_GROUPS,		/* too many groups defined				*/
	META_FAIL_TOOMANY_VARIABLES,	/* too many variables defined			*/
	META_FAIL_BUFFER_TOO_SHORT,		/* buffer too small for required data	*/
	META_FAIL_BUFFER_NOT_ALLOC,		/* buffer not allocated when should be	*/
	META_FAIL_BUFFER_ALREADY_ALLOC,	/* buffer allocated when shouldn't be	*/
	META_FAIL_DATA_TOO_LONG,		/* variable value too long for buffer	*/
	META_FAIL_DATA_NOT_IN_BUFFER,	/* requested data outside Play Window	*/
	META_FAIL_FILE_NOT_OPEN,		/* file not open when should be			*/
	META_FAIL_FILE_ALREADY_OPEN,	/* file open when shouldn't be			*/
	META_FAIL_INVALID_TIME,			/* invalid time							*/
	META_FAIL_INVALID_PACKET_NUM,	/* invalid packet number				*/
	META_FAIL_INVALID_CONNECTION,	/* invalid XConnection specified		*/
	META_FAIL_TOOMANY_SCR_PIDS,		/* scrambled PIDs in one Connection		*/
	META_FAIL_INVALID_PID,			/* PID not defined in this context		*/
	META_FAIL_TOOMANY_ASSIGNMENTS,	/* too many Assignments in Context		*/
	META_FAIL_INVALID_DESCRIPTOR,	/* invalid internal Metadata Desc.		*/
	META_FAIL_KEY_PERIOD_NO_PECM,	/* no PECM was stored for a Key Period	*/
	META_FAIL_RASP_HIGH_LEVEL,		/* RASP High returned error status		*/
	META_FAIL_TOOMANY_ECM_PIDS,		/* ECM PIDs in one Connection			*/
	META_FAIL_INVALID_RASP_NOTIFY,	/* invalid RASP High Level Notification	*/
	META_FAIL_MSB_BUFFER_TOO_SHORT,	/* for structure's fields being stored	*/
	META_FAIL_INVALID_MSB_DATA,		/* buffer contents not valid MSB		*/
	META_FAIL_TOOMANY_NOTIFY_REG,	/* notification registrations			*/
	META_FAIL_INVALID_NOTIFY_REG,	/* parm in notification registration	*/
	META_FAIL_OUT_OF_FILE_RANGE,	/* read/write past file boundary		*/
	META_STATUS_FILES_NOT_CUT,		/* files not cut, when Recording Cut	*/
	META_FAIL_FILE_NOT_FOUND,		/* file not found						*/
	META_FAIL_NOTHING_WRITTEN,		/* no data was written					*/
	META_FAIL_TOOMANY_CANDIDATES,	/* too many GOP candidates				*/
	META_FAIL_SOURCE_URL_NOT_FOUND,	/* source url not found					*/
	META_FAIL_NO_PLAY_TYPE,			/* can not determine the playback type  */
	META_FAIL_INVALID_STRING,		/* string parsing failed				*/
	META_FAIL_NSL_ERROR,			/* NSL operation failed					*/
	META_FAIL_INVALID_MODULE_ID,	/* module ID is invalid					*/
	META_FAIL_INVALID_KEY_PERIOD,	/* no valid key period was found		*/
	META_FAIL_MORE_DATA_NEEDED,		/* the available data is not sufficient */
									/* to provide the requested service		*/
	META_FAIL_INVALID_CONDITION,	/* condition param has invalid value	*/
	META_FAIL_TOOMANY_BOOKMARKS,	/* PECM bookmarks						*/
	META_FAIL_INVALID_VALUE			/* value is invalid						*/
};

/* scrambling polarity types */
enum
{
	SCRAMBLING_EVEN = 0,
	SCRAMBLING_ODD,
	SCRAMBLING_NONE,
	SCRAMBLING_UNDEFINED
};

/*
  Define a master context info common to all modules.
 */
typedef struct 
{
	META_CONTEXT			masterConHandle;		
	META_CONTEXT_MODES		contextModes;		/* META_RECORD_MODE,
												   META_PLAY_MODE or both
												 */
	unsigned int			playbackCounter;	/* the number of play contexts
												   associated with this master 
												   context
												 */
	META_CONTEXT			playConHandle;		/* the play context used by the
												   master context for minimal 
												   play buffer
												 */
} MASTER_CONTEXT_INFO;

/*
  Define a play context info common to all modules. 	
 */
typedef struct
{
	META_CONTEXT		playConHandle;
	META_CONTEXT		masterConHandle;	/* the master context associated with this
										   play context	 */
	META_PLAYBACK_TYPE	playType;
}PLAY_CONTEXT_INFO;

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaUtlPrintfSetLevel	(META_MESSAGE_LEVEL		level);

META_STATUS MetaUtlInit	(void);


META_STATUS MetaUtlAllocMasterContextHandle	(META_CONTEXT	*pMasterConHandle);

META_STATUS MetaUtlAllocPlayContextHandle	(META_CONTEXT	masterConHandle,
											 META_CONTEXT	*pPlayConHandle,
											 META_PLAYBACK_TYPE playType);

META_STATUS MetaUtlDeallocMasterContextHandle	(META_CONTEXT	masterConHandle);

META_STATUS MetaUtlDeallocPlayContextHandle	(META_CONTEXT	playConHandle);

META_STATUS MetaUtlAcquireContextSem	(META_CONTEXT			masterConHandle);

META_STATUS MetaUtlReleaseContextSem	(META_CONTEXT			masterConHandle);

META_STATUS MetaUtlGetMasterContextInfo	(META_CONTEXT			masterConHandle,
										 XBOOL					shouldAcquire,
										 MASTER_CONTEXT_INFO    *pMasterConInfo);

META_STATUS MetaUtlGetPlayContextInfo	(META_CONTEXT			playConHandle,
										 PLAY_CONTEXT_INFO		*pPlayConInfo);

META_STATUS MetaUtlRecordPlayAttach	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_MODES		contextMode,
									 META_CONTEXT			playConHandle);

META_STATUS MetaUtlRecordPlayDetach	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_MODES		contextMode);

META_STATUS MetaUtlGetNextPlayContext	(META_CONTEXT			masterConHandle,
										 META_CONTEXT_OFF	   *pOffset,
									     META_CONTEXT		   *pPlayConHandle);

META_STATUS MetaUtlGetMasterContextOffset	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_OFF	   *pContextOff);

META_STATUS MetaUtlGetPlayContextOffset	(META_CONTEXT			playConHandle,
										 META_CONTEXT_OFF	   *pContextOff);

META_STATUS MetaUtlStructToMsbHead	(const STRUCT_FIELD_DESC	   *pFieldDescs,
									 XUCHAR						   *pHeadBuffer,
									 unsigned int					bufferLength,
									 unsigned int				   *pHeadLength,
									 unsigned int				   *pMsbLength);

META_STATUS MetaUtlStructToMsb	(const void					   *pStruct,
								 const STRUCT_FIELD_DESC	   *pFieldDescs,
								 XUCHAR						   *pMsbBuffer,
								 unsigned int					bufferLength);

META_STATUS MetaUtlMsbToStruct	(const XUCHAR				   *pMsbBuffer,
								 const XUCHAR				   *pHeadBuffer,
								 unsigned int					headLength,
								 void						   *pStruct,
								 const STRUCT_FIELD_DESC	   *pFieldDescs);

META_STATUS MetaUtlMsbHeadToMsbLen  (XUCHAR					   *pMsbHead,
									 unsigned int				msbHeadSize,
									 unsigned int			   *pMsbLength);

META_STATUS MetaUtlIntToMsb	(const void				   *pInt,
							 XUCHAR					   *pMsbBuffer,
							 unsigned int				length);

META_STATUS MetaUtlMsbToInt	(const XUCHAR			   *pMsbBuffer,
							 unsigned int				msbLength,
							 void					   *pInt,
							 unsigned int				intLength);

char *MetaUtlXi64ToHex	(XI64						int64,
						 META_HEX64					hex64);

XULONG MetaUtlMsecSinceLast	(XULONG					   *pLastCallTime);

META_STATUS MetaMemAlloc	(XULONG					minAlloc,
							 void				  **ppBuffer);

META_STATUS MetaMemFree		(void				  **ppBuffer);

META_STATUS MetaUtlPrintf	(META_MESSAGE_LEVEL		messageLevel,
							 const char			   *formatString, ...);

META_STATUS MetaUtlSetInvalidUI64 (XI64 *varToSet);

XBOOL MetaUtlTestInvalidUI64	(XI64 *varToTest);

META_STATUS MetaUtlGetAddrAct(const char   *pString,
							  char		   *pAddress,
							  char		   *pActivity);

META_STATUS MetaUtlGetPath(	const char	   *pString,
							char		   *pPath);

META_STATUS MetaUtlParseUrl(char  *url,
							char  *attrib, 
							char  *value,
							char **cont);

META_STATUS MetaUtlGetDisplay(const char		   *dest_url);

META_STATUS MetaUtlSetPlaybackType(META_CONTEXT			playConHandle,
								   META_PLAYBACK_TYPE	playType);

META_STATUS MetaUtlGetPlaybackType(META_CONTEXT			playConHandle,
								   META_PLAYBACK_TYPE  *pPlayType);

META_STATUS MetaUtlStat	(int				fullStat);
