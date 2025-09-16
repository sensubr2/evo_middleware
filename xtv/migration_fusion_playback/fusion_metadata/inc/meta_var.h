/*===========================================================================*/
/** @mainpage  meta_var.h -- Meta Manager Variables include file
 *
 * This file contains definitions for access to the XTV Meta Data Variables API,
 * from within the Meta Manager.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 * @author Eric Goldstein
 *
 * @date 15-06-04
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/

#ifndef _H_META_VAR
#define _H_META_VAR

/******************** TYPE DEFINITIONS ****************************************/

/** @defgroup Typedef Definitions
 *
 */

typedef	XUSHORT				META_GROUP_OR_VAR;	/*!< @brief Group/Variable handle	*/
typedef	META_GROUP_OR_VAR	META_GROUP;			/*!< @brief Group handle			*/
typedef	META_GROUP_OR_VAR	META_VARIABLE;		/*!< @brief Variable handle			*/

typedef	XULONG				META_ASSIGNMENT;	/*!< @brief Assignment handle		*/
#define META_MAX_ASSIGN		0xffffffffUL		/*!< @brief limit for handle		*/

typedef	XUSHORT				META_GROUP_LEVEL;	/*!< @brief Group level				*/

typedef	XULONG				META_NAME_BLOCK_OFF; /*!< @brief offset within name blk	*/

/** @brief The following are defined as "XULONG", for convenience in specifying
  lengths via strlen() and other functions.  Internally, the items may be stored
  in smaller fields, and the values of the lengths must be checked accordingly.
 */
typedef	XULONG				META_NAME_LENGTH;	/*!< @brief Group/Variable name len	*/
typedef	XULONG				META_VALUE_LENGTH;	/*!< @brief Assignment Value length	*/

/*
  Define the max size of a variable name.
  This (30) is enough for the pmt var name, which is defined in meta_rpl as "xmdPmtVariable"
*/

#define MAX_VAR_NAME			30

/** @} 
    * End of group belonging
    */

/*===========================================================================*/
/** @brief todo {ASYNC}
 *	  
 *     
 *
 *	  @param[in] contextHandle				A handle for a metadata context
 *    @param[in] variableHandle						
 *    @param[in] assignHandle
 *     
 */
/*===========================================================================*/
typedef void (*META_FN_ASSIGN_NOTIFY)	(META_CONTEXT			contextHandle,
										 META_VARIABLE			variableHandle,
										 META_ASSIGNMENT		assignHandle);

/*===========================================================================*/
/** @brief Notifies about a change in the buffer window {ASYNC}
 *	  
 *    @param[in] contextHandle				A handle for a metadata context
 *    @param[in] variableHandle						
 *
 */
/*===========================================================================*/
typedef void (*META_FN_BUF_CHANGED_NOTIFY)(	META_CONTEXT		contextHandle,
											META_VARIABLE			variableHandle);


typedef enum
{
	OP_ALLOC,
	OP_DEALLOC
} OP_CONTEXT_ARRAY;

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
 *	 @param[in]  maxGroups			maximum number of Groups
 *
 *	 @param[in]  maxVars			maximum number of Variables
 *
 *   @param[in]  nameBlockLen		maximum bytes in Names Block
 *
 *   @param[out] pDescLength		-> length of Descriptors that will be written to
 *									Descriptors file by MetaVarOpenRecord
 *
 *   @param[out] pFlushMaxLength	-> max length of data that will be flushed to
 *									Descriptors file during recording
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaVarInit	(META_GROUP				maxGroups,
						 META_VARIABLE			maxVars,
						 META_NAME_BLOCK_OFF	nameBlockLen,
						 unsigned int		   *pDescLength,
						 unsigned int		   *pFlushMaxLength);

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
META_STATUS MetaVarSecondInit(void);

/*===========================================================================*/
/** @brief Check if a listener for buffer window change was registered
 *
 *   This checks if the buffer window listener is registered 
 *	 for this context, and returns the boolean accordingly
 *
 *	 @param[in]  playConHandle			Play Context handle
 *
 *	 @param[in]  variableHandle			variable handle
 *
 *   @param[out] bHasListener	-> the boolean is returned true if a listener
 *									is registered and false otherwise
 *
 *   @return META_SUCCESS if no error occured (even if pBHasListener is fasle)
 *
 */
/*===========================================================================*/
META_STATUS MetaVarCheckBufferListener(	META_CONTEXT			playConHandle,
										META_VARIABLE				variableHandle,
										XBOOL 				*pBHasListener);

/*===========================================================================*/
/** @brief Registers a listener for buffer change
 *
 *   This function registers a listener for buffer change, that will be called
 *   when a notification from meta_buf is recieved.
 *
 *	 @param[in]  playConHandle			Play Context handle
 *
 *	 @param[in]  variableHandle			variable handle
 *
 *   @param[in]  bufChangeListener		The listener to be called when buffer changes
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaVarRegisterBufferListener(	META_CONTEXT				playConHandle,
											META_VARIABLE				variableHandle,
											META_FN_BUF_CHANGED_NOTIFY	bufChangeListener);

/*===========================================================================*/
/** @brief UnRegisters a listener for buffer change
 *
 *   This function registers a listener for buffer change, that will be called
 *   when a notification from meta_buf is recieved.
 *
 *	NOTE:   The listener can't be unregistered, and will be un registered only when
 *	playback is over, otherwise it caused race condition of calling a function that in already NULL.
 *	to overcome this issue, the callback needs to be protected by semaphore.
 *
 *	 @param[in]  playConHandle			Play Context handle
 *
 *	 @param[in]  variableHandle			variable handle
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaVarUnRegisterBufferListener(META_CONTEXT				playConHandle,
											META_VARIABLE				variableHandle);

/*===========================================================================*/
/** @brief Open a Context for Recording Variables
 *
 *   The function writes the Context Descriptor MSB Header to the start of the
 *   Descriptors file.  This will be read by readContext below, which assumes that
 *   it is there.
 *
 *   The Play Context of the Master Context is initialized but the minimal play
 *   buffer is NOT allocated
 *
 *	 @param[in]  masterConHandle		Master Context handle
 *
 *	 @param[in]  descFileOffset		    where to write Descriptors into Descriptors File
 *
 *   @param[in]  flushFileOffset		where to write varying flush data into File
 *
 *   @param[in]  groupLevels			maximum levels in Groups hierarchy
 *
 *   @param[in]  maxGroups			    maximum number of Groups
 *
 *   @param[in]  maxVars                maximum number of Variables
 *
 *   @param[in]  nameBlockLen		    bytes in Names Block
 * 
 *   @param[in]  assignBufWid			Assignments in Record Assignments Buffer
 *
 *   @param[in]  assignWinWid			Assignments in buffer for writing to file
 *
 *   @param[in]  valueWinWid			bytes in buffer for writing to Values file
 *
 *   @param[in]  versionId				version string to store in Metadata files
 *
 *   @return META_SUCCESS if Context successfully initialized,
 *						  failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaVarOpenRecord	(META_CONTEXT			masterConHandle,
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

/*===========================================================================*/
/** @brief Open a Context for Appending to a Recording's Variables
 *
 *   This function initializes a Variables Descriptor for Appending to a Context's
 *   Metadata Variables, and loads it from the program's files.
 *
 *   The Play Context of the Master Context is initialized and the minimal play
 *   buffer is allocated and deallocated
 *
 *	 @param[in]  masterConHandle	Master Context handle
 *
 *	 @param[in]  descFileOffset		where to read Descriptors from Descriptors File
 *
 *   @param[in]  descFileEnd		end of Descriptors File
 *
 *   @param[in]  assignBufWid		Assignments in Record Assignments Buffer
 *
 *   @param[in] assignWinWid		Assignments in buffer for writing to file
 *
 *   @param[in] valueWinWid			bytes in buffer for writing to Values file
 *
 *   @param[in] initialPacketNum	packets in Recording, before Append
 *
 *   @param[out] pDescEndOffset		-> offset following Context Descriptor,
 *									or 0 if Variables flush data follows immediately
 *
 *   @return META_SUCCESS if Context successfully read in,
 *						  failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaVarOpenAppend	(META_CONTEXT			masterConHandle,
								 META_FILE_OFF			descFileOffset,
								 META_FILE_OFF			descFileEnd,
								 META_ASSIGNMENT		assignBufWid,
								 META_ASSIGNMENT		assignWinWid,
								 META_BUFFER_OFF		valueWinWid,
								 META_PACKET_NUM		initialPacketNum,
								 META_FILE_OFF		   *pDescEndOffset);

/*===========================================================================*/
/** @brief Truncate by packet number       
 *
 *   This function truncates the mdi var files based on packet number.  It  
 *   is called as a result of a call from media stream to synchronize with
 *   mdi during free.  It updates the linked lists of the variables.   
 *
 *   @param[in] masterConHandle			Master Context number
 *	 @param[in] lastPacket				The packet at which the truncate     
 *										should be performed.                   
 *
 *   @return META_SUCCESS if successful,
 *						  failure status if couldn't get context
 *
 */
/*===========================================================================*/
META_STATUS MetaVarTruncateByPacket	(META_CONTEXT			masterConHandle,
									 META_PACKET_NUM		lastPacket);

/*===========================================================================*/
/** @brief Perfrom refresh
 *
 *   This function preforms refresh and the assignments and value files.
 *   The last mblock is closed, a new one is opened and all the last
 *   assignments are copied to the new mblock
 *
 *   @param[in] masterConHandle		Master Context number
 *
 *   @param[in]  assignWinWid		Assignments in play buffer used to avoid 
 *									refresh if the mblock too small
 *
 *   @return META_SUCCESS if successful,
 *						  failure status if couldn't get context
 *
 */
/*===========================================================================*/
META_STATUS MetaVarRefreshMblock	(META_CONTEXT		masterConHandle,
									 META_ASSIGNMENT	assignWinWid,
									 XULONG				valueWinWid);


/*===========================================================================*/
/** @brief Open a Context for Playing Variables
 *
 *   This function initializes a Variables Descriptor for Playing a Context's
 * Metadata Variables, and loads it from the program's files.
 *
 *	 @param[in]  playConHandle		Play Context handle
 *
 *	 @param[in]  descFileOffset		where to read Descriptors from Descriptors File
 *
 *   @param[in]  descFileEnd		end of Descriptors File
 *
 *   @param[in]  assignWinWid		Assignments in buffer for reading from file
 *
 *   @param[in]  valueWinWid		bytes in buffer for reading from Values file
 * 
 *   @param[out] pDescEndOffset		-> offset following Context Descriptor,
 *							        or 0 if Variables flush data follows immediatelytely
 *
 *   @return META_SUCCESS if Context successfully read in,
 *						  failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaVarOpenPlay	(META_CONTEXT			playConHandle,
							 META_FILE_OFF			descFileOffset,
							 META_FILE_OFF			descFileEnd,
							 META_ASSIGNMENT		assignWinWid,
							 META_BUFFER_OFF		valueWinWid,
							 META_FILE_OFF		   *pDescEndOffset);

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
/** @brief Divides a Recording's Index File in two
 *
 *   This function is called when a Metadata Context open for recording is divided
 *   in two, splitting off its beginning into a new Context.  The function splits
 *   the Index File as required, setting up a new Content Index.
 *
 *   The source's minimal play buffer is allocated and deallocated
 *
 *	 @param[in]  srcMstrConHandle		currently recording Context
 *
 *	 @param[in]  dstMstrConHandle		new recording Context
 *
 *   @param[in]  sourcePacket			position, within srcMstrConHandle, of the Divide
 *
 *   @param[in]  descFileOffset			where to write data to the Descriptors File
 *
 *   @return 	META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaVarDivideRecord	(META_CONTEXT			srcMstrConHandle,
								 META_CONTEXT			dstMstrConHandle,
								 META_PACKET_NUM		sourcePacket,
								 META_FILE_OFF			descFileOffset);
#endif
#if (!defined META_BUILD_HN_CLIENT)&&(defined HR20)
/*===========================================================================*/
/** @brief Open a Context for Converting a Recording's Variables
 *
 *   This function initializes a Variables Descriptor for Converting a Context's
 *   Metadata Variables, and loads it from the program's files.
 *
 *	 The minimal play buffer is allocated
 *
 *	 @param[in]  masterConHandle	Master Context handle
 *
 *	 @param[in]  descFileOffset		where to read Descriptors from Descriptors File
 *
 *   @param[in]  descFileEnd		end of Descriptors File
 *
 *   @param[in]  assignBufWid		Assignments in Record Assignments Buffer
 *
 *   @param[in]  assignWinWid		Assignments in buffer for writing to file
 *
 *   @param[in]  valueWinWid		bytes in buffer for writing to Values file
 *
 *   @param[out] pDescEndOffset		-> offset following Context Descriptor,
 *							        or 0 if Variables flush data follows immediately
 *
 *   @return 	META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaVarOpenConversion	(META_CONTEXT			masterConHandle,
									 META_FILE_OFF			descFileOffset,
									 META_FILE_OFF			descFileEnd,
									 META_ASSIGNMENT		assignBufWid,
									 META_ASSIGNMENT		assignWinWid,
									 META_BUFFER_OFF		valueWinWid,
									 META_FILE_OFF		   *pDescEndOffset);
#endif

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
/** @brief Perform Review Buffer cut
 *
 *   This function may be called, during a Record session, to cut the recording
 *   as part of Review Buffer maintenance.
 *
 *	 @param[in]  masterConHandle	Master Context handle
 *
 *	 @param[in]  packetNumber		point at which to cut
 *
 *   @param[in]  cutFiles			True if we should Cut the Variables files,
 *									False to just update the Cut Point
 *
 *   @return 	META_SUCCESS if a value is returned,
 *							 failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaVarCutRecordStart	(META_CONTEXT			masterConHandle,
									 META_PACKET_NUM		packetNumber,
									 int					cutFiles);
#endif

/*===========================================================================*/
/** @brief Flush recording's Variables data
 *
 *   This function is called periodically, during a Record session, to flush the
 *   accumulated data to disk.  This is done by calling a series of functions,
 *   each of which flushes certain data.
 *
 *	 @param[in]  masterConHandle		Master Context handle
 *
 *   @return 	META_SUCCESS if data successfully written,
 *						     failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaVarFlushRecord	(META_CONTEXT			masterConHandle);

/*===========================================================================*/
/** @brief Close a Context for Recording Variables 
 *
 *   This function stops Recording a Context's Metadata Variables, closing the
 *   Values Record Buffer and deallocating memory.
 *
 *   Resetting the Play Context of the Master Context and deallocating its memory
 *
 *   @param[in]  masterConHandle		Master Context handle
 *
 *   @return 	META_SUCCESS if data successfully closed,
 *						     failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaVarCloseRecord	(META_CONTEXT			masterConHandle);

/*===========================================================================*/
/** @brief Close a Context for Playing Variables
 *
 *   This function stops Playing a Context's Metadata Variables, closing the
 *   Values Play Buffer and deallocating memory.
 *
 *	 @param[in]  playConHandle		Play Context containing the Variables
 *
 *   @return 	META_SUCCESS if data successfully closed,
 *						     failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaVarClosePlay	(META_CONTEXT			playConHandle);

#if (!defined META_BUILD_HN_CLIENT) && (defined HR20)
/*===========================================================================*/
/** @brief Close a Context for Converting Variables
 *
 *   This function stops Converting a Context's Metadata Variables, closing the
 *   Values Record Buffer and deallocating memory.
 *
 *   The minimal play buffer is deallocated
 *
 *	 @param[in]  masterConHandle			Context containing the Variables
 *   @param[in]	 conversionStatus		    completion status of the Conversion
 *
 *   @return 	META_SUCCESS if data successfully closed,
 *						     failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaVarCloseConversion	(META_CONTEXT			masterConHandle,
									 META_STATUS			conversionStatus);
#endif

/*===========================================================================*/
/** @brief Defines a Meta Data Variable Group
 *
 *   This function defines a Group in a Context, and returns its handle.  If the
 *   Group already exists, its handle also is returned.  If the Group cannot be
 *   defined, a Failure status is returned.
 *
 *	 @param[in]   masterConHandle		Master Context
 *
 *   @param[in]	  groupName			    the Group's name {SIZEPARAM(nameLength) SIZECONST(UNDIFINED)}
 *
 *   @param[in]	  nameLength			length of the Group's name
 *
 *   @param[in]	  parentGroup			the Parent Group's handle,
 *										or META_NULL_HANDLE if there is no Parent Group
 *
 *   @param[out]  pDefinedGroup		    the defined Group's handle, if Success
 *
 *   @return 		META_SUCCESS if the Group is defined,
 *						         failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaDefineGroup	(META_CONTEXT			masterConHandle,
							 META_NAME_LENGTH		nameLength,
							 const char			   *groupName,
							 META_GROUP				parentGroup,
							 META_GROUP			   *pDefinedGroup);

/*===========================================================================*/
/** @brief Get the handle of a Meta Data Variable Group
 *
 *    This function returns the handle of a Group in a Context.  If the Group does
 *   not exist, a Failure status is returned.
 *
 *	 @param[in]   playConHandle			Play Context
 *
 *   @param[in]	  groupName			    the Group's name {SIZEPARAM(nameLength) SIZECONST(UNDIFINED)}
 *
 *   @param[in]	  nameLength			length of the Group's name
 *
 *   @param[in]	  parentGroup			the Parent Group's handle,
 *										or META_NULL_HANDLE if there is no Parent Group
 *
 *   @param[out]  pGroupHandle			the Group's handle, if Success
 *
 *   @return 	  META_SUCCESS if the Group exists,
 *						         failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaGetGroupHandle	(META_CONTEXT			playConHandle,
								 META_NAME_LENGTH		nameLength,
								 const char			   *groupName,
								 META_GROUP				parentGroup,
								 META_GROUP			   *pGroupHandle);

/*===========================================================================*/
/** @brief Defines a Meta Data Variable 
 *
 *   This function defines a Variable in a Context, and returns its handle.  If
 *   the Variable already exists, its handle also is returned.  If the Variable
 *   cannot be defined, a Failure status is returned.
 *
 *	 @param[in]   masterConHandle		Master Context
 *
 *   @param[in]	  variableName		    the Variable's name {SIZEPARAM(nameLength) SIZECONST(UNDIFINED)}
 *
 *   @param[in]	  nameLength			length of the Variable's name
 *
 *   @param[in]	  parentGroup			the Parent Group's handle,
 *										or META_NULL_HANDLE if there is no Parent Group
 *
 *   @param[out]  pDefinedVariable	    the defined Variable's handle, if Success
 *
 *   @return 	  META_SUCCESS if the Variable is defined,
 *						         failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaDefineVariable	(META_CONTEXT			masterConHandle,
								 META_NAME_LENGTH		nameLength,
								 const char			   *variableName,
								 META_GROUP				parentGroup,
								 META_VARIABLE		   *pDefinedVariable);

/*===========================================================================*/
/** @brief Get the handle of a Meta Data Variable
 *
 *   This function returns the handle of a Variable in a Context.  If the Variable does
 *   not exist, a Failure status is returned.
 *
 *	 @param[in]   playConHandle			Play Context
 *
 *   @param[in]	  variableName			the Variable's name {SIZEPARAM(nameLength) SIZECONST(UNDIFINED)}
 *
 *   @param[in]	  nameLength			length of the Variable's name
 *
 *   @param[in]	  parentGroup			the Parent Group's handle,
 *										or META_NULL_HANDLE if there is no Parent Group
 *
 *   @param[out]  pVariableHandle		the Variable's handle, if Success
 *
 *   @return 	  META_SUCCESS if the Variable exists,
 *						         failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaGetVariableHandle	(META_CONTEXT			playConHandle,
									 META_NAME_LENGTH		nameLength,
									 const char			   *variableName,
									 META_GROUP				parentGroup,
									 META_VARIABLE		   *pVariableHandle);

#if 0
/*
	This function never called
*/
/*===========================================================================*/
/** @brief Get the handle of a Group's Parent
 *
 *   This function returns the handle of the Parent Group of a Group.  If the
 *   Group does not exist, a Failure status is returned.
 *
 *	 @param[in]   playConHandle		    Play Context
 *
 *   @param[in]	  groupHandle			the Group's handle
 *
 *   @param[out]  pParentGroupHandle	the Parent Group's handle,
 *							            or META_NULL_HANDLE if there is no Parent Group
 *
 *   @return 	  META_SUCCESS if the Group exists,
 *						         failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaGetGroupParent	(META_CONTEXT			playConHandle,
								 META_GROUP				groupHandle,
								 META_GROUP			   *pParentGroupHandle);

#endif
#if 0
/*
	This function never called
*/
/*===========================================================================*/
/** @brief Get the handle of a Variable's Parent
 *
 *   This function returns the handle of the Parent Group of a Variable.  If the
 *   Group does not exist, a Failure status is returned.
 *
 *	 @param[in]   playConHandle		    Play Context
 *
 *   @param[in]	  variableHandle		the Variable's handle
 *
 *   @param[out]  pParentGroupHandle	the Parent Group's handle,
 *							            or META_NULL_HANDLE if there is no Parent Group
 *
 *   @return 	  META_SUCCESS if the Variable exists,
 *						         failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaGetVariableParent	(META_CONTEXT			playConHandle,
									 META_VARIABLE			variableHandle,
									 META_GROUP			   *pParentGroupHandle);

#endif

#ifdef META_XDAT
/*===========================================================================*/
/** @brief Get the first variable belongs to group
 *
 *   This function returns the first variable handle belongs to group
 *
 *	 @param[in]   playConHandle			Play Context
 *
 *   @param[in]	  parentHandle			the parent's handle
 *
 *   @param[out]  pVariableHandle		Handle to the first variable
 *
 *   @return 	  META_SUCCESS if variable was found,
 *						         failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaGetFirstVariableByParent(META_CONTEXT		    playConHandle,
								         META_VARIABLE			parentHandle,
								         META_VARIABLE		   *pVariableHandle);

#endif
#ifdef META_XDAT
/*===========================================================================*/
/** @brief Get the next variable belongs to group
 *
 *   This function returns the next variable handle belongs to group
 *
 *	 @param[in]   playConHandle			Play Context
 *
 *   @param[in]	  parentHandle			the parent's handle
 *
 *   @param[in]	  variableHandle		current variable handle
 *
 *   @param[out]  pNextVariableHandle	Handle to the next variable
 *
 *   @return 	  META_SUCCESS if variable was found,
 *						         failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaGetNextVariableByParent(META_CONTEXT		    playConHandle,
								        META_VARIABLE			parentHandle,
								        META_VARIABLE			variableHandle,
								        META_VARIABLE		   *pNextVariableHandle);

#endif
#if 0
/*
	This function never called
*/
/*===========================================================================*/
/** @brief Get the name of a Group
 *
 *   This function returns the name of a Group.  If the Group does not exist,
 *   or if the buffer is too short to hold the name, a Failure status is returned.
 *
 *	 @param[in]   playConHandle			Play Context
 *
 *   @param[in]	  groupHandle			the Group's handle
 *
 *   @param[in]	  bufferLength		    length of the buffer in which to return the name
 *
 *   @param[in]	  nameBuffer			-> buffer in which to return the name {SIZEPARAM(bufferLength) SIZECONST(UNDIFINED)}
 *
 *   @param[out]  pNameLength			length of the name, if META_SUCCESS or
 *										META_FAIL_BUFFER_TOO_SHORT
 *
 *   @return 	  META_SUCCESS if the name returned,
 *						         failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaGetGroupName	(META_CONTEXT			playConHandle,
								 META_GROUP				groupHandle,
								 META_NAME_LENGTH		bufferLength,
								 char				   *nameBuffer,
								 META_NAME_LENGTH	   *pNameLength);

#endif
/*===========================================================================*/
/** @brief Get the name of a Variable
 *
 *   This function returns the name of a Variable.  If the Variable does not exist,
 *   or if the buffer is too short to hold the name, a Failure status is returned.
 *
 *	 @param[in]   playConHandle			Play Context
 *
 *   @param[in]	  variableHandle		the Variable's handle
 *
 *   @param[in]	  bufferLength			length of the buffer in which to return the name  
 *
 *   @param[in]	  nameBuffer			-> buffer in which to return the name {SIZEPARAM(bufferLength) SIZECONST(UNDIFINED)}
 *
 *   @param[out]  pNameLength			length of the name, if META_SUCCESS or
 *										META_FAIL_BUFFER_TOO_SHORT
 *
 *   @return 	  META_SUCCESS if the name returned,
 *						         failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaGetVariableName	(META_CONTEXT			playConHandle,
								 META_VARIABLE			variableHandle,
								 META_NAME_LENGTH		bufferLength,
								 char				   *nameBuffer,
								 META_NAME_LENGTH	   *pNameLength);

/*===========================================================================*/
/** @brief Register Group Assignment Notification
 *
 *   This function registers a Notification Function to be called when there is a
 *   change to any Variable in a specified Group.
 *
 *	 @param[in]   playConHandle			Play Context
 *
 *   @param[in]	  groupHandle			the Group's handle
 *
 *   @param[in]	  fnAssignNotify		the function to be called
 *
 *   @return 	  META_SUCCESS if the Group exists,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaRegGroupAssignNotify	(META_CONTEXT			playConHandle,
										 META_GROUP				groupHandle,
										 META_FN_ASSIGN_NOTIFY	fnAssignNotify);

/*===========================================================================*/
/** @brief Register Variable Assignment Notification
 *
 *   This function registers a Notification Function to be called when there is a
 *   change to a specified Variable.
 *
 *	 @param[in]   playConHandle			Play Context
 *
 *   @param[in]	  variableHandle		the Variable's handle
 *
 *   @param[in]	  fnAssignNotify		the function to be called
 *
 *   @return 	  META_SUCCESS if the Variable exists,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaRegVariableAssignInEffectNotify	(META_CONTEXT			playConHandle,
										 META_VARIABLE			variableHandle,
										 META_FN_ASSIGN_NOTIFY	fnAssignNotify);

/*===========================================================================*/
/** @brief Register new assignment stored notification
 *
 *   This function registers a Notification Function to be called when there is a
 *   new assignment stored to a specified Variable.
 *
 *	 @param[in]   playConHandle			Play Context
 *
 *   @param[in]	  variableHandle		the Variable's handle
 *
 *   @param[in]	  fnAssignNotify		the function to be called
 *
 *   @return 	  META_SUCCESS if the Variable exists,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaRegNewVariableStoredNotify	(META_CONTEXT			playConHandle,
											 META_VARIABLE			variableHandle,
											 META_FN_ASSIGN_NOTIFY	fnNewAssignStoredNotify);
/*===========================================================================*/
/** @brief  un-register Assignment In Effect Notification
 *
 * This function un-registers a Notification Function to be called when there is a
 * change to a specified Variable.
 *
 * @param[in]  playConHandle		Play Context
 * @param[in]  variableHandle		the Variable's handle
 *
 *   @return 	  META_SUCCESS if the Variable exists,
 *						failure status if not
 *
*/
/*===========================================================================*/
META_STATUS MetaUnRegVariableAssignInEffectNotify	(META_CONTEXT			playConHandle,
													 META_VARIABLE			variableHandle);

/*===========================================================================*/
/** @brief  un-register new assignment stored notification
 *
 * This function un-registers a Notification Function to be called when there is a
 *   new assignment stored to a specified Variable.
 *
 * @param[in]  playConHandle		Play Context
 * @param[in]  variableHandle		the Variable's handle
 *
 *   @return 	  META_SUCCESS if the Variable exists,
 *						failure status if not
 *
*/
/*===========================================================================*/
META_STATUS MetaUnRegNewVariableStoredNotify	(META_CONTEXT			playConHandle,
												 META_VARIABLE			variableHandle);
#if 0
/*
	This function never called
*/
/*===========================================================================*/
/** @brief Assign a Value to a Meta Data Variable
 *
 *   This function sets a Meta Data Variable, which must already have been defined
 *   by a call to MetaDefineVariable, to a new Value.  The Assignment takes effect
 *   at a specified time; this time is converted to a packet number, which is
 *   stored with the Assginment.
 *
 *	 @param[in]   masterConHandle		Master Context containing the Variable
 *
 *   @param[in]	  variableHandle		the Variable's handle
 *
 *   @param[in]	  assignTime			the time at which the Value is set
 *
 *   @param[in]	  pValue				the new Variable Value {SIZEPARAM(valueLength) SIZECONST(UNDIFINED)}
 *
 *   @param[in]	  valueLength			the length of the Value
 *
 *   @param[in]	  storePolicy			the policy according to which assignments should be created
 *
 *   @return 	  META_SUCCESS if the Value was Assigned,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaAssignValueByTime	(META_CONTEXT			masterConHandle,
									 META_VARIABLE			variableHandle,
									 META_VALUE_LENGTH		valueLength,
									 const void			   *pValue,
									 META_TIME				assignTime,
									 META_STORE_POLICY		storePolicy);

#endif
/*===========================================================================*/
/** @brief Assign a Value to a Meta Data Variable 
 *
 *   This function sets a Meta Data Variable, which must already have been defined
 *   by a call to MetaDefineVariable, to a new Value.  The Value itself is a
 *   string of 0 or more bytes.
 *
 *	 @param[in]   masterConHandle		Master Context containing the Variable
 *
 *   @param[in]	  variableHandle		the Variable's handle
 *
 *   @param[in]	  assignPacket		    the packet at which the Value is set, or negative or
 *							            'Invalid Value' to the Current Recording Position
 *
 *   @param[in]	  pValue				the new Variable Value {SIZEPARAM(valueLength) SIZECONST(UNDIFINED)}
 *
 *   @param[in]	  valueLength			the length of the Value
 *
 *   @param[in]	  storePolicy			the policy according to which assignments should be created
 *
 *   @return 	  META_SUCCESS if the Value was Assigned,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaAssignValueByPacket	(META_CONTEXT			masterConHandle,
									 META_VARIABLE			variableHandle,
									 META_VALUE_LENGTH		valueLength,
									 const void			   *pValue,
									 META_PACKET_NUM		assignPacket,
									 META_STORE_POLICY		storePolicy);

/*===========================================================================*/
/** @brief Assign a Value to a MetaData Variable at an absolute packet. This
 *         doesn't add the recordInitial packet (start of append).
 *
 *   This function sets a MetaData variable, which must already have been defined
 *   by a call to MetaDefineVariable, to a new Value.  The Value itself is a
 *   string of 0 or more bytes.
 *
 *	 @param[in]   masterConHandle		Master Context containing the Variable
 *
 *   @param[in]	  variableHandle		the Variable's handle
 *
 *   @param[in]	  valueLength			the length of the Value
 *
 *   @param[in]	  pValue				the new Variable Value {SIZEPARAM(valueLength) SIZECONST(UNDIFINED)}
 *
 *   @param[in]	  absoluteAssignPacket  the absolute packet at which the value 
 *										is set
 *
 *   @param[in]	  storePolicy			the policy according to which assignments should be created
 *
 *   @return 	  META_SUCCESS if the Value was Assigned,
 *						failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaAssignValueByAbsolutePacket	(
									META_CONTEXT			masterConHandle,
									META_VARIABLE			variableHandle,
									META_VALUE_LENGTH		valueLength,
									const void			    *pValue,
									META_PACKET_NUM			absoluteAssignPacket,
									META_STORE_POLICY		storePolicy);

#ifdef HR20
/*===========================================================================*/
/** @brief Convert an Assignment and get the Next one
 *
 *   This function is called, by a Conversion Handler, to
 *	  1)	store a converted Value for an Assignment; and/or
 *	  2)	retrieve the next Assignment, to be Converted.
 *
 *	 @param[in]   masterConHandle		Master Context
 *
 *   @param[in]	  convertedValueLen		length of the converted Value,
 *										or 0 if the original Value should be retained
 *
 *   @param[in]	  pConvertedValue		-> converted Value, if any {SIZEPARAM(convertedValueLen) SIZECONST(UNDIFINED)}
 *
 *   @param[out]  pNextAssignHandle	    next Assignment's handle,
 *										or META_NULL_HANDLE if reached end of Context
 *
 *   @param[out]  pNextAssignPacket		next Assignment's packet number,
 *										or invalid if replaced during Divide
 *
 *   @param[out]  pNextAssignVariable	next Assignment's Variable handle,
 *										or META_NULL_HANDLE if replaced during Divide	
 *
 *   @param[out]  pNextAssignGroup		next Assignment's Group handle,
 *										or META_NULL_HANDLE if replaced during Divide
 *
 *   @return 	  META_SUCCESS          if no errors were encountered,
 *										otherwise a failure status
 *
 */
/*===========================================================================*/
META_STATUS MetaConvertAssignGetNext	(META_CONTEXT			masterConHandle,
										 META_VALUE_LENGTH		convertedValueLen,
										 const void			   *pConvertedValue,
										 META_ASSIGNMENT	   *pNextAssignHandle,
										 META_PACKET_NUM	   *pNextAssignPacket,
										 META_VARIABLE		   *pNextAssignVariable,
										 META_GROUP			   *pNextAssignGroup);

#endif
/*===========================================================================*/
/** @brief Get a Variable's Current Assignment
 *
 *   This function returns the handle of the Current Assignment of a Variable. If
 *   the Variable does not exist, a Failure status is returned.
 *
 *	 @param[in]   playConHandle		Play Context
 *
 *   @param[in]	  variableHandle	the Variable's handle
 *
 *   @param[out]  pAssignHandle		the Current Assignment's handle,
 *									or META_NULL_HANDLE if there is no Current Assignment
 *
 *   @return 	 META_SUCCESS		if the Variable exists,
 *									failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaVariableCurrentAssign	(META_CONTEXT			playConHandle,
										 META_VARIABLE			variableHandle,
										 META_ASSIGNMENT	   *pAssignHandle);

/*===========================================================================*/
/** @brief Get a Variable's First Assignment
 *
 *   This function returns the handle of the First Assignment of a Variable.  If
 *   the Variable does not exist, a Failure status is returned.
 *
 *	 @param[in]   playConHandle		Play Context
 *
 *   @param[in]	  variableHandle	the Variable's handle
 *
 *   @param[out]  pAssignHandle		the First Assignment's handle,
 *									or META_NULL_HANDLE if there is no Assignment
 *
 *   @return 	 META_SUCCESS		if the Variable exists,
 *									failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaVariableFirstAssign	(META_CONTEXT			playConHandle,
									 META_VARIABLE			variableHandle,
									 META_ASSIGNMENT	   *pAssignHandle);

/*===========================================================================*/
/** @brief Get a Variable's Last Assignment
 *
 *   This function returns the handle of the Last Assignment of a Variable.  If
 *   the Variable does not exist, a Failure status is returned.
 *
 *	 @param[in]   masterConHandle	Master Context
 *
 *   @param[in]	  variableHandle	the Variable's handle
 *
 *   @param[out]  pAssignHandle		the First Assignment's handle,
 *									or META_NULL_HANDLE if there is no Assignment
 *
 *   @return 	 META_SUCCESS		if the Variable exists,
 *									failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaVariableLastAssignByMaster	(META_CONTEXT			masterConHandle,
											 META_VARIABLE			variableHandle,
											 META_ASSIGNMENT	   *pAssignHandle);

/*===========================================================================*/
/** @brief Get the next Assignment for a Variable
 *
 *   This function returns the handle of the next Assignment, following the one
 *   specified, of the same Variable.  If the Assignment does not exist, a Failure
 *   status is returned.
 *
 *	 @param[in]   playConHandle			Play Context containing the Assignment
 *
 *   @param[in]	  assignHandle			the Assignment's handle
 *
 *   @param[out]  pNextAssignHandle		the next Assignment's handle,
 *										or META_NULL_HANDLE if there is no next Assignment
 *
 *   @return 	 META_SUCCESS			if the Assignment exists,
 *										failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaVariableNextAssign	(META_CONTEXT			playConHandle,
									 META_ASSIGNMENT		assignHandle,
									 META_ASSIGNMENT	   *pNextAssignHandle);

/*===========================================================================*/
/** @brief Get the previous Assignment for a Variable
 *
 *   This function returns the handle of the previous Assignment, before the one
 *   specified, of the same Variable.  If the Assignment does not exist, a Failure
 *   status is returned.
 *
 *	 @param[in]   playConHandle			Play Context containing the Assignment
 *
 *   @param[in]	  assignHandle			the Assignment's handle
 *
 *   @param[out]  pPrevAssignHandle		the previous Assignment's handle,
 *										or META_NULL_HANDLE if there is no previous Assignment
 *
 *   @return 	 META_SUCCESS			if the Assignment exists,
 *										failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaVariablePreviousAssign	(META_CONTEXT			playConHandle,
										 META_ASSIGNMENT		assignHandle,
										 META_ASSIGNMENT	   *pPrevAssignHandle);

/*===========================================================================*/
/** @brief Get the previous Assignment for a Variable
 *
 *   This function returns the handle of the previous Assignment, before the one
 *   specified, of the same Variable.  If the Assignment does not exist, a Failure
 *   status is returned.
 *   If the previous is the original of the current, the function retrieved its previous.
 *
 *   @param[in]   playConHandle			Play Context containing the Assignment
 *
 *   @param[in]	  assignHandle			the Assignment's handle
 *
 *   @param[out]  pPrevAssignHandle		the previous Assignment's handle,
 *										or META_NULL_HANDLE if there is no previous Assignment
 *
 *   @return 	 META_SUCCESS			if the Assignment exists,
 *										failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaVariablePreviousRealAssign	(META_CONTEXT			playConHandle,
										 META_ASSIGNMENT		assignHandle,
										 META_ASSIGNMENT	   *pPrevAssignHandle);

#if 0
/* NOT IMPLEMENTED!!!!!!!!!!!!!!!!!!!!!!!! */

META_STATUS MetaVariableGetAssignByTime	(META_CONTEXT			playConHandle,
										 META_VARIABLE			variableHandle,
										 META_TIME				assignTime,
										 META_ASSIGNMENT	   *pAssignHandle);
#endif

/*===========================================================================*/
/** @brief Get the valid assignment in a specified packet number.
 *
 *   The fnction return the valid assignment for the specified packet number.
 *
 *	 @param[in]   playConHandle			Play Context containing the Assignment
 *
 *   @param[in]	  variableHandle		the variable's handle
 *
 *   @param[in]   assignPacket		    the packet number for which to get 
 *										the assignment
 *	 
 *   @param[out]  pAssignHandle         the assignment's handle
 *
 *
 *   @return 	 META_SUCCESS			if the Assignment exists,
 *										failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaVariableGetAssignByPacket	(META_CONTEXT			playConHandle,
											 META_VARIABLE			variableHandle,
											 META_PACKET_NUM		assignPacket,
											 META_ASSIGNMENT	   *pAssignHandle);

META_STATUS MetaVariableGetAssignByPacketIgnoreBoundary(META_CONTEXT		playConHandle,
											 			META_VARIABLE		variableHandle,
														META_PACKET_NUM		assignPacket,
														META_ASSIGNMENT		*pAssignHandle,
														META_PACKET_NUM		*pAssignPacket);

#ifdef META_AD_SMART
META_STATUS MetaVarGetCachedAssignByPacket	(META_CONTEXT			playConHandle,
												 META_VARIABLE			variableHandle,
												 META_PACKET_NUM		assignPacket,
												 META_VALUE_LENGTH	   *pValueLength,
												 void				   *pValueBuffer);
#endif
#ifdef META_AD_SMART
META_STATUS MetaVarGetNextCachedAssignByPacket	(META_CONTEXT			playConHandle,
												 META_VARIABLE			variableHandle,
												 META_PACKET_NUM		currentAssignPacket,
												 META_PACKET_NUM 	   *pNextAssignPacket,
												 META_VALUE_LENGTH	   *pValueLength,
												 void				   *pValueBuffer);

#endif
#ifdef META_AD_SMART
META_STATUS MetaVarGetPrevCachedAssignByPacket	(META_CONTEXT			playConHandle,
												 META_VARIABLE			variableHandle,
												 META_PACKET_NUM		currentAssignPacket,
												 META_PACKET_NUM 	   *pPrevAssignPacket,
												 META_VALUE_LENGTH	   *pValueLength,
												 void				   *pValueBuffer);
#endif
#if 0
/* NOT IMPLEMENTED!!!!!!!!!!!!!!!!!!!!!!!! */

META_STATUS MetaVariableNextAssignsByTime	(META_CONTEXT			playConHandle,
											 META_VARIABLE			variableHandle,
											 META_TIME				assignTime,
											 unsigned int			requestedCount,
											 META_ASSIGNMENT       *pAssignArray,
											 unsigned int		   *pReturnedCount);

META_STATUS MetaVariableNextAssignsByPacket	(META_CONTEXT			playConHandle,
											 META_VARIABLE			variableHandle,
											 META_PACKET_NUM		assignPacket,
											 unsigned int			requestedCount,
											 META_ASSIGNMENT       *pAssignArray,
											 unsigned int		   *pReturnedCount);

META_STATUS MetaVariablePrevAssignsByTime	(META_CONTEXT			playConHandle,
											 META_VARIABLE			variableHandle,
											 META_TIME				assignTime,
											 unsigned int			requestedCount,
											 META_ASSIGNMENT       *pAssignArray,
											 unsigned int		   *pReturnedCount);

META_STATUS MetaVariablePrevAssignsByPacket	(META_CONTEXT			playConHandle,
											 META_VARIABLE			variableHandle,
											 META_PACKET_NUM		assignPacket,
											 unsigned int			requestedCount,
											 META_ASSIGNMENT       *pAssignArray,
											 unsigned int		   *pReturnedCount);
#endif
#ifdef META_XDAT
/*===========================================================================*/
/** @brief Get a Context's First Assignment
 *
 *   This function returns the handle of the First Assignment of a Context.  If
 *   the Context does not exist, a Failure status is returned.
 *
 *	 @param[in]   playConHandle		Play Context 
 *
 *   @param[out]  pAssignHandle		the First Assignment's handle,
 *							        or META_NULL_HANDLE if there is no Assignment
 *
 *   @return 	 META_SUCCESS		if the Context exists,
 *									failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaContextFirstAssign	(META_CONTEXT			playConHandle,
									 META_ASSIGNMENT	   *pAssignHandle);

#endif
#ifdef META_XDAT
/*===========================================================================*/
/** @brief Get the next Assignment
 *
 *   This function returns the handle of the next Assignment, following the one
 *   specified, in the Context.  If the Assignment does not exist, a Failure
 *   status is returned.
 *
 *	 @param[in]   playConHandle		    Play Context containing the Assignment
 *
 *	 @param[in]	  assignHandle		    the Assignment's handle
 *
 *   @param[out]  pNextAssignHandle		the next Assignment's handle,
 *								    	or META_NULL_HANDLE if there is no next Assignment
 *
 *   @return 	 META_SUCCESS			if the Assignment exists,
 *										failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaContextNextAssign	(META_CONTEXT			playConHandle,
									 META_ASSIGNMENT		assignHandle,
									 META_ASSIGNMENT	   *pNextAssignHandle);

#endif
#ifdef META_XDAT
/*===========================================================================*/
/** @brief Get the previous Assignment
 *
 *   This function returns the handle of the previous Assignment, before the one
 *   specified, in the Context.  If the Assignment does not exist, a Failure
 *   status is returned.
 *
 *	 @param[in]   playConHandle			Play Context containing the Assignment
 *
 *	 @param[in]	  assignHandle			the Assignment's handle
 *
 *   @param[out]  pPrevAssignHandle 	the next Assignment's handle,
 *									    or META_NULL_HANDLE if there is no previous Assignment
 *
 *   @return 	 META_SUCCESS			if the Assignment exists,
 *										failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaContextPreviousAssign	(META_CONTEXT			playConHandle,
										 META_ASSIGNMENT		assignHandle,
										 META_ASSIGNMENT	   *pPrevAssignHandle);

#endif
/*===========================================================================*/
/** @brief Get the Value and info of an Assignment depending on buffer
 *
 *   This function returns the Value and info assigned to a Meta Data Variable.
 *	 If the boolean flag bReadFromDisk is set to true, will read the data from disk.
 *	 If bReadFromDisk is false, will read the value only if it is buffered,
 *	 and will fail if read from disk is required to read the value and/or info.
 *
 *	 @param[in]   playConHandle		Play Context containing the Assignment
 *
 *	 @param[in]   assignHandle		the Assignment's handle
 *
 *	 @param[in]	  bufferLength		length of the buffer in which to return the Value	
 *
 *	 @param[in]	  bReadFromDisk		boolean flag to set if reading from disk is allowed
 *
 *	 @param[out]  valueBuffer		-> buffer in which to return the Value {SIZEPARAM(bufferLength) SIZECONST(UNDIFINED)}
 *
 *   @param[out]  pValueLength		the length of the Value, if META_SUCCESS or
 *									META_FAIL_BUFFER_TOO_SHORT
 *
 *   @param[out]  pPositionByPacket	-> the assignment packet number
 *
 *   @return 	META_SUCCESS		if the Value was returned,
 *									failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaVarGetBufferAssign	(META_CONTEXT			playConHandle,
									 META_ASSIGNMENT		assignHandle,
									 META_VALUE_LENGTH		bufferLength,
									 XBOOL					bReadFromDisk,
									 void				   *pValueBuffer,
									 META_VALUE_LENGTH	   *pValueLength,
									 META_PACKET_NUM 	   *pPositionByPacket);

/*===========================================================================*/
/** @brief Get the Value of an Assignment
 *
 *   This function returns the Value assigned to a Meta Data Variable.
 *
 *	 @param[in]   playConHandle		Play Context containing the Assignment
 *
 *	 @param[in]   assignHandle		the Assignment's handle
 *
 *	 @param[in]	  bufferLength		length of the buffer in which to return the Value	
 *
 *	 @param[out]  valueBuffer		-> buffer in which to return the Value {SIZEPARAM(bufferLength) SIZECONST(UNDIFINED)}
 *
 *   @param[out]  pValueLength		the length of the Value, if META_SUCCESS or
 *									META_FAIL_BUFFER_TOO_SHORT
 *
 *   @return 	META_SUCCESS		if the Value was returned,
 *									failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaGetAssignValue	(META_CONTEXT			playConHandle,
								 META_ASSIGNMENT		assignHandle,
								 META_VALUE_LENGTH		bufferLength,
								 void				   *valueBuffer,
								 META_VALUE_LENGTH	   *pValueLength);

/*===========================================================================*/
/** @brief Get the Value Length of an Assignment
 *
 * @param[in]	playConHandle		Play Context containing the Assignment
 * @param[in]	assignHandle		the Assignment's handle
 *
 * @param[out]  pValueLength		the length of the Value, if META_SUCCESS
 *
 * @return		META_SUCCESS if the Length was returned,
 *						failure status if not
 *
 ******************************************************************************/
META_STATUS MetaGetAssignValueLength	(META_CONTEXT			playConHandle,
										 META_ASSIGNMENT		assignHandle,
										 META_VALUE_LENGTH	   *pValueLength);

/*===========================================================================*/
/** @brief Get the Time of an Assignment
 *
 *   This function returns the Time of an Assignment to a Meta Data Variable.
 *
 *	 @param[in]   playConHandle		Play Context containing the Assignment
 *
 *
 *	 @param[in]	  assignHandle		the Assignment's handle
 *
 *   @param[out]  pAssignTime		the Time of the Assignment, if META_SUCCESS
 *
 *   @return 	  META_SUCCESS		META_SUCCESS if the Time was returned,
 *									failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaGetAssignTime	(META_CONTEXT			playConHandle,
								 META_ASSIGNMENT		assignHandle,
								 META_TIME			   *pAssignTime);

/*===========================================================================*/
/** @brief Get the Packet Number of an Assignment
 *
 *   This function returns the Packet Number of an Assignment to a Meta Data
 *   Variable.
 *
 *	 @param[in]   playConHandle		Play Context containing the Assignment
 *
 *	 @param[in]	  assignHandle		the Assignment's handle
 *
 *   @param[out]  pAssignPacket		the Packet Number of the Assignment, if META_SUCCESS
 *
 *   @return 	  META_SUCCESS		if the Packet Number was returned,
 *									failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaGetAssignPacket	(META_CONTEXT			playConHandle,
								 META_ASSIGNMENT		assignHandle,
								 META_PACKET_NUM	   *pAssignPacket);

#ifdef META_XDAT
/*===========================================================================*/
/** @brief Get the Variable of an Assignment
 *
 *   This function returns the Variable of an Assignment.
 *
 *	 @param[in]   playConHandle		Play Context containing the Assignment
 *
 *	 @param[in]	  assignHandle		the Assignment's handle
 *
 *   @param[out]  pVariableHandle	the Variable of the Assignment, if META_SUCCESS
 *
 *   @return 	  META_SUCCESS		if the Variable was returned,
 *									failure status if not
 *
 */
/*===========================================================================*/
META_STATUS MetaGetAssignVariable	(META_CONTEXT			playConHandle,
									 META_ASSIGNMENT		assignHandle,
									 META_VARIABLE		   *pVariableHandle);

#endif
#ifdef META_XDAT
/*===========================================================================*/
/** @brief Get assign info 
 *
 *   This function returns the offset and length of the assignment.
 *
 *	 @param[in]   playConHandle		Play Context
 *
 *	 @param[in]	  assignHandle		the Assignment's handle
 *
 *   @param[out]  pAssignOffset		the assign offset
 *
 *   @param[out]  pAssignLength		the assign length
 *
 *   @return 	  META_SUCCESS		if a assignmnet offset and length are 
 *                                  returned, Failure if not
 *
 */
/*===========================================================================*/
META_STATUS MetaGetAssignInfo		(META_CONTEXT			playConHandle,
									 META_ASSIGNMENT		assignHandle,
									 META_FILE_OFF		   *pAssignOffset, 
									 XUSHORT			   *pAssignLength);




#endif
#ifdef META_XDAT
/*===========================================================================*/
/** @brief Get assign handle according to its index in the assign file
 *
 *   This function returns the assign handle to the Nth assign in the assign 
 *   file. The first assignment corresponds to index zero
 *
 *	 @param[in]   playConHandle		Play Context
 *
 *	 @param[in]	  assignIndex		the index of the assign in the file
 *
 *   @param[out]  pAssignHandle		the assign handle
 *
 *   @return 	  META_SUCCESS		if a assignmnet handle are returned, 
 *                                  Failure if not
 *
 */
/*===========================================================================*/
META_STATUS MetaGetAssignByIndex	(META_CONTEXT		playConHandle,
									 XULONG				assignIndex,
									 META_ASSIGNMENT   *pAssignHandle);

#endif
/*===========================================================================*/
/** @brief Get the Context's Play Packet Number
 *
 *   This function returns the packet number at the Metadata Current Position in
 *   the specified Context.
 *
 *	 @param[in]   playConHandle		Play Context
 *
 *   @param[out]  pPacketNumber		the Play Packet Number, if Success
 *
 *   @return 	  META_SUCCESS		if a Packet Number is returned, Failure if not
 *
 */
/*===========================================================================*/
META_STATUS MetaVarGetPlayPacket	(META_CONTEXT			playConHandle,
									 META_PACKET_NUM	   *pPacketNumber);


/*===========================================================================*/
/** @brief Set the Context's Play Packet Number
 *
 *   This function sets the Meta Data Current Position to the Packet Number
 *   specified.
 *
 *	 @param[in]   playConHandle		Play Context
 *
 *	 @param[in]   packetNumber		new Play Packet Number
 *
 *   @return 	  META_SUCCESS		if the Current Position has been set,
 *									Failure if not
 *
 */
/*===========================================================================*/
META_STATUS MetaVarSetPlayPacket	(META_CONTEXT			playConHandle,
									 META_PACKET_NUM		packetNumber);

/*===========================================================================*/
/** @brief Delete the variable and assignment files
 *
 *   This function deletes the variable and assignment files from the given
 *   directory.
 *
 *	 @param[in]   directoryHandle    the handle of the directory which 
 *									 contains the MDI files to delete
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaVarDeleteFiles(META_FILE_DIR    directoryHandle);

/*===========================================================================*/
/** @brief Converts assign Handle to offset in the assignments file
 *
 *   This function either acquires and releases the semaphore or it is already
 *   acquired before the call
 *
 *   @param[in]  masterConHandle	Context number
 *   @param[in]  bShouldAcquireSem	should the function acquire the semaphore
 *									or it is already acquired
 *   @param[in]  indexEntry     	The entry to convert
 *   @param[out] pFileOffsetStart	Start offset of the entry
 *   @param[out] pFileOffsetEnd		End offset of the entry (inclusive)
 *   @return META_SUCCESS - If convert succeeded
 *	     failure status - Otherwise.
 */
/*===========================================================================*/
META_STATUS MetaVarConvertAssignToFileOffset(META_CONTEXT     masterConHandle,
											 XBOOL			  bShouldAcquireSem,
											 META_ASSIGNMENT  assignHandle,
											 META_FILE_OFF   *pFileOffsetStart,
											 META_FILE_OFF   *pFileOffsetEnd);

/*===========================================================================*/
/** @brief allocate GC resources  
*
*	This function allocates minimal Play Buffer & local buffer for GC
*
*	 @param[in]   masterConHandle	Master Context handle	
*
*   @return META_SUCCESS - If convert succeeded
*	     failure status - Otherwise.
*/
/*===========================================================================*/
META_STATUS	MetaVarAllocateGcResources(META_CONTEXT	masterConHandle);


/*===========================================================================*/
/** @brief free GC resources
*
*	This function free minimal Play Buffer & local buffer of GC
*
*	 @param[in]   masterConHandle	Master Context handle	
*
*   @return META_SUCCESS - If convert succeeded
*	     failure status - Otherwise.
*/
/*===========================================================================*/
META_STATUS	MetaVarFreeGcResources(META_CONTEXT	masterConHandle);

/*===========================================================================*/
/** @brief check if GC is needed in Assignment/Values files given truncate point  
*
*
*   @param[in]  masterConHandle		master Context number
*   @param[in]  truncatePoint		truncate point
*   @param[out] pBGcNeeded			is GC needed
*
*   @return META_SUCCESS 
*		
*/
/*===========================================================================*/
META_STATUS MetaVarTruncatePreGcHandling(META_CONTEXT masterConHandle, 
										 META_PACKET_NUM truncatePoint, 
										 XBOOL *pBGcNeeded);

/*===========================================================================*/
/** @brief perform GC on Assignments & Values files
*
*
*   @param[in]  masterConHandle		master Context number
*   @param[in]  gcStartPacket		the gc hole start packet
*   @param[in]  gcStartPacket		the gc hole end packet inclusive
*   @return META_SUCCESS 
*		
*/
/*===========================================================================*/
META_STATUS MetaVarGc	(META_CONTEXT		masterConHandle,
						 META_PACKET_NUM	gcStartPacket,
						 META_PACKET_NUM	gcEndPacket);

/*===========================================================================*/
/** @brief Update current position
 *
 *   If the next or prev are NULL b/c of segment boundaries, it updates them
 *   to the true next or prev.
 *
 *	 @param[in]   playConHandle    Play Context 
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaVarUpdateCurrentPos(META_CONTEXT			playConHandle);

/******************************************************************************
 *
 * MetaVarUpdateAppendPacketOffset -- updates the append packet offset 
 *
 *
 * INPUTS
 *		masterConHandle		Metadata Context for the recording
 *		LastPktBeforePadding	Last packet number before NULL padding.
 *		LastPktAfterPadding	Last packet number after NULL padding.
 *
 * OUTPUTS
 *		returns		
 *
 ******************************************************************************/
META_STATUS MetaVarUpdateAppendPacketOffset	(META_CONTEXT		masterConHandle,
									 		 META_PACKET_NUM    LastPktBeforePadding,
									 		 META_PACKET_NUM    LastPktAfterPadding);

/******************************************************************************
 *
 * MetaVarGetAppendPacketOffset --  
 *
 *
 * INPUTS
 *		masterConHandle			Metadata Context for the recording
 *		pLastPktBeforePadding	Last packet number before NULL padding.
 *		pLastPktAfterPadding	Last packet number after NULL padding.
 *
 * OUTPUTS
 *		returns		
 *
 ******************************************************************************/
META_STATUS	MetaVarGetAppendPacketOffset(
							META_CONTEXT		masterConHandle,
							META_PACKET_NUM		*pLastPktBeforePadding,
							META_PACKET_NUM		*pLastPktAfterPadding);

/******************************************************************************
 *
 * MetaVarGetAbsolutePktAndTime -- Given a packet number and time (relative to the 
 *								beginning of a specific part of the recording or append),  
 *								gets the absolute packet number and time from the 
 *								beginning of the shrec.  The logic used is that if the 
 *								requested packet number and time are 0, it returns
 *								the packet and time before padding, whereas if they
 *								are non-zero, it adds their values to the packet and
 *								time after padding.  The reasoning behind this is that if
 *								there are assignments stored at time 0, they need to be
 *								available at the beginning of playback (ie PMT).  Since
 *								the vfile includes the padding, the start of the vfile is
 *								at the packet/time before padding.  All other assignments
 *								at non-zero packet/time should be in alignment with
 *								the stream itself, thus are stored taking into
 *								account the padding.
 *								If pAbsolutePacketNumber is not NULL, then all
 *								of pRequestedPktNumber, pLastPktBeforePadding, and
 *								pFirstPktAfterPadding must be non-NULL.
 *								If pAbsoluteTime is not NULL, then all
 *								of pRequestedTime, pLastTimeBeforePadding, and
 *								pFirstTimeAfterPadding must be non-NULL.
 *
 * INPUTS
 *		pRequestedPktNumber 		Pointer to the packet number for which the absolute 
 *								packet number is requested
 *		pRequestedTime			Pointer to the time for which the absolute time is requested
 *		pLastPktBeforePadding		Last packet number before NULL padding.
 *		pLastTimeBeforePadding	Last time before NULL padding.
 * 		pFirstPktAfterPadding	  	First packet number after NULL padding.
 * 	  	pFirstTimeAfterPadding	  	First time after NULL padding (note this should be one more
 *								than lastTimeBeforePadding).
 *
 * OUTPUTS
 *		pAbsolutePacketNumber		
 *		pAbsoluteTime	
 *		returns					META_SUCCESS if successful
 *								META_FAILURE if pRequestedPktNumber was invalid
 *
 ******************************************************************************/
 META_STATUS MetaVarGetAbsolutePktAndTime(
							META_PACKET_NUM		*pRequestedPktNumber,
							META_TIME			*pRequestedTime, /* using "time" might cause compiler warnings */
							META_PACKET_NUM 	*pLastPktBeforePadding,
							META_TIME		 	*pLastTimeBeforePadding,
							META_PACKET_NUM 	*pFirstPktAfterPadding,
							META_TIME 			*pFirstTimeAfterPadding,
							META_PACKET_NUM 	*pAbsolutePacketNumber,
							META_TIME 			*pAbsoluteTime);

#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief Print information about a Play Context
 * 
 *   This function shows the current status of a Play Context.  It takes the semaphore and calls the appropriate stat
 *	function according to the recording type.
 *
 *	 @param[in]   playConHandle		Play Context
 *
 *	 @param[in]   fullStat			True to print a full report, False for a summary
 *
 */
/*===========================================================================*/
META_STATUS MetaVarPlayContextStat	(META_CONTEXT		playConHandle,
									 int				fullStat);
#endif

#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief Print information about a Record Context
 *
 *   This function shows the current status of a Context, and also of the Meta
 *   Manager in general.
 *
 *	 @param[in]   masterConHandle	Master Context handle	
 *
 *	 @param[in]   fullStat			True to print a full report, False for a summary
 *
 */
/*===========================================================================*/
META_STATUS MetaVarRecordContextStat	(META_CONTEXT		masterConHandle,
										 int				fullStat);
#endif

/*===========================================================================*/
/** @brief setting last mblock for append
*
* This function acquires and releases the context semaphore 
*
*   @param[in]  masterConHandle	Record Context number
*   @return META_SUCCESS - If succeeded
*	     failure status - Otherwise.
*/
/*===========================================================================*/
META_STATUS MetaVarSetMblockPropertiesForAppend	(META_CONTEXT		masterConHandle);

/*===========================================================================*/
/** @brief updates the last recorded entry from the record context to the 
* last mblock properties.
*
* This function acquires and releases the context semaphore 
*
*   @param[in]  masterConHandle	Record Context number
*   @return META_SUCCESS - If succeeded
*	     failure status - Otherwise.
*/
/*===========================================================================*/
META_STATUS MetaVarUpdateLastEntryToLastMblock(META_CONTEXT		masterConHandle);



/** @} 
    * End of group belonging
    */


#endif
