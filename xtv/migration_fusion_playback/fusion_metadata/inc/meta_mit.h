/*===========================================================================*/
/** @mainpage meta_mit.h -- Meta MBlock Indexing Table include file
 *
 * This file contains definitions for access to the Meta Manager's MBlock
 * Indexing facility, from within the Meta Manager.
 *
 * There is no access to the facility from outside the Meta Manager.
 *
 * Copyright (C) 2008 NDS.  All rights reserved.
 *
 */
/*===========================================================================*/
#ifndef _INC_META_MIT
#define _INC_META_MIT

#include <stddef.h>
#include <string.h>
#include "meta_def.h"
#include "meta_stb.h"
#include "meta_def_nds.h"
#include "meta_utl.h"
#include "meta_ind.h"
#include "meta_var.h"

/******************** TYPE DEFINITIONS ****************************************/

#define IS_ASSIGN_MBLOCK(contextBuffer) \
		(   ((contextBuffer) == META_VALUES_FILE) \
		 || ((contextBuffer) == META_ASSIGNMENTS_FILE) \
		)

#define IS_ASSIGN_FILE(contextBuffer) \
		((contextBuffer) == META_ASSIGNMENTS_FILE)

#define IS_VALUES_FILE(contextBuffer) \
		((contextBuffer) == META_VALUES_FILE)

#define IS_INDEX_MBLOCK(contextBuffer) \
		((contextBuffer) == META_INDEX_FILE)

#define META_INVALID_DELTA_VAL		0xFFFFFFFFU
#define META_INVALID_INDEX_ENTRY	0xFFFFFFFFU
#define META_INVALID_NUM_ENTRIES	0xFFFFU

typedef enum _META_MIT_TYPE
{
	META_MIT_TYPE_UNDEF			= 0,	
	META_MIT_TYPE_INDEX_MIT,			/*!< @brief MIT for META_INDEX_FILE		*/
	META_MIT_TYPE_ASSIGNMENTS_MIT,		/*!< @brief MIT for META_ASSIGNMENTS_FILE	*/
	META_MIT_TYPE_LAST					/*!< @brief Last value						*/
} META_MIT_TYPE;

/*
  Bitmask of attributes
 */
#define META_MIT_ATTRIBUTE_UNDEFINED			0x0U	/* undefined type, shouldn't be used		*/
#define META_MIT_ATTRIBUTE_LOCKED				0x1U	/* This mblock may not be deleted		*/
#define META_MIT_ATTRIBUTE_WAS_GCED				0x2U	/* This mblock has been garbage collected	*/
#define META_MIT_ATTRIBUTE_CONTAINS_APPEND		0x4U	/* This mblock contains an append point	*/


typedef	XULONG				META_MIT_ATTRIBUTES; /* This is a bitmask*/

typedef struct _META_MIT_INDEX_MBLOCK
{
	META_MBLOCK_NUM				mblockNum;			/* Number of the mblock						*/
	META_INDEX_NUM				firstIndexEntry;		/* Number of the first index entry contained 
														   in this mblock							*/ 
	META_PACKET_NUM				firstIndexPacket;		/* Packet number of the first index entry	
														   contained in this mblock					*/
	META_TIME					firstIndexTime;			/* Time of the first index entry contained
														   in this mblock							*/ 
	META_FILE_OFF				firstIndexFileOff;			/* Offset in Index file of data of first
														   entry									*/
	META_MIT_ATTRIBUTES			attributes;				/* Attributes (bitmask) of this mblock		*/
	XUSHORT						numIndexEntries;		/* Number of entries in this mblock			*/
	META_PACKET_NUM				lastIndexPacket;		/* Packet number of the last index entry	
														   contained in this mblock					*/
	META_TIME					lastIndexTime;			/* Time of the last index entry contained
														   in this mblock							*/
	XULONG						lastIndexPacketDelta;	/* Delta from firstIndexPacket of the last 
														   index packet	contained in this mblock	*/
	XULONG						lastIndexTimeDelta;		/* Delta from firstIndexTime of the time  
														   of the last index contained in this 
														   mblock									*/ 
	META_FILE_OFF				lastIndexFileOff;			/* Offset in Index file of last data of
														   entry									*/
}META_MIT_INDEX_MBLOCK;


typedef struct _META_MIT_ASSIGN_MBLOCK
{
	META_MBLOCK_NUM				mblockNum;				/* Number of the mblock						*/
	META_ASSIGNMENT				firstAssign;			/* Number of the first assignment in mblock */
	META_FILE_OFF				firstAssignFileOff;	/* Offset in Assignments file of data of
														   first assignment							*/
	META_FILE_OFF				lastAssignFileOff;	/* Offset in Assignments file of last data
														   of assignment							*/
	XUSHORT						numAssigns;				/* Number of assignments in the mblock		*/
	META_PACKET_NUM				refreshPacketNum;		/* Packet number of refresh point of this	
														   mblock.  This is the same as the packet
														   number of firstAssign.  There are no
														   assignments in the mblock with packet
														   number less than this.					*/
	META_MIT_ATTRIBUTES			attributes;				/* Attributes (bitmask) of this mblock		*/
	META_FILE_OFF				firstValFileOff;		/* Offset in Values file of data of first	
														   assignment								*/
	META_FILE_OFF				lastValFileOff;			/* Offset in Values file of last data of
														   value									*/
	XULONG						lastValFileOffsetDelta;	/* Delta from firstFileOff of the 
														   offset of the end of the last Value in
														   values file  */
}META_MIT_ASSIGN_MBLOCK;



/******************** GLOBAL FUNCTION PROTOTYPES ******************************/


/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief Module initialization
 *
 *   This function initializes the module.  This involves any required
 *   initialization of static data within the module.
 *
 *   @param[out] pDescLength 	-> length of data that will be written to
 *								Descriptors file by MetaMitOpenRecord {SIZECONST(UNDEFINED)}
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaMitInit	(unsigned int		   *pDescLength);

/*===========================================================================*/
/** @brief Module initialization
 *
 *   This function initializes the module.  This is called after memory allocation has finished.
 *   Requesting the memory and initializing it.
 *
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaMitSecondInit	(void);

/*===========================================================================*/
/** @brief recover the descriptor and MIT files if exists
*
*   This function may called, during gc that is preformed as part of PFR recovery
*
*	 @param[in]  directoryHandle
*
*   @return META_SUCCESS 
*/
/*===========================================================================*/
META_STATUS	MetaMitRecoverFiles(META_FILE_DIR	directoryHandle);

/*===========================================================================*/
/** @brief Open Content MIT for Recording
 *
 *   This function starts a new Content MIT for a program that is about to be
 *  recorded.
 *
 *  The function initializes the Master Context Descriptor and writes header 
 *  information at the given location of the Descriptors File.
 *  The format of this information must match that read by readContextDesc 
 *	below!
 *
 *   @param[in] masterConHandle			Context number
 *   @param[in] descFileOffset			where to write data into Descriptors File
 *   @param[in] indexMblocksInBuffer	max Index Mblocks in buffer
 *   @param[in] assignBufferEntries		max Assignment Mblocks in buffer
 *   @return META_SUCCESS if Content Index created,
 *					      failure status if not
 *
 *   @return Context Descriptor	fields have been initialized:
 *			     masterConHandle
 *			     descVersion
 *			     indexMblockMsbLen
 *			     indexMblockMsbHead
 *			     assignMblockMsbLen
 *			     assignMblockMsbHead
 *				 descMsbOff
 *				               
 */
/*===========================================================================*/
META_STATUS MetaMitOpenRecord	(
				META_CONTEXT			masterConHandle,
				META_FILE_OFF			descFileOffset,
				XULONG					indexMblocksInBuffer,
				XULONG					assignMblocksInBuffer);


/*===========================================================================*/
/** @brief Open Content MIT for Appending to a Recording
 *
 *   This function opens an existing Content Index for a program that is about to
 *   be appended to.
 *
 *   @param[in] masterConHandle		Master Context number
 *   @param[in] descFileOffset		where to read data from Descriptors File
 *   @param[in] descFileEnd			end of Descriptors File
 *   @param[in] indexMblocksInBuffer	max Index Mblocks in buffer
 *   @param[in] assignBufferEntries		max Assignment Mblocks in buffer
 *
 *   @return META_SUCCESS if Content MIT opened,
 *						  failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaMitOpenAppend	(
				META_CONTEXT			masterConHandle,
				META_FILE_OFF			descFileOffset,
				META_FILE_OFF			descFileEnd, 
				XULONG					indexMblocksInBuffer,
				XULONG					assignMblocksInBuffer,
				META_FILE_OFF		   *pDescEndOffset);


/*===========================================================================*/
/** @brief Open a Content MIT for Playback
 *
 *   This function opens an existing Content MIT for a program that is about to
 *   be played, or allows an already open MIT to be read.
 *
 *   @param[in] playConHandle		Play Context number
 *   @param[in] descFileOffset		where to read data from Descriptors File
 *   @param[in] descFileEnd			end of Descriptors File
 *   @param[in] indexMblocksInBuffer	max Index Mblocks in buffer
 *   @param[in] assignBufferEntries		max Assignment Mblocks in buffer
 *
 *   @return META_SUCCESS if Content MIT opened,
 *						  failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaMitOpenPlay (
				META_CONTEXT			playConHandle,
				META_FILE_OFF			descFileOffset,
				META_FILE_OFF			descFileEnd,
				XULONG					indexMblocksInBuffer,
				XULONG					assignMblocksInBuffer,
				META_FILE_OFF		   *pDescEndOffset);


/*===========================================================================*/
/** @brief Truncate index MIT file from mblock number             
 *
 *   This function truncates the MIT files during synchronization
 *   with the media streamer or trim.
 *
 *   @param[in] masterConHandle		Master Context number
 *   @param[in] startMblockNum			The mblock at which the truncate should start
 *
 *   @return META_SUCCESS if successful,
 *						  failure status if couldn't get context
 *
 */
/*===========================================================================*/
META_STATUS MetaMitIndexTruncateFromMblock(
				META_CONTEXT			masterConHandle,
				META_MBLOCK_NUM			startMblockNum);


/*===========================================================================*/
/** @brief Truncate assign MIT file from mblock number             
 *
 *   This function truncates the MIT files during synchronization
 *   with the media streamer or trim.
 *
 *   @param[in] masterConHandle		Master Context number
 *   @param[in] startMblockNum			The mblock at which the truncate should start
 *
 *   @return META_SUCCESS if successful,
 *						  failure status if couldn't get context
 *
 */
/*===========================================================================*/
META_STATUS MetaMitAssignTruncateFromMblock(
				META_CONTEXT			masterConHandle,
				META_MBLOCK_NUM			startMblockNum);


/*===========================================================================*/
/** @brief This will set the attributes of a given Assignments mblock range       
*
*   @param[in]  masterConHandle	Record Context number
*   @param[in]  startMblock the first mblock to change
*   @param[in]  endMblock the last mblock in range
*   @param[in]  attributes	The attributes to set
*
*
*   @return META_SUCCESS if mblocks attributes set
*						failure status if not
*/ 
/*===========================================================================*/
META_STATUS MetaMitSetAssignMblockRangeAttributes(
	META_CONTEXT				masterConHandle,
	META_MBLOCK_NUM				startMblock,
	META_MBLOCK_NUM				endMblock,
	META_MIT_ATTRIBUTES			attributes);


/*===========================================================================*/
/** @brief This will set the attributes of a given index mblock range       
*
*   @param[in]  masterConHandle	Record Context number
*   @param[in]  startMblock the first mblock to change
*   @param[in]  endMblock the last mblock in range
*   @param[in]  attributes	The attributes to set
*
*
*   @return META_SUCCESS if mblocks attributes set
*						failure status if not
*/ 
/*===========================================================================*/
META_STATUS MetaMitSetIndexMblockRangeAttributes(
	META_CONTEXT				masterConHandle,
	META_MBLOCK_NUM				startMblock,
	META_MBLOCK_NUM				endMblock,
	META_MIT_ATTRIBUTES			attributes);


/*===========================================================================*/
/** @brief Close a MIT for Record
 *
 *   This function closes an Content Index MIT for a program that was being recorded.
 *
 *   @param[in]  masterConHandle		Master Context handle
 *
 *   @return 	META_SUCCESS if MIT closed,
 *						     failure status if not
 */  
/*===========================================================================*/
META_STATUS MetaMitCloseRecord	(META_CONTEXT		masterConHandle);


/*===========================================================================*/
/** @brief Close a MIT for Playback
 *
 *   This function closes an MIT Content Index for a program that was being played.
 *
 *   @param[in]  playConHandle	Play Context number
 *
 *   @return META_SUCCESS if MIT closed,
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitClosePlay	(META_CONTEXT			playConHandle);


/*===========================================================================*/
/** @brief Flush recording's MIT data
 *
 *   This function is called periodically, during a Record session, to flush the
 *   accumulated data to disk.
 *
 *   @param[in]  masterConHandle		Master Context handle
 *
 *   @param[in]  bShouldBackup			XTRUE - should backup mit files
 *										XFALSE - should NOT backup mit files
 *										
 *   @return 	META_SUCCESS if data successfully written,
 *						     failure status if not
 */
/*===========================================================================*/
META_STATUS MetaMitFlushRecord	(META_CONTEXT			masterConHandle,
								 XBOOL					bShouldBackup);

/*===========================================================================*/
/** @brief Delete the index file
 *
 *   This function deletes the index file from the given directory.
 *
 *   @param[in]   directoryHandle    the handle of the directory which 
 *									 contains the MDI files to delete
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaMitDeleteFiles  (META_FILE_DIR    directoryHandle);


/*===========================================================================*/
/** @brief This will create a new Assignments Mblock, starting with the
 *			given assignment number.  This involves adding an entry in the 
 *			MIT table and creating the relevant assignments and values files
 *
 *   @param[in]  masterConHandle		Record Context number
 *   @param[in]  refreshPacketNum		Refresh packet number for this Mblock
 *   @param[in]  firstAssign			First assignment number in this mblock
 *   @param[in]  firstAssignFileOffset	Offset in values file of assignment of first assignment
 *   @param[in]  firstValFileOff		Offset in values file of value of first assignment
 *   @param[in]  attributes				Attributes for the new mblock
 *   @param[out]  pMblockHandle			The number of the new mblock
 *
 *   @return META_SUCCESS if Mblock created
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitCreateAssignMblock(
				META_CONTEXT			masterConHandle,
				META_PACKET_NUM			refreshPacketNum,
				META_ASSIGNMENT			firstAssign,
				META_FILE_OFF			firstAssignFileOffset,
				META_FILE_OFF			firstValFileOff,
				META_MBLOCK_NUM	   	   *pMblockNum);


/*===========================================================================*/
/** @brief This will create a new Index Mblock, starting with the
 *			given assignment number.  This involves adding an entry in the 
 *			MIT table and creating the relevant assignments and values files
 *
 *   @param[in]  masterConHandle		Record Context number
 *   @param[in]  firstIndEntry			First index entry in this mblock
 *   @param[in]  firstIndexFileOff		First index entry offset in this mblock
 *   @param[out]  pMblockHandle			The number of the new mblock
 *
 *   @return META_SUCCESS if Mblock created
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitCreateIndexMblock(	
				META_CONTEXT		masterConHandle,
				META_INDEX_NUM		firstIndEntry,
				META_FILE_OFF		firstIndexFileOff,
				META_MBLOCK_NUM	   *pMblockNum);


/*===========================================================================*/
/** @brief This will set the properties of the given Assignments mblock       
 *
 *   @param[in]  masterConHandle	Record Context number
 *   @param[in]  pMblock			The properties to set,
 * 									The mblock number parameter
 *									is a part of pMblock param.
 *
 *   @return META_SUCCESS if mblock properties set
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitSetAssignMblockProperties(
				META_CONTEXT					masterConHandle,
				const META_MIT_ASSIGN_MBLOCK   *pMblock);


/*===========================================================================*/
/** @brief This will set the properties of the given Index mblock       
 *
 *   @param[in]  masterConHandle	Record Context number
 *   @param[in]  pMblock			The properties to set,
 * 									The mblock number parameter
 *									is a part of pMblock param.
 *
 *   @return META_SUCCESS if mblock properties set
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitSetIndexMblockProperties(
				META_CONTEXT					masterConHandle,
				const META_MIT_INDEX_MBLOCK	   *pMblock);


/*===========================================================================*/
/** @brief This will return the last mblock of the MIT_ASSIGN_MBLOCKs. This is the
 *			last one that is in the MIT file whose attributes match the
 *			given attributes. 
 *
 *   @param[in]  masterConHandle	Record Context number
 *   @param[in]  positiveAttributes	Attributes which the mblock being returned
 *									must have (a 1 in the place means it must
 *									have the attribute, a 0 in the place means
 *									it doesn't need to have the attribute)
 *   @param[in]  negativeAttributes	Attributes which the mblock being returned
 *									must NOTE have (a 1 in the place means it 
 *									must NOT have the attribute, a 0 in the 
 *									place means it doesn't need to NOT have
 *									the attribute).
 *   @param[out]  pAssignMblock		The index mblock information will be updated
 *									in this struct.	
 *
 *   @return META_SUCCESS if Mblock was returned
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetLastAssignMblockByMaster(
				META_CONTEXT			masterConHandle,
				META_MIT_ATTRIBUTES		positiveAttributes,	
				META_MIT_ATTRIBUTES		negativeAttributes,	
				META_MIT_ASSIGN_MBLOCK *pAssignMblock);


/*===========================================================================*/
/** @brief This will return the last mblock of the MIT_ASSIGN_MBLOCKs. This is the
 *			last one that is in the MIT file whose attributes match the
 *			given attributes. 
 *
 *   @param[in]  playConHandle		Play Context number
 *   @param[in]  positiveAttributes	Attributes which the mblock being returned
 *									must have (a 1 in the place means it must
 *									have the attribute, a 0 in the place means
 *									it doesn't need to have the attribute)
 *   @param[in]  negativeAttributes	Attributes which the mblock being returned
 *									must NOTE have (a 1 in the place means it 
 *									must NOT have the attribute, a 0 in the 
 *									place means it doesn't need to NOT have
 *									the attribute).
 *   @param[out]  pAssignMblock		The index mblock information will be updated
 *									in this struct.	
 *
 *   @return META_SUCCESS if Mblock was returned
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetLastAssignMblock(
				META_CONTEXT			playConHandle,
				META_MIT_ATTRIBUTES		positiveAttributes,	
				META_MIT_ATTRIBUTES		negativeAttributes,	
				META_MIT_ASSIGN_MBLOCK *pAssignMblock);


/*===========================================================================*/
/** @brief This will return the last mblock of the MIT_INDEX_MBLOCKs. This is the
 *			last one that is in the MIT file whose attributes match the
 *			given attributes. 
 *
 *   @param[in]  masterConHandle	Record Context number
 *   @param[in]  positiveAttributes	Attributes which the mblock being returned
 *									must have (a 1 in the place means it must
 *									have the attribute, a 0 in the place means
 *									it doesn't need to have the attribute)
 *   @param[in]  negativeAttributes	Attributes which the mblock being returned
 *									must NOTE have (a 1 in the place means it 
 *									must NOT have the attribute, a 0 in the 
 *									place means it doesn't need to NOT have
 *									the attribute).
 *   @param[out]  pIndexMblock		The index mblock information will be updated
 *									in this struct.	
 *
 *   @return META_SUCCESS if Mblock was returned
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetLastIndexMblockByMaster(
				META_CONTEXT			masterConHandle,
				META_MIT_ATTRIBUTES		positiveAttributes,	
				META_MIT_ATTRIBUTES		negativeAttributes,	
				META_MIT_INDEX_MBLOCK  *pIndexMblock);


/*===========================================================================*/
/** @brief This will return the last mblock of the MIT_INDEX_MBLOCKs. This is the
 *			last one that is in the MIT file whose attributes match the
 *			given attributes. 
 *
 *   @param[in]  playConHandle		Play Context number
 *   @param[in]  positiveAttributes	Attributes which the mblock being returned
 *									must have (a 1 in the place means it must
 *									have the attribute, a 0 in the place means
 *									it doesn't need to have the attribute)
 *   @param[in]  negativeAttributes	Attributes which the mblock being returned
 *									must NOTE have (a 1 in the place means it 
 *									must NOT have the attribute, a 0 in the 
 *									place means it doesn't need to NOT have
 *									the attribute).
 *   @param[out]  pIndexMblock		The index mblock information will be updated
 *									in this struct.	
 *
 *   @return META_SUCCESS if Mblock was returned
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetLastIndexMblock(
				META_CONTEXT			playConHandle,
				META_MIT_ATTRIBUTES		positiveAttributes,	
				META_MIT_ATTRIBUTES		negativeAttributes,	
				META_MIT_INDEX_MBLOCK  *pIndexMblock);


/*===========================================================================*/
/** @brief This will return the last mblock of the MIT_ASSIGN_MBLOCKs. This is the
 *			first one that is in the MIT file whose attributes match the
 *			given attributes. 
 *
 *   @param[in]  masterConHandle	Master Context number
 *   @param[in]  positiveAttributes	Attributes which the mblock being returned
 *									must have (a 1 in the place means it must
 *									have the attribute, a 0 in the place means
 *									it doesn't need to have the attribute)
 *   @param[in]  negativeAttributes	Attributes which the mblock being returned
 *									must NOTE have (a 1 in the place means it 
 *									must NOT have the attribute, a 0 in the 
 *									place means it doesn't need to NOT have
 *									the attribute).
 *   @param[out]  pAssignMblock		The index mblock information will be updated
 *									in this struct.	
 *
 *   @return META_SUCCESS if Mblock created
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetFirstAssignMblockByMaster(
				META_CONTEXT			masterConHandle,
				META_MIT_ATTRIBUTES		positiveAttributes,	
				META_MIT_ATTRIBUTES		negativeAttributes,	
				META_MIT_ASSIGN_MBLOCK *pAssignMblock);


/*===========================================================================*/
/** @brief This will return the last mblock of the MIT_ASSIGN_MBLOCKs. This is the
 *			first one that is in the MIT file whose attributes match the
 *			given attributes. 
 *
 *   @param[in]  playConHandle		Play Context number
 *   @param[in]  positiveAttributes	Attributes which the mblock being returned
 *									must have (a 1 in the place means it must
 *									have the attribute, a 0 in the place means
 *									it doesn't need to have the attribute)
 *   @param[in]  negativeAttributes	Attributes which the mblock being returned
 *									must NOTE have (a 1 in the place means it 
 *									must NOT have the attribute, a 0 in the 
 *									place means it doesn't need to NOT have
 *									the attribute).
 *   @param[out]  pAssignMblock		The index mblock information will be updated
 *									in this struct.	
 *
 *   @return META_SUCCESS if Mblock created
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetFirstAssignMblock(
				META_CONTEXT			playConHandle,
				META_MIT_ATTRIBUTES		positiveAttributes,	
				META_MIT_ATTRIBUTES		negativeAttributes,	
				META_MIT_ASSIGN_MBLOCK *pAssignMblock);


/*===========================================================================*/
/** @brief This will return the last mblock of the MIT_INDEX_MBLOCKs. This is the
 *			first one that is in the MIT file whose attributes match the
 *			given attributes. 
 *
 *   @param[in]  masterConHandle	Master Context number
 *   @param[in]  positiveAttributes	Attributes which the mblock being returned
 *									must have (a 1 in the place means it must
 *									have the attribute, a 0 in the place means
 *									it doesn't need to have the attribute)
 *   @param[in]  negativeAttributes	Attributes which the mblock being returned
 *									must NOTE have (a 1 in the place means it 
 *									must NOT have the attribute, a 0 in the 
 *									place means it doesn't need to NOT have
 *									the attribute).
 *   @param[out]  pIndexMblock		The index mblock information will be updated
 *									in this struct.	
 *
 *   @return META_SUCCESS if Mblock created
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetFirstIndexMblockByMaster(
				META_CONTEXT			masterConHandle,
				META_MIT_ATTRIBUTES		positiveAttributes,	
				META_MIT_ATTRIBUTES		negativeAttributes,	
				META_MIT_INDEX_MBLOCK  *pIndexMblock);


/*===========================================================================*/
/** @brief This will return the last mblock of the MIT_INDEX_MBLOCKs. This is the
 *			first one that is in the MIT file whose attributes match the
 *			given attributes. 
 *
 *   @param[in]  playConHandle		Play Context number
 *   @param[in]  positiveAttributes	Attributes which the mblock being returned
 *									must have (a 1 in the place means it must
 *									have the attribute, a 0 in the place means
 *									it doesn't need to have the attribute)
 *   @param[in]  negativeAttributes	Attributes which the mblock being returned
 *									must NOTE have (a 1 in the place means it 
 *									must NOT have the attribute, a 0 in the 
 *									place means it doesn't need to NOT have
 *									the attribute).
 *   @param[out]  pIndexMblock		The index mblock information will be updated
 *									in this struct.	
 *
 *   @return META_SUCCESS if Mblock created
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetFirstIndexMblock(
				META_CONTEXT			playConHandle,
				META_MIT_ATTRIBUTES		positiveAttributes,	
				META_MIT_ATTRIBUTES		negativeAttributes,	
				META_MIT_INDEX_MBLOCK  *pIndexMblock);


/*===========================================================================*/
/** @brief This will get the assignment Mblock for a given byte offset.
 *
 *   @param[in]  masterConHandle	Record Context number
 *   @param[in]  byteOffset			The byte offset whose mblock is requested   
 *   @param[out]  pAssignMblock		The properties of the given mblock
 *
 *   @return META_SUCCESS if mblock was found
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetAssignMblockByOffsetByMaster(
				META_CONTEXT				masterConHandle,
				META_FILE_OFF				assignByteOffset,
				META_MIT_ASSIGN_MBLOCK 	   *pAssignMblock);


/*===========================================================================*/
/** @brief This will get the assignment Mblock for a given byte offset.
 *
 *   @param[in]  playConHandle		Play Context number
 *   @param[in]  byteOffset			The byte offset whose mblock is requested   
 *   @param[out]  pAssignMblock		The properties of the given mblock
 *
 *   @return META_SUCCESS if mblock was found
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetAssignMblockByOffset(
				META_CONTEXT				playConHandle,
				META_FILE_OFF				assignByteOffset,
				META_MIT_ASSIGN_MBLOCK 	   *pAssignMblock);


/*===========================================================================*/
/** @brief This will get the assignment Mblock for a given byte offset in the values file.
 *
 *   @param[in]  masterConHandle	Record Context number
 *   @param[in]  byteOffset			The byte offset whose mblock is requested   
 *   @param[out]  pAssignMblock		The properties of the given mblock
 *
 *   @return META_SUCCESS if mblock was found
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetAssignMblockByValueOffsetByMaster(
				META_CONTEXT				masterConHandle,
				META_FILE_OFF				valueByteOffset,
				META_MIT_ASSIGN_MBLOCK 	   *pAssignMblock);


/*===========================================================================*/
/** @brief This will get the assignment Mblock for a given byte offset in the values file.
 *
 *   @param[in]  playConHandle		Play Context number
 *   @param[in]  byteOffset			The byte offset whose mblock is requested   
 *   @param[out]  pAssignMblock		The properties of the given mblock
 *
 *   @return META_SUCCESS if mblock was found
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetAssignMblockByValueOffset(
				META_CONTEXT				playConHandle,
				META_FILE_OFF				valueByteOffset,
				META_MIT_ASSIGN_MBLOCK 	   *pAssignMblock);


/*===========================================================================*/
/** @brief This will get the assignment Mblock for a given packet number.
 *
 *   @param[in]  playConHandle		Play Context number
 *   @param[in]  packetNum			The packet number whose mblock is requested
 *   @param[out]  pAssignMblock		The properties of the given mblock
 *
 *   @return META_SUCCESS if mblock was found
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetAssignMblockByPacket(
				META_CONTEXT				playConHandle,
				META_PACKET_NUM 			packetNum,
				META_MIT_ASSIGN_MBLOCK 	   *pAssignMblock);


/*===========================================================================*/
/** @brief This will get the assignment Mblock for a given mblock number.
 *
 *   @param[in]  playConHandle		Play Context number
 *   @param[in]  mblockNum			The mblock number whose mblock information is requested
 *   @param[out]  pAssignMblock		The properties of the given mblock
 *
 *   @return META_SUCCESS if mblock was found
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetAssignMblock (
				META_CONTEXT				playConHandle,
				META_MBLOCK_NUM 			mblockNum,
				META_MIT_ASSIGN_MBLOCK 	   *pAssignMblock);


/*===========================================================================*/
/** @brief This will get the NEXT assignment Mblock for a given mblock number.
 *
 *   @param[in]  playConHandle		Play Context number
 *   @param[in]  mblockNum			The mblock number whose next mblock information is requested
 *   @param[in]  positiveAttributes	Attributes which the mblock being returned
 *									must have (a 1 in the place means it must
 *									have the attribute, a 0 in the place means
 *									it doesn't need to have the attribute)
 *   @param[in]  negativeAttributes	Attributes which the mblock being returned
 *									must NOTE have (a 1 in the place means it 
 *									must NOT have the attribute, a 0 in the 
 *									place means it doesn't need to NOT have
 *									the attribute).
 *   @param[out]  pNextAssignMblock	The properties of the given mblock
 *
 *   @return META_SUCCESS if no error occur.
 * 			In case mblock wasn't found, mblockNum field in pNextAssignMblock
 *			will be set to META_INVALID_MBLOCK_NUM
 *
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetNextAssignMblock (
				META_CONTEXT				playConHandle,
				META_MBLOCK_NUM 			curMblockNum,
				META_MIT_ATTRIBUTES 		positiveAttributes,
				META_MIT_ATTRIBUTES 		negativeAttributes,
				META_MIT_ASSIGN_MBLOCK 	   *pNextAssignMblock);


/*===========================================================================*/
/** @brief This will get the NEXT assignment Mblock for a given mblock number.
 *
 *   @param[in]  masterConHandle	Master Context number
 *   @param[in]  mblockNum			The mblock number whose next mblock information is requested
 *   @param[in]  positiveAttributes	Attributes which the mblock being returned
 *									must have (a 1 in the place means it must
 *									have the attribute, a 0 in the place means
 *									it doesn't need to have the attribute)
 *   @param[in]  negativeAttributes	Attributes which the mblock being returned
 *									must NOTE have (a 1 in the place means it 
 *									must NOT have the attribute, a 0 in the 
 *									place means it doesn't need to NOT have
 *									the attribute).
 *   @param[out]  pNextAssignMblock	The properties of the given mblock
 *
 *   @return META_SUCCESS if no error occur.
 * 			In case mblock wasn't found, mblockNum field in pNextAssignMblock
 *			will be set to META_INVALID_MBLOCK_NUM
 *
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetNextAssignMblockByMaster  (
				META_CONTEXT				masterConHandle,
				META_MBLOCK_NUM 			curMblockNum,
				META_MIT_ATTRIBUTES 		positiveAttributes,
				META_MIT_ATTRIBUTES 		negativeAttributes,
				META_MIT_ASSIGN_MBLOCK 	   *pNextAssignMblock);


/*===========================================================================*/
/** @brief This will get the PREV assignment Mblock for a given mblock number.
 *
 *   @param[in]  playConHandle		Play Context number
 *   @param[in]  mblockNum			The mblock number whose prev mblock information is requested
 *   @param[in]  positiveAttributes	Attributes which the mblock being returned
 *									must have (a 1 in the place means it must
 *									have the attribute, a 0 in the place means
 *									it doesn't need to have the attribute)
 *   @param[in]  negativeAttributes	Attributes which the mblock being returned
 *									must NOTE have (a 1 in the place means it 
 *									must NOT have the attribute, a 0 in the 
 *									place means it doesn't need to NOT have
 *									the attribute).
 *   @param[out]  pPrevAssignMblock	The properties of the given mblock
 *
 *   @return META_SUCCESS if no error occur.
 * 			In case mblock wasn't found, mblockNum field in pPrevAssignMblock
 *			will be set to META_INVALID_MBLOCK_NUM
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetPrevAssignMblock (
				META_CONTEXT				playConHandle,
				META_MBLOCK_NUM 			curMblockNum,
				META_MIT_ATTRIBUTES 		positiveAttributes,
				META_MIT_ATTRIBUTES 		negativeAttributes,
				META_MIT_ASSIGN_MBLOCK 	   *pPrevAssignMblock);


/*===========================================================================*/
/** @brief This will get the PREV assignment Mblock for a given mblock number.
 *
 *   @param[in]  masterConHandle	Master Context number
 *   @param[in]  mblockNum			The mblock number whose prev mblock information is requested
 *   @param[in]  positiveAttributes	Attributes which the mblock being returned
 *									must have (a 1 in the place means it must
 *									have the attribute, a 0 in the place means
 *									it doesn't need to have the attribute)
 *   @param[in]  negativeAttributes	Attributes which the mblock being returned
 *									must NOTE have (a 1 in the place means it 
 *									must NOT have the attribute, a 0 in the 
 *									place means it doesn't need to NOT have
 *									the attribute).
 *   @param[out]  pPrevAssignMblock	The properties of the given mblock
 *
 *   @return META_SUCCESS if no error occur.
 * 			In case mblock wasn't found, mblockNum field in pPrevAssignMblock
 *			will be set to META_INVALID_MBLOCK_NUM
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetPrevAssignMblockByMaster (
				META_CONTEXT				masterConHandle,
				META_MBLOCK_NUM 			curMblockNum,
				META_MIT_ATTRIBUTES 		positiveAttributes,
				META_MIT_ATTRIBUTES 		negativeAttributes,
				META_MIT_ASSIGN_MBLOCK 	   *pPrevAssignMblock);


/*===========================================================================*/
/** @brief This will get the index Mblock for a given byte offset.
 *
 *   @param[in]  masterConHandle	Record Context number
 *   @param[in]  byteOffset			The byte offset whose mblock is requested   
 *   @param[out]  pIndexMblock		The properties of the given mblock
 *
 *   @return META_SUCCESS if mblock was found
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetIndexMblockByOffsetByMaster(
				META_CONTEXT				masterConHandle,
				META_FILE_OFF				byteOffset,
				META_MIT_INDEX_MBLOCK 	   *pIndexMblock);


/*===========================================================================*/
/** @brief This will get the index Mblock for a given byte offset.
 *
 *   @param[in]  playConHandle		Play Context number
 *   @param[in]  byteOffset			The byte offset whose mblock is requested   
 *   @param[out]  pIndexMblock		The properties of the given mblock
 *
 *   @return META_SUCCESS if mblock was found
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetIndexMblockByOffset(
				META_CONTEXT				playConHandle,
				META_FILE_OFF				byteOffset,
				META_MIT_INDEX_MBLOCK 	   *pIndexMblock);


/*===========================================================================*/
/** @brief This will get the index Mblock for a given packet number.
 *
 *   @param[in]  playConHandle		Play Context number
 *   @param[in]  packetNum			The packet number whose mblock is requested   
 *   @param[out]  pIndexMblock		The properties of the given mblock
 *									In case that packet numer located
 *									BETWEEN Mblocks, the Mblock BEFORE 
 * 									the packetNum will be returned,
 *									and the client needs to consider it
 *
 *   @return META_SUCCESS if mblock was found
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetIndexMblockByPacket(
				META_CONTEXT				playConHandle,
				META_PACKET_NUM				packetNum,
				META_MIT_INDEX_MBLOCK 	   *pIndexMblock);


/*===========================================================================*/
/** @brief This will get the index Mblock for a given time value.
 *
 *   @param[in]  playConHandle		Play Context number
 *   @param[in]  packetNum			The time value whose mblock is requested   
 *   @param[out]  pIndexMblock		The properties of the given mblock
 *									In case that time value located
 *									BETWEEN Mblocks, the Mblock BEFORE 
 * 									the time value will be returned,
 *									and the client needs to consider it
 *
 *   @return META_SUCCESS if mblock was found
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetIndexMblockByTime(
				META_CONTEXT				playConHandle,
				META_TIME					searchTime,
				META_MIT_INDEX_MBLOCK	   *pIndexMblock);


/*===========================================================================*/
/** @brief This will get the index Mblock for a given mblock number.
 *
 *   @param[in]  playConHandle		Play Context number
 *   @param[in]  mblockNum			The mblock number whose mblock information is requested
 *   @param[out]  pIndexMblock		The properties of the given mblock
 *
 *   @return META_SUCCESS if mblock was found
 *						failure status if not
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetIndexMblock (
				META_CONTEXT				playConHandle,
				META_MBLOCK_NUM 			mblockNum,
				META_MIT_INDEX_MBLOCK 	   *pIndexMblock);


/*===========================================================================*/
/** @brief This will get the NEXT index Mblock for a given mblock number.
 *
 *   @param[in]  playConHandle		Play Context number
 *   @param[in]  mblockNum			The mblock number whose next mblock information is requested
 *   @param[in]  positiveAttributes	Attributes which the mblock being returned
 *									must have (a 1 in the place means it must
 *									have the attribute, a 0 in the place means
 *									it doesn't need to have the attribute)
 *   @param[in]  negativeAttributes	Attributes which the mblock being returned
 *									must NOTE have (a 1 in the place means it 
 *									must NOT have the attribute, a 0 in the 
 *									place means it doesn't need to NOT have
 *									the attribute).
 *   @param[out]  pNextIndMblock	The properties of the given mblock
 *
 *   @return META_SUCCESS if no error occur.
 * 			In case mblock wasn't found, mblockNum field in pNextIndMblock
 *			will be set to META_INVALID_MBLOCK_NUM
 *
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetNextIndexMblock (
				META_CONTEXT				playConHandle,
				META_MBLOCK_NUM				curMblockNum,
				META_MIT_ATTRIBUTES 		positiveAttributes,
				META_MIT_ATTRIBUTES 		negativeAttributes,
				META_MIT_INDEX_MBLOCK 	   *pNextIndMblock);


/*===========================================================================*/
/** @brief This will get the PREV index Mblock for a given mblock number.
 *
 *   @param[in]  masterConHandle	Master Context number
 *   @param[in]  mblockNum			The mblock number whose prev mblock information is requested
 *   @param[in]  positiveAttributes	Attributes which the mblock being returned
 *									must have (a 1 in the place means it must
 *									have the attribute, a 0 in the place means
 *									it doesn't need to have the attribute)
 *   @param[in]  negativeAttributes	Attributes which the mblock being returned
 *									must NOTE have (a 1 in the place means it 
 *									must NOT have the attribute, a 0 in the 
 *									place means it doesn't need to NOT have
 *									the attribute).
 *   @param[out]  pPrevIndMblock	The properties of the given mblock
 *
 *   @return META_SUCCESS if no error occur.
 * 			In case mblock wasn't found, mblockNum field in pPrevIndMblock
 *			will be set to META_INVALID_MBLOCK_NUM
 *
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetNextIndexMblockByMaster (
				META_CONTEXT				masterConHandle,
				META_MBLOCK_NUM 			curMblockNum,
				META_MIT_ATTRIBUTES 		positiveAttributes,
				META_MIT_ATTRIBUTES 		negativeAttributes,
				META_MIT_INDEX_MBLOCK 	   *pNextIndMblock);


/*===========================================================================*/
/** @brief This will get the PREV index Mblock for a given mblock number.
 *
 *   @param[in]  playConHandle		Play Context number
 *   @param[in]  mblockNum			The mblock number whose prev mblock information is requested
 *   @param[in]  positiveAttributes	Attributes which the mblock being returned
 *									must have (a 1 in the place means it must
 *									have the attribute, a 0 in the place means
 *									it doesn't need to have the attribute)
 *   @param[in]  negativeAttributes	Attributes which the mblock being returned
 *									must NOTE have (a 1 in the place means it 
 *									must NOT have the attribute, a 0 in the 
 *									place means it doesn't need to NOT have
 *									the attribute).
 *   @param[out]  pPrevIndMblock	The properties of the given mblock
 *
 *   @return META_SUCCESS if no error occur.
 * 			In case mblock wasn't found, mblockNum field in pPrevIndMblock
 *			will be set to META_INVALID_MBLOCK_NUM
 *
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetPrevIndexMblock (
				META_CONTEXT				playConHandle,
				META_MBLOCK_NUM 			curMblockNum,
				META_MIT_ATTRIBUTES 		positiveAttributes,
				META_MIT_ATTRIBUTES 		negativeAttributes,
				META_MIT_INDEX_MBLOCK 	   *pPrevIndMblock);


/*===========================================================================*/
/** @brief This will get the PREV index Mblock for a given mblock number.
 *
 *   @param[in]  masterConHandle	Master Context number
 *   @param[in]  mblockNum			The mblock number whose prev mblock information is requested
 *   @param[in]  positiveAttributes	Attributes which the mblock being returned
 *									must have (a 1 in the place means it must
 *									have the attribute, a 0 in the place means
 *									it doesn't need to have the attribute)
 *   @param[in]  negativeAttributes	Attributes which the mblock being returned
 *									must NOTE have (a 1 in the place means it 
 *									must NOT have the attribute, a 0 in the 
 *									place means it doesn't need to NOT have
 *									the attribute).
 *   @param[out]  pPrevIndMblock	The properties of the given mblock
 *
 *   @return META_SUCCESS if no error occur.
 * 			In case mblock wasn't found, mblockNum field in pPrevIndMblock
 *			will be set to META_INVALID_MBLOCK_NUM
 *
 */ 
/*===========================================================================*/
META_STATUS MetaMitGetPrevIndexMblockByMaster (
				META_CONTEXT				masterConHandle,
				META_MBLOCK_NUM 			curMblockNum,
				META_MIT_ATTRIBUTES 		positiveAttributes,
				META_MIT_ATTRIBUTES 		negativeAttributes,
				META_MIT_INDEX_MBLOCK 	   *pPrevIndMblock);


/*===========================================================================*/
/** @brief This will give the first offset in the file according to the
 *		   context buffer
 *
 *   @param[in]  contextBuffer		The context Buffer, either
 *									META_ASSIGNMENTS_FILE or META_VALUES_FILE
 *   @param[in]  pAssignMblock		The mblock properties
 *
 *   @return META_FILE_OFF the required offset
 */ 
/*===========================================================================*/
META_FILE_OFF  MetaMitGetFirstOffsetInAssignMblock(
				   META_CONTEXT_FILE				contextBuffer,
				   const META_MIT_ASSIGN_MBLOCK	   *pAssignMblock);


/*===========================================================================*/
/** @brief This will give the last offset in the file according to the
 *		   context buffer
 *
 *   @param[in]  contextBuffer		The context Buffer, either
 *									META_ASSIGNMENTS_FILE or META_VALUES_FILE
 *   @param[in]  pAssignMblock		The mblock properties
 *
 *   @return META_FILE_OFF the required offset
 */ 
/*===========================================================================*/
META_FILE_OFF  MetaMitGetLastOffsetInAssignMblock(
				   META_CONTEXT_FILE				contextBuffer,
				   const META_MIT_ASSIGN_MBLOCK	   *pAssignMblock);


/*===========================================================================*/
/** @brief This will give the minimum MBlock duration in Milli
 *
 *   @param[out]  pMblockDuration		The MBlock duration in milli
 *
 *   @return META_SUCCESS for success
 *		    META_FAILURE if duration is zero.
 */
/*===========================================================================*/
META_STATUS MetaMitGetMblockDuration(XULONG *pMblockDuration);


/*===========================================================================*/
/** @brief This will give the last offset in the file according to the
 *		   context buffer
 *
 *   @param[in]  contextBuffer		The context Buffer, either
 *									META_ASSIGNMENTS_FILE or META_VALUES_FILE
 *   @param[in]  pAssignMblock		The mblock properties
 *
 *   @return META_FILE_OFF the required offset
 */ 
/*===========================================================================*/
META_FILE_OFF  MetaMitGetLastOffsetInAssignMblock(
								META_CONTEXT_FILE				contextBuffer,
								const META_MIT_ASSIGN_MBLOCK   *pAssignMblock);


/*===========================================================================*/
/** @brief This will give the mblock number of the last assign mblock
 *
 *   @param[in]  playConHandle		The handle of the play context
 *   @param[in]  contextBuffer		The context Buffer, either
 *									META_ASSIGNMENTS_FILE or META_VALUES_FILE or META_INDEX_FILE
 *   @param[out]  pLastMblockNum	The number of the last mblock
 *
 *   @return META_SUCCESS if all is ok; error status otherwise
 */ 
/*===========================================================================*/
META_STATUS  MetaMitGetLastMblockNum(
								META_CONTEXT					playConHandle,
								META_CONTEXT_FILE				contextBuffer,
								META_MBLOCK_NUM   				*pLastMblockNum);

/******************** TEST FUNCTIONS ******************************************/
#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief Print information about a play context
 *
 *   Print information about a play context
 *   
 *	 This function shows the current status of a context.
 *
 *   @param[in]  playConHandle	Play Context number
 *   @param[in]  fullStat		indicates how much status info to print
 *   @return META_SUCCESS 
 *		
 */
/*===========================================================================*/
META_STATUS MetaMitPlayContextStat	(META_CONTEXT		playConHandle,
					 int				fullStat);
#endif

/*===========================================================================*/
/** @brief Get the minimum duration of mblock in millisec.
 *
 *   Get the mblock min duration according to config file.
 *
 *   @param[out] pMblockDuration   Returned mblock duration in milli
 *   @return     META_SUCCESS 
 *		
 */
/*===========================================================================*/
META_STATUS MetaMitGetMblockDuration(XULONG *pMblockDuration);

#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief Print information about a record context
 *
 *   Print information about a record context
 *
 *	 This function shows the current status of a context.
 *
 *   @param[in]  masterConHandle	Record Context number
 *   @param[in]  fullStat			indicates how much status info to print
 *   @return META_SUCCESS 
 *		
 */
/*===========================================================================*/
META_STATUS MetaMitRecordContextStat	(META_CONTEXT		masterConHandle,
					 int				fullStat);
#endif

/** @} 
    * End of group belonging
    */

#endif

