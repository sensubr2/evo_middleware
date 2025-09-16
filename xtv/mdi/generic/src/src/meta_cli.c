/******************************************************************************
 *
 * meta_cli.c -- XTV Services (Metadata) client stubs
 *
 * This file contains stubs for extracted functions not relevant on client in network
 * environment.
 *
 * Copyright (C) 2005 NDS.  All rights reserved.
 *
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#define FILE_NAME			"meta_cli.c"

static const char *helloString		= FILE_NAME;

#include "porting.h"
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_var.h"
#include "meta_ind.h"

/********************************************************************************
  META_BUF stubs
*********************************************************************************/

META_STATUS MetaBufPlayContextStat	(META_CONTEXT		playConHandle,
								 int				fullStat)
{
	return(META_SUCCESS);
}

META_STATUS MetaOpenPlayBuffer	(META_CONTEXT			playConHandle,
								 META_CONTEXT_FILE		contextBuffer,
								 META_BUFFER_OFF		bufferWidth,
								 XBOOL					bMaxWidth,
								 META_FILE_OFF		   *pBaseOffset,
								 META_FILE_OFF		   *pEndOffset)
{
	return(META_SUCCESS);
}

META_STATUS MetaClosePlayBuffer	(META_CONTEXT			playConHandle,
								 META_CONTEXT_FILE		contextBuffer)
{
	return(META_SUCCESS);
}

/********************************************************************************
  META_FIL stubs
*********************************************************************************/
#if 0
META_STATUS MetaFilesGetMasterContext	(META_FILE_DIR			directoryHandle,
										 META_CONTEXT		   *pMasterConHandle)
{
}

META_STATUS MetaFilesMasterOpenOld	(META_CONTEXT			masterConHandle,
								 META_FILE_DIR			directoryHandle)
{
}

META_STATUS MetaFilesMasterClose	(META_CONTEXT		masterConHandle)
{
}

META_STATUS MetaFilesPlayOpenOld	(META_CONTEXT			playConHandle)
{
//	add meat here;
}

META_STATUS MetaFilesPlayClose	(META_CONTEXT		playConHandle)
{
}


META_STATUS MetaFilPlayContextStat	(META_CONTEXT		playConHandle,
								 int				fullStat)
{
	return(META_SUCCESS);
}
#endif

/********************************************************************************
  META_VAR stubs
*********************************************************************************/

META_STATUS MetaGetGroupHandle	(META_CONTEXT			contextHandle,
								 META_NAME_LENGTH		nameLength,
								 const char			   *groupName,
								 META_GROUP				parentGroup,
								 META_GROUP			   *pGroupHandle)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}

META_STATUS MetaRegGroupAssignNotify	(META_CONTEXT			contextHandle,
										 META_GROUP				groupHandle,
										 META_FN_ASSIGN_NOTIFY	fnAssignNotify)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}

META_STATUS MetaGetVariableName	(META_CONTEXT			contextHandle,
								 META_VARIABLE			variableHandle,
								 META_NAME_LENGTH		bufferLength,
								 char				   *nameBuffer,
								 META_NAME_LENGTH	   *pNameLength)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}

META_STATUS MetaGetAssignPacket	(META_CONTEXT			contextHandle,
								 META_ASSIGNMENT		assignHandle,
								 META_PACKET_NUM	   *pAssignPacket)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}

META_STATUS MetaGetAssignValue	(META_CONTEXT			contextHandle,
								 META_ASSIGNMENT		assignHandle,
								 META_VALUE_LENGTH		bufferLength,
								 void				   *valueBuffer,
								 META_VALUE_LENGTH	   *pValueLength)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}

META_STATUS MetaVarSetPlayPacket	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM		packetNumber)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}

META_STATUS MetaGetVariableHandle	(META_CONTEXT			contextHandle,
									 META_NAME_LENGTH		nameLength,
									 const char			   *variableName,
									 META_GROUP				parentGroup,
									 META_VARIABLE		   *pVariableHandle)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}

META_STATUS MetaRegVariableAssignNotify	(META_CONTEXT			contextHandle,
										 META_VARIABLE			variableHandle,
										 META_FN_ASSIGN_NOTIFY	fnAssignNotify)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}

META_STATUS MetaVariableCurrentAssign	(META_CONTEXT			contextHandle,
										 META_VARIABLE			variableHandle,
										 META_ASSIGNMENT	   *pAssignHandle)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}

META_STATUS MetaVariablePreviousAssign	(META_CONTEXT			contextHandle,
										 META_ASSIGNMENT		assignHandle,
										 META_ASSIGNMENT	   *pPrevAssignHandle)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}

META_STATUS MetaVariableNextAssign	(META_CONTEXT			contextHandle,
									 META_ASSIGNMENT		assignHandle,
									 META_ASSIGNMENT	   *pNextAssignHandle)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}

META_STATUS MetaVarOpenPlay	(META_CONTEXT			contextHandle,
							 META_FILE_OFF			descFileOffset,
							 META_FILE_OFF			descFileEnd,
							 META_ASSIGNMENT		assignWinWid,
							 META_BUFFER_OFF		valueWinWid,
							 XBOOL					bConvertOnly,
							 META_FILE_OFF		   *pDescEndOffset)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}

META_STATUS MetaVarClosePlay	(META_CONTEXT			contextHandle)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}

META_STATUS MetaVarPlayContextStat	(META_CONTEXT		playConHandle,
									 int				fullStat)
{
	return(META_SUCCESS);
}

/********************************************************************************
  META_IND stubs
*********************************************************************************/

META_STATUS MetaIndexOpenPlay	(META_CONTEXT			playConHandle,
								 META_FILE_OFF			descFileOffset,
								 META_FILE_OFF			descFileEnd,
								 META_INDEX_NUM			bufferEntries)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}


META_STATUS MetaIndexClosePlay	(META_CONTEXT			playConHandle)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}

META_STATUS MetaIndexGetTime	(META_CONTEXT			playConHandle,
								 META_PACKET_NUM		offset,
								 META_TIME			   *pTime)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}
META_STATUS MetaIndexPlayContextStat	(META_CONTEXT		playConHandle,
									 int				fullStat)
{
	return(META_SUCCESS);
}



/*****************/
#if 0




META_STATUS MetaDefineGroup	(META_CONTEXT			contextHandle,
							 META_NAME_LENGTH		nameLength,
							 const char			   *groupName,
							 META_GROUP				parentGroup,
							 META_GROUP			   *pDefinedGroup)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}



META_STATUS MetaDefineVariable	(META_CONTEXT			contextHandle,
								 META_NAME_LENGTH		nameLength,
								 const char			   *variableName,
								 META_GROUP				parentGroup,
								 META_VARIABLE		   *pDefinedVariable)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}

META_STATUS MetaAssignValueByPacket	(META_CONTEXT			contextHandle,
									 META_VARIABLE			variableHandle,
									 META_VALUE_LENGTH		valueLength,
									 const void			   *pValue,
									 META_PACKET_NUM		assignPacket,
									 META_STORE_POLICY		storePolicy)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}



META_STATUS MetaIndexGetTimeByMaster	(META_CONTEXT			masterConHandle,
								 META_PACKET_NUM		offset,
								 META_TIME			   *pTime)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}


META_STATUS MetaIndexGetOffset	(META_CONTEXT			playConHandle,
								 META_TIME				time,
								 META_PACKET_NUM	   *pOffset)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}

META_STATUS MetaIndexGetEntryByTimeType	(META_CONTEXT			playConHandle, 
										 META_TIME				time,
										 META_ENTRY_TYPE        type,
    									 META_ENTRY		       *pEntry)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}

META_STATUS MetaIndexGetNextEntries		(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		offset,
										 unsigned int			requestedCount,
										 META_ENTRY_TYPE        type,
										 META_ENTRY				*pEntryArray,
										 unsigned int			*pReturnedCount)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}

META_STATUS MetaIndexGetPreviousEntries	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		offset,
										 unsigned int			requestedCount,
										 META_ENTRY_TYPE        type,
										 META_ENTRY				*pEntryArray,
										 unsigned int			*pReturnedCount)
{
	return(META_FAIL_NO_CLIENT_SUPPORT);
}
















#endif


