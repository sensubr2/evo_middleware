/******************************************************************************
 *
 * meta_xdt.h -- Meta XDAT source file
 *
 * This file contains utility functions used by XDAT component in order
 * to check the reliability of Meta Data files.
 *
 * Copyright (C) 2006 NDS.  All rights reserved.
 *
 *	last modified by Guy Benjamin Halfon
 *					 $Date: 22-05-06 18:17 $
 *					 $Revision: 1 $
 *
 ******************************************************************************/


/******************** TYPE DEFINITIONS ****************************************/

#ifndef _H_META_XDT
#define _H_META_XDT

#define INVALID_META_XDAT_HANDLE	0

/** @brief META_XDAT_STATUS defines return status from MDI XDAT tests
*/
typedef enum
{
	META_XDAT_SUCCESS = 0,
	META_XDAT_OS_ERROR,
	META_XDAT_SESSION_ALREADY_OPEN,
	META_XDAT_CAN_NOT_OPEN_SESSION,
	META_XDAT_CAN_NOT_CLOSE_SESSION,
	META_XDAT_FAIL_FILE_SYSTEM,
	META_XDAT_FILE_NOT_FOUND,
	META_XDAT_INVALID_HANDLE,
	META_XDAT_INVALID_DIR_NAME,
	META_XDAT_PRIMARY_FILE_MISSING,
	META_XDAT_SECONDARY_FILE_MISSING,
	META_XDAT_PRIMARY_AND_SECONDARY_FILES_MISSING,
	META_XDAT_CAN_NOT_CONVERT_TIME_TO_PACKET,
	META_XDAT_CAN_NOT_GET_PACKET_SIZE,
	META_XDAT_CAN_NOT_GET_LAST_TIME,
	META_XDAT_NO_PMT_AT_BEGIN_OF_EVENT,
	META_XDAT_CAN_NOT_GET_PMT_INFO,
	META_XDAT_BROKEN_LINK_LIST,
	META_XDAT_INVALID_INDEX_ENTRY,
	META_XDAT_FOUND_KP_WITH_NO_PECM,
	META_XDAT_CAN_NOT_READ_MDI_DATA,
	META_XDAT_WRONG_ASSIGNMENT_VALUE_OFFSET
} META_XDAT_STATUS;

/** @brief META_XDAT_HANDLE defines the XDAT handle to be used when calling XDAT MDI tests
*/
typedef XULONG	META_XDAT_HANDLE;

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/



/*===========================================================================*/
/**	  @brief Opens XDAT session and MDI files to activate XDAT tests on 
 *           MDI files on specific directory
 *    @param[in] pDirPathName  Full directory path name 
 *    @param[out] pHandle  meta XDAT handle to handle the session of tests
 *    @return META_SUCCESS if MDI files were opened 
 *    @return META_XDAT_TOO_MANY_OPEN_SESSIONS if the max XDAT open session 
 *                                             reached
 *    @return META_XDAT_INVALID_DIR_NAME if the name that was give is not 
 *                                       directory
 *
 */
/*===========================================================================*/

META_XDAT_STATUS MetaXdatOpenEventSession(char   		   *pDirPathName, 
										  META_XDAT_HANDLE *pHandle);



/*===========================================================================*/
/**	  @brief checks the existence of MDI files, it make the follow check:
 *			 - Checking that all the primary files are exists
 *		     - Checking that If one of the secondary files is not exist then 
 *		       all the secondary files must not be existed
 *		     - Checking that if the secondary files set is existed then the 
 *		       primary must be existed as well.
 *    @param[in] handle  XDAT handle which represent full path for directory 
 *                       with MDI files 
 *    @return META_SUCCESS if success 
 *    @return META_XDAT_INVALID_HANDLE if XDAT handle is not valid 
 *    @return META_XDAT_INVALID_DIR_NAME if the name that was give is not 
 *                                       directory
 *    @return META_XDAT_PRIMARY_FILE_MISSING if at least one of the  
 *							    			 primary files is missing	
 *    @return META_XDAT_SECONDARY_FILE_MISSING if at least one of the 
 *											   secondary files is missing	
 *    @return META_XDAT_PRIMARY_AND_SECONDARY_FILES_MISSING if at least one 
 *															of the primary and one 
 *															one of the secondary 
 *															files is missing
 */
/*===========================================================================*/

META_XDAT_STATUS MetaXdatMdiFilesExistenceCheck(META_XDAT_HANDLE handle);



/*===========================================================================*/
/**	  @brief gets the event last time stored as appears in the MDI index file. 
 *    @param[in] handle  XDAT handle which represent full path for directory 
 *                       with MDI files 
 *    @param[out] pEventLastTime The event last time as appears in the MDI
 *                               index file
 *    @return META_SUCCESS if success 
 *    @return META_XDAT_INVALID_HANDLE if XDAT handle is not valid 
 *    @return META_XDAT_INVALID_DIR_NAME if the name that was give is not 
 *                                       directory
 *    @return META_XDAT_CAN_NOT_GET_LAST_TIME
 *    @pre The assumption is that this function is called to events that 
 *         were already recorded.
 *    @pre Events that were part of RB are chopped and saved before calling 
 *         this function since the MDI doesn not know the event boundaries while
 *         in RB.
 */
/*===========================================================================*/

META_XDAT_STATUS MetaXdatGetLastTime	(META_XDAT_HANDLE	handle,
										 XULONG			   *pEventLastTime);


/*===========================================================================*/
/**	  @brief Returns the stream file size according to the index file. It 
 *           calculates the number of packets in the stream according to the 
 *           first and last index in the stream and multiples it with packet 
 *           size. 
 *           XDAT should takes into account when comparing the file size given 
 *           by the MDI and this that is given by XTVFS that they may a little 
 *           bit different since the record drive truncates the stream file 
 *           at the end and the MDI is not aware.
 *    @param[in] handle  XDAT handle which represent full path for directory 
 *                       with MDI files 
 *    @return META_SUCCESS if success 
 *    @return META_XDAT_INVALID_HANDLE if XDAT handle is not valid 
 *    @return META_XDAT_INVALID_DIR_NAME if the name that was give is not 
 *                                       directory
 *    @return META_XDAT_CAN_NOT_CONVERT_TIME_TO_PACKET if MDI can not convert
 *                                                     time to packet
 *    @return META_XDAT_CAN_NOT_GET_PACKET_SIZE if MDI can not get packet size
 *    @pre Chop and save is not active while calling this function
 */
/*===========================================================================*/

META_XDAT_STATUS MetaXdatGetStreamFileSize(META_XDAT_HANDLE handle, 
										   XULONG			*pFileSize);


/*===========================================================================*/
/**	  @brief Checks that there a PMT at beginning of the stream - at the cut 
 *           point in case of RB or chooped and saved event or packet 0 for 
 *           the other cases
 *    @param[in] handle  XDAT handle which represent full path for directory 
 *                       with MDI files 
 *    @return META_SUCCESS if success 
 *    @return META_XDAT_INVALID_HANDLE if XDAT handle is not valid 
 *    @return META_XDAT_INVALID_DIR_NAME if the name that was give is not 
 *                                       directory
 *    @return META_XDAT_CAN_NOT_GET_PMT_INFO if can not read PMT info from
 *										     meta_var
 *    @return META_XDAT_NO_PMT_AT_BEGIN_OF_EVENT if no PMT at the beginning
 *                                               of the event
 *    @pre Chop and save is not active while calling this function
 */
/*===========================================================================*/
META_XDAT_STATUS MetaXdatCheckFirstPmt(META_XDAT_HANDLE handle); 


/*===========================================================================*/
/**	  @brief Checks that the link list is not broken. It checks that there
 *           is not cycle inside the assignment link list and for each 
 *           varibale it also checks that there is no cycle in the variable 
 *           link list.
 *           It also checks that all assignment can be read 
 *           This function does not check that there are assignments that 
 *           are not connected to the link list and to their varibale link 
 *           list
 *    @param[in] handle  XDAT handle which represent full path for directory 
 *                       with MDI files 
 *    @return META_SUCCESS if success 
 *    @return META_XDAT_INVALID_HANDLE if XDAT handle is not valid 
 *    @return META_XDAT_INVALID_DIR_NAME if the name that was give is not 
 *                                       directory
 *    @return META_XDAT_BROKEN_LINK_LIST if cycle was found in the link
 *                                       list
 *    @pre Chop and save is not active while calling this function
 */
/*===========================================================================*/
META_XDAT_STATUS MetaXdatCheckLinkList(META_XDAT_HANDLE handle);


/*===========================================================================*/
/**	  @brief Checks for each assignment that:
 *           its offset + its length = next assignment offset
 *    @param[in] handle  XDAT handle which represent full path for directory 
 *                       with MDI files 
 *    @return META_SUCCESS if success 
 *    @return META_XDAT_INVALID_HANDLE if XDAT handle is not valid 
 *    @return META_XDAT_CAN_NOT_READ_ASSIGNMENT_DATA if can not read assignment 
 *                                                   info
 *    @return META_XDAT_WRONG_ASSIGNMENT_VALUE_OFFSET if found wrong assignment 
 *                                                    value's offset
 *    @pre Chop and save is not active while calling this function
 */
/*===========================================================================*/
META_XDAT_STATUS MetaXdatCheckAssignmentValueOffset(META_XDAT_HANDLE handle);


/*===========================================================================*/
/**	  @brief Checks the indexes in the MDI filesthe packet number and time 
 *           increase between 2 entreis and that the gap bewteen 2 entries is 
 *           not more than 1.5 second.
 *    @param[in] handle  XDAT handle which represent full path for directory 
 *                       with MDI files 
 *    @return META_SUCCESS if success 
 *    @return META_XDAT_INVALID_HANDLE if XDAT handle is not valid 
 *    @return META_XDAT_INVALID_INDEX_ENTRY if invalid index entry was found
 *    @pre Chop and save is not active while calling this function
 */
/*===========================================================================*/
META_XDAT_STATUS MetaXdatCheckIndexEntries(META_XDAT_HANDLE handle);


/*===========================================================================*/
/**	  @brief Checks hat each KP has corresponding PECM
 *    @param[in] handle  XDAT handle which represent full path for directory 
 *                       with MDI files 
 *    @return META_SUCCESS if success 
 *    @return META_XDAT_INVALID_HANDLE if XDAT handle is not valid 
 *    @return META_XDAT_CAN_NOT_READ_CA_INFO can not read CA info from MDI file
 *    @return META_XDAT_FOND_KP_WITH_NO_PECM found KP without PECM
 *    @pre Chop and save is not active while calling this function
 */
/*===========================================================================*/
META_XDAT_STATUS MetaXdatCheckPecmExistenceForAllKp(META_XDAT_HANDLE handle);


/*===========================================================================*/
/**	  @brief Closes XDAT session and MDI files to de-activate XDAT tests on 
 *           MDI files on specific directory
 *    @param[in] handle  XDAT handle which represent full path for directory 
 *                       with MDI files 
 *    @return META_SUCCESS if success 
 *    @return META_XDAT_INVALID_HANDLE if XDAT handle is not valid 
 *    @return META_XDAT_CAN_NOT_CLOSE_MDI_FILES if MDI files can not be closed
 */
/*===========================================================================*/

META_XDAT_STATUS MetaXdatCloseEventSession(META_XDAT_HANDLE handle);


#endif
