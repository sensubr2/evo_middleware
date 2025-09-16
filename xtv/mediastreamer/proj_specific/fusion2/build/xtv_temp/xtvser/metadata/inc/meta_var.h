/*******************************************************************************
 *
 * meta_var.h -- Meta Manager Variables include file
 *
 * This file contains definitions for access to the XTV Meta Data Variables API,
 * from within the Meta Manager.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 15-06-04 16:34 $
 *					 $Revision: 30 $
 *
 ******************************************************************************/


/******************** TYPE DEFINITIONS ****************************************/

typedef	XUSHORT				META_GROUP_OR_VAR;	/* Group/Variable handle	*/
typedef	META_GROUP_OR_VAR	META_GROUP;			/* Group handle				*/
typedef	META_GROUP_OR_VAR	META_VARIABLE;		/* Variable handle			*/

typedef	XULONG				META_ASSIGNMENT;	/* Assignment handle		*/
#define META_MAX_ASSIGN		0xffffffffUL		/* limit for handle			*/

typedef	XUSHORT				META_GROUP_LEVEL;	/* Group level				*/

typedef	XULONG				META_NAME_BLOCK_OFF; /* offset within name blk	*/

/*
  The following are defined as "XULONG", for convenience in specifying
  lengths via strlen() and other functions.  Internally, the items may be stored
  in smaller fields, and the values of the lengths must be checked accordingly.
 */
typedef	XULONG				META_NAME_LENGTH;	/* Group/Variable name len	*/
typedef	XULONG				META_VALUE_LENGTH;	/* Assignment Value length	*/

typedef void (*META_FN_ASSIGN_NOTIFY)	(META_CONTEXT			contextHandle,
										 META_VARIABLE			variableHandle,
										 META_ASSIGNMENT		assignHandle);

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaVarInit	(META_GROUP				maxGroups,
						 META_VARIABLE			maxVars,
						 META_NAME_BLOCK_OFF	nameBlockLen,
						 unsigned int		   *pDescLength,
						 unsigned int		   *pFlushMaxLength);

META_STATUS MetaVarOpenRecord	(META_CONTEXT			contextHandle,
								 META_FILE_OFF			descFileOffset,
								 META_FILE_OFF			flushFileOffset,
								 META_GROUP_LEVEL		groupLevels,
								 META_GROUP				maxGroups,
								 META_VARIABLE			maxVars,
								 META_NAME_BLOCK_OFF	nameBlockLen,
								 META_ASSIGNMENT		assignBufWid,
								 META_ASSIGNMENT		assignWinWid,
								 META_BUFFER_OFF		valueWinWid,
								 const char			   *versionId);

META_STATUS MetaVarOpenAppend	(META_CONTEXT			contextHandle,
								 META_FILE_OFF			descFileOffset,
								 META_FILE_OFF			descFileEnd,
								 META_ASSIGNMENT		assignBufWid,
								 META_ASSIGNMENT		assignWinWid,
								 META_BUFFER_OFF		valueWinWid,
								 META_PACKET_NUM		initialPacketNum,
								 META_FILE_OFF		   *pDescEndOffset);

META_STATUS MetaVarOpenPlay	(META_CONTEXT			contextHandle,
							 META_FILE_OFF			descFileOffset,
							 META_FILE_OFF			descFileEnd,
							 META_ASSIGNMENT		assignWinWid,
							 META_BUFFER_OFF		valueWinWid,
							 META_FILE_OFF		   *pDescEndOffset);

META_STATUS MetaVarDivideRecord	(META_CONTEXT			sourceContext,
								 META_CONTEXT			destContext,
								 META_PACKET_NUM		sourcePacket,
								 META_FILE_OFF			descFileOffset);

META_STATUS MetaVarOpenConversion	(META_CONTEXT			contextHandle,
									 META_FILE_OFF			descFileOffset,
									 META_FILE_OFF			descFileEnd,
									 META_ASSIGNMENT		assignBufWid,
									 META_ASSIGNMENT		assignWinWid,
									 META_BUFFER_OFF		valueWinWid,
									 META_FILE_OFF		   *pDescEndOffset);

META_STATUS MetaVarCutRecordStart	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM		packetNumber,
									 int					cutFiles);

META_STATUS MetaVarFlushRecord	(META_CONTEXT			contextHandle);

META_STATUS MetaVarCloseRecord	(META_CONTEXT			contextHandle);

META_STATUS MetaVarClosePlay	(META_CONTEXT			contextHandle);

META_STATUS MetaVarCloseConversion	(META_CONTEXT			contextHandle,
									 META_STATUS			conversionStatus);

META_STATUS MetaDefineGroup	(META_CONTEXT			contextHandle,
							 META_NAME_LENGTH		nameLength,
							 const char			   *groupName,
							 META_GROUP				parentGroup,
							 META_GROUP			   *pDefinedGroup);

META_STATUS MetaGetGroupHandle	(META_CONTEXT			contextHandle,
								 META_NAME_LENGTH		nameLength,
								 const char			   *groupName,
								 META_GROUP				parentGroup,
								 META_GROUP			   *pGroupHandle);

META_STATUS MetaDefineVariable	(META_CONTEXT			contextHandle,
								 META_NAME_LENGTH		nameLength,
								 const char			   *variableName,
								 META_GROUP				parentGroup,
								 META_VARIABLE		   *pDefinedVariable);

META_STATUS MetaGetVariableHandle	(META_CONTEXT			contextHandle,
									 META_NAME_LENGTH		nameLength,
									 const char			   *variableName,
									 META_GROUP				parentGroup,
									 META_VARIABLE		   *pVariableHandle);

META_STATUS MetaGetGroupParent	(META_CONTEXT			contextHandle,
								 META_GROUP				groupHandle,
								 META_GROUP			   *pParentGroupHandle);

META_STATUS MetaGetVariableParent	(META_CONTEXT			contextHandle,
									 META_VARIABLE			variableHandle,
									 META_GROUP			   *pParentGroupHandle);

META_STATUS MetaGetGroupName	(META_CONTEXT			contextHandle,
								 META_GROUP				groupHandle,
								 META_NAME_LENGTH		bufferLength,
								 char				   *nameBuffer,
								 META_NAME_LENGTH	   *pNameLength);

META_STATUS MetaGetVariableName	(META_CONTEXT			contextHandle,
								 META_VARIABLE			variableHandle,
								 META_NAME_LENGTH		bufferLength,
								 char				   *nameBuffer,
								 META_NAME_LENGTH	   *pNameLength);

META_STATUS MetaRegGroupAssignNotify	(META_CONTEXT			contextHandle,
										 META_GROUP				groupHandle,
										 META_FN_ASSIGN_NOTIFY	fnAssignNotify);

META_STATUS MetaRegVariableAssignNotify	(META_CONTEXT			contextHandle,
										 META_VARIABLE			variableHandle,
										 META_FN_ASSIGN_NOTIFY	fnAssignNotify);

META_STATUS MetaAssignValueByTime	(META_CONTEXT			contextHandle,
									 META_VARIABLE			variableHandle,
									 META_VALUE_LENGTH		valueLength,
									 const void			   *pValue,
									 META_TIME				assignTime);

META_STATUS MetaAssignValueByPacket	(META_CONTEXT			contextHandle,
									 META_VARIABLE			variableHandle,
									 META_VALUE_LENGTH		valueLength,
									 const void			   *pValue,
									 META_PACKET_NUM		assignPacket);

META_STATUS MetaConvertAssignGetNext	(META_CONTEXT			contextHandle,
										 META_VALUE_LENGTH		convertedValueLen,
										 const void			   *pConvertedValue,
										 META_ASSIGNMENT	   *pNextAssignHandle,
										 META_PACKET_NUM	   *pNextAssignPacket,
										 META_VARIABLE		   *pNextAssignVariable,
										 META_GROUP			   *pNextAssignGroup);

META_STATUS MetaVariableCurrentAssign	(META_CONTEXT			contextHandle,
										 META_VARIABLE			variableHandle,
										 META_ASSIGNMENT	   *pAssignHandle);

META_STATUS MetaVariableFirstAssign	(META_CONTEXT			contextHandle,
									 META_VARIABLE			variableHandle,
									 META_ASSIGNMENT	   *pAssignHandle);

META_STATUS MetaVariableNextAssign	(META_CONTEXT			contextHandle,
									 META_ASSIGNMENT		assignHandle,
									 META_ASSIGNMENT	   *pNextAssignHandle);

META_STATUS MetaVariablePreviousAssign	(META_CONTEXT			contextHandle,
										 META_ASSIGNMENT		assignHandle,
										 META_ASSIGNMENT	   *pPrevAssignHandle);

META_STATUS MetaContextFirstAssign	(META_CONTEXT			contextHandle,
									 META_ASSIGNMENT	   *pAssignHandle);

META_STATUS MetaContextNextAssign	(META_CONTEXT			contextHandle,
									 META_ASSIGNMENT		assignHandle,
									 META_ASSIGNMENT	   *pNextAssignHandle);

META_STATUS MetaContextPreviousAssign	(META_CONTEXT			contextHandle,
										 META_ASSIGNMENT		assignHandle,
										 META_ASSIGNMENT	   *pPrevAssignHandle);

META_STATUS MetaGetAssignValue	(META_CONTEXT			contextHandle,
								 META_ASSIGNMENT		assignHandle,
								 META_VALUE_LENGTH		bufferLength,
								 void				   *valueBuffer,
								 META_VALUE_LENGTH	   *pValueLength);

META_STATUS MetaGetAssignTime	(META_CONTEXT			contextHandle,
								 META_ASSIGNMENT		assignHandle,
								 META_TIME			   *pAssignTime);

META_STATUS MetaGetAssignPacket	(META_CONTEXT			contextHandle,
								 META_ASSIGNMENT		assignHandle,
								 META_PACKET_NUM	   *pAssignPacket);

META_STATUS MetaGetAssignVariable	(META_CONTEXT			contextHandle,
									 META_ASSIGNMENT		assignHandle,
									 META_VARIABLE		   *pVariableHandle);

META_STATUS MetaVarGetPlayPacket	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM	   *pPacketNumber);

META_STATUS MetaVarSetPlayPacket	(META_CONTEXT			contextHandle,
									 META_PACKET_NUM		packetNumber);

META_STATUS MetaVarPlayContextStat	(META_CONTEXT		playConHandle,
									 int				fullStat);

META_STATUS MetaVarRecordContextStat	(META_CONTEXT		masterConHandle,
										 int				fullStat);
