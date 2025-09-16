/*******************************************************************************
 *
 * meta_def.h -- Meta Manager basic definitions
 *
 * This file contains definitions that are required by all files in the Meta
 * Manager, and by all files that include calls to functions in the Meta Manager.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 12/27/04 17:29 $
 *					 $Revision: 46 $
 *
 ******************************************************************************/


#ifndef _INC_META_DEF
#define _INC_META_DEF

/*
  Define identification string for the Hello message.
 */
#define _INC_META_DEF_HELLO	"$Workfile: Meta_def.h $"

#include "xtvtypes.h"	/* Use standard XTV types. */


/******************** TYPE DEFINITIONS ****************************************/

/*
  Define types that are used in external APIs.
 */
typedef	XULONG				META_CONTEXT;		/* Context Handle			*/
typedef	XI64				META_TIME;			/* time, in milliseconds	*/
typedef	XI64				META_PACKET_NUM;	/* (content) Packet Number	*/
typedef	XI64				META_FILE_OFF;		/* offset within file		*/


/*
  Define a type for the available entry types. Type is a bit mask.
 */
typedef enum
{
	META_ENTRY_TYPE_UNDEFINED	= 0,    /* undefined type, shouldn't be used */	
    META_ENTRY_TYPE_TIME        = 1,    /* time-based (periodic) generation  */
	META_ENTRY_TYPE_IFRAME		= 2,	/* start of I-frame (GOP)			 */
	META_ENTRY_TYPE_APOINT		= 4,	/* access point in the stream, 
										   identified by random access 
										   indicator in MPEG4				 */
	META_ENTRY_TYPE_PFRAME		= 8	/* start of P-frame					 */
}META_ENTRY_TYPE;

/*
  Define a type for the position of an entry in the stream.
 */
typedef struct
{
	META_PACKET_NUM		packetNum;
	META_TIME			time;
	XULONG				frameLength;	/* length, in packets */
	META_ENTRY_TYPE   	type;
	XUSHORT             reserved;
} META_ENTRY;

/*
  Define a type for the condition types of entry queries.
 */
typedef enum
{
	META_CONDITION_UNDEFINED		= 0,    /* undefined type, shouldn't be used */	
	META_CONDITION_ADVISE_SCAN_MODE
} META_CONDITION_TYPE;

/*
  Define a type for the scan mode condition of entry queries.
 */
typedef struct
{
	META_PACKET_NUM					basePacketNumber;
	unsigned int					minEntryCount;
} META_CONDITION_SCAN_MODE;

/*
  Define a type for the condition of entry queries.
 */
typedef struct
{
	META_CONDITION_TYPE				conditionType;
	union
	{
		META_CONDITION_SCAN_MODE	scanMode;
	} conditionParams;
}META_CONDITION;

/*
  Define a type for playback range mode.
 */
typedef enum
{
	META_PLAYBACK_RANGE_MODE_INVALID   = 0,    /* undefined type, shouldn't be used */	
	META_PLAYBACK_RANGE_MODE_NORMAL,
	META_PLAYBACK_RANGE_MODE_ADVISE
} META_PLAYBACK_RANGE_MODE;


/*
  Define a generic type for a File Directory, which will be passed to the
  Metadata for use in locating its files.  A given platform may use a
  variable/structure of up to XULONG size, or a pointer to a larger
  structure, which could be cast to META_FILE_DIR when passed as an argument.
 */
typedef	XULONG				META_FILE_DIR;

/*
  Define the levels of debug messages that should be printed by the component.
  A message's level can be set to 0 at run time, to suppress printing.
 */
typedef enum
{
	META_MESSAGE_ALL = 1,
	META_MESSAGE_DEBUG,
	META_MESSAGE_ERROR,
	META_MESSAGE_REQUIRED,
	META_MESSAGE_NONE
} META_MESSAGE_LEVEL;

/*
  Define types for an error reported asynchronously by the Metadata.
 */
typedef enum
{
	META_ERROR_CONTEXT_FAILURE
} META_ERROR_TYPE;

/*
  Define function return type and codes; 0 for success, non-zero for failure.
  Any new codes should be added at the *end* of the list, and no code should be
  removed, to prevent incompatibilities between software versions.
 */
typedef int					META_STATUS;
enum
{
	META_SUCCESS = 0,				/* success								*/
	META_FAILURE,					/* general failure						*/
	META_FAIL_INTERNAL,				/* general internal Metadata error		*/
	META_NOT_READY,					/* Metadata not ready -- wait			*/
	META_FAIL_FILE_SYSTEM,			/* general file system error			*/
	META_FAIL_NO_AVAIL_CONTEXT,		/* no more available context IDs		*/
	META_FAIL_INVALID_CONTEXT,		/* invalid context parameter			*/
	META_FAIL_RTOS,					/* Real Time Services error				*/
	META_WARN_BEFORE_BEGIN,			/* position before first index			*/
	META_WARN_AFTER_END,			/* position after last index			*/
	META_FAIL_INDEX_ENTRY_NOT_FOUND,/* no index entry was found						*/
	META_FAIL_NO_CLIENT_SUPPORT	/* operation not supported on client playback   */
	/* Add more return codes above this line, as needed. */
};

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/*
  This function is called to start up XTV Services (Metadata).  The prototype is
  here so that only this one file (meta_def.h) need be included in order to
  perform this initialization.
 */
META_STATUS MetaInit	(META_MESSAGE_LEVEL		messageLevel);

#ifdef META_NON_DEBUG
#define MetaUtlPrintf(int, char, ...)
#endif

#endif  /* _INC_META_DEF */
