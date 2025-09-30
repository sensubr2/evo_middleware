/*****************************************************************************
*  Copyright (c) 2013  : Cisco Video Technologies Pvt Ltd.,
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PVR XTV Interface
*  Task/Module Name    : PVR XTV Util
*
*  Description         : Interfaces for Property and Program updates between XTV/Recorder
*                        and PVR DB
*
******************************************************************************/

#ifndef __INC_DB_XTVUTIL_H__
#define __INC_DB_XTVUTIL_H__

#include "dp_query.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DBP_INVALID_SESSION_HANDLE          (0xFFFFFFFF)

#define DBP_INVALID_SESSION_HANDLE          (0xFFFFFFFF)
#define DBP_PLANNER_SESSION_HANDLE_OFFSET   (0x10000000)
#define DBP_SESSION_HANDLE_MAX_COUNT        (0x000FFFFF)
#define DBP_SESSION_SLOT_MASK               (0x0FF00000)
#define DBP_SESSION_SLOT_OFFSET             (0x14) /* To move the slot to 20 bits left */

#define DBP_GET_SLOT_INDEX_FROM_SESSION_HANDLE(H)   ((H & DBP_SESSION_SLOT_MASK) >> DBP_SESSION_SLOT_OFFSET)
#define DBP_CREATE_PLANNER_SESSION_HANDLE(H,S,C)    (H = ((DBP_PLANNER_SESSION_HANDLE_OFFSET | ((S&0xFF)<<DBP_SESSION_SLOT_OFFSET)) | ((++C)&DBP_SESSION_HANDLE_MAX_COUNT)))

/************* Structures and Typedefs  **********************/

typedef struct _dbp_xtv_where_prop_
{
    XULONG  property_id;                            /* XCatalog Property ID (E_XCATALOG_PROP_) available in x37_ctlg.h */
    union
    {
        XULONG  integer_value;      /* XUCHAR, XBOOL, USHORT is also placed here */
        XUCHAR  *char_value;        /* string values */
    } data;
} DBP_XTV_WHERE_PROP;

/*************************** SESSION RELATED API *****************************/

/*****************************************************************************
*
* Function Name :   DBP_CreateSession
* Description   :   Create the session in PVR DB - for the requested client.
*
* Parameters    :   _out_ *session_handle
*
* Returns       :   XSTATUS
*
*****************************************************************************/
XSTATUS DBP_CreateSession(_in_ DBP_DB_TYPE db_type, _out_ XULONG *session_handle);

/*****************************************************************************
*
* Function Name :   DBP_UpdatePropertyInSession
* Description   :   1. One session can hold multiple program IDs and each program ID can hold several property updates.
*                   2. ONLY if any changes in the property, it should be notified to PVR DB.
*                       i.e: If the property holds the same value (Val = 'X') as the previous value (Val = 'X'),
*                            Recorder SHOULD NOT call this interface.
*
* Parameters    :   _out_ *session_handle
*
* Returns       :   XSTATUS
*
*****************************************************************************/
XSTATUS DBP_UpdatePropertyInSession(_in_ XULONG session_handle,
                                    _in_ XULONG id,
                                    _in_ DBP_XTV_CONTENT_ELEMENT *content_element);

#ifdef ENABLE_SINGLE_XTV_PROPERTY_UPDATE_TO_PVRDB
/*****************************************************************************
*
* Function Name :   DBP_UpdateIndividualProperty
* Description   :   Designed to update single property into PVR DB.
*                    1. ONLY if any changes in the property, it should be notified to PVR DB.
*                       i.e: If the property holds the same value (Val = 'X') as the previous value (Val = 'X'),
*                            Recorder SHOULD NOT call this interface.
*
* Parameters    :   1. program id
*                   2. xtv property to be updated to pvr db.
*
* Returns       :   XSTATUS
*
*****************************************************************************/
XSTATUS DBP_UpdateIndividualProperty(_in_ XULONG program_id,
                                     _in_ DBP_XTV_CONTENT_ELEMENT *content_element);

#endif /* ENABLE_SINGLE_XTV_PROPERTY_UPDATE_TO_PVRDB */

/*****************************************************************************
*
* Function Name :   DBP_UpdatePropertyInSession
* Description   :   1. Writes all the data sent in the PVR_DB_UpdatePropertyInSession() to DB.
*                   2. Frees all the memory allocated - so far - for this session
*                   3. Closes the session in PVR DB
*
* Parameters    :   _in_ session_handle
*                   _in_ commit or not to commit
*
* Returns       :   XSTATUS
*
*****************************************************************************/
XSTATUS DBP_CloseSession(_in_ XULONG session_handle,_in_ XBOOL commit);


/************************* NON SESSION RELATED API ***************************/

/*****************************************************************************
*
* Function Name :   DBP_GetPlannerProgramID
* Description   :   Get/Generates the Unique/Non-Recyclable - next available
*                   Program Identifier Count from PVR DB
*
* Parameters    :   _out_ *program_id
*
* Returns       :   XSTATUS
*
*****************************************************************************/

XSTATUS DBP_GetPlannerProgramID(_out_ XULONG *id);

/*****************************************************************************
*
* Function Name :   DBP_GetSignupProgramID
* Description   :   Get/Generates the Unique/Non-Recyclable - next available
*                   Program Identifier Count from PVR DB
*
* Parameters    :   _out_ *program_id
*
* Returns       :   XSTATUS
*
*****************************************************************************/

XSTATUS DBP_GetSignupProgramID(_out_ XULONG *id);

#ifdef ENABLE_SYNC_AND_GO
/*****************************************************************************
*
* Function Name 	 :   DBP_GetTranscodeTransID
* Description  	 :   Get/Generates the Unique/Non-Recyclable - next available
*                   	     Program Identifier Count from PVR DB(TRANSCODE TABLE)
*
* Parameters    	 :   _out_ *program_id
*
* Returns       	 :   XSTATUS
*
*****************************************************************************/
XSTATUS DBP_GetTranscodeTransID(_out_ XULONG *id);

XSTATUS DBP_GetTransSignupProgramID(_out_ XULONG *id);

#endif

/*****************************************************************************
*
* Function Name :   DBP_AddProgram
* Description   :   Add Program IDs to PVR DB
*
* Parameters    :   _in_ num_of_program_ids
*                   _in_ *program_id list
*
* Returns       :   XSTATUS
*
*****************************************************************************/

XSTATUS DBP_AddProgram(_in_ DBP_DB_TYPE db_type, _in_ XULONG num_of_ids, _in_ XULONG *id);


/*****************************************************************************
*
* Function Name :   DBP_DeleteProgram
* Description   :   deprecated : Use DBP_DeleteContentEx
*                   Delete Program IDs from PVR DB
*
* Parameters    :   _in_ num_of_program_ids
*                   _in_ *program_id list
*
* Returns       :   XSTATUS
*
*****************************************************************************/

XSTATUS DBP_DeleteProgram(_in_ DBP_DB_TYPE db_type, _in_ XULONG num_of_ids, _in_ XULONG *id);

/*****************************************************************************
*
* Function Name :   DBP_IsXTVPropertyUpdateSupported
* Description   :   Checks if this XTV prop is supported in EMD also
*                   checks if cross component update is supported
*
* Parameters    :   _in_ prop - E_XCATALOG_PROP_***
*
* Returns       :   XBOOL - TRUE for yes, FALSE for NO
*
*****************************************************************************/
XBOOL DBP_IsXTVPropertyUpdateSupported(XULONG prop);

/*****************************************************************************
*
* Function Name :   DBP_SessionSignupGetContent
* Description   :   Gets values of properties if possible from session
*                       temporary buffer, or from signup db
*
* Parameters    :   _in_ session_handle : if invalid, data will be obtained
*                                           from signup db. If valid
*                                           first buffer will be tried and on
*                                           its failure it goes to db
*                   _in_ signup_id : signup id for which data to be obtained
*                   _in_ filter : a string which contains the filter clause to
*                                   be applied while querying database. If
*                                   provided NULL, data provider will generate
*                                   default filter clause where signup id is..
*                   _in_out_ num_of_content_element :
*                                           = 1, when filter is
*                                           not used, as in buffer multiple
*                                           results can't be fetched.
*                                           >= 1, when filter is used. This
*                                           number can be obtained using
*                                           DBP_SignupGetContentResultCount()
*                                           Output number of results will be
*                                           filled in this param itself
*
*                   _out_ content_element - where property ids of request to be
*                                           filled. If char, string, data are
*                                           requested, then ONLY SHOULD USE
*                                           private_value ONLY, since
*                                           char_value cant pass size of
*                                           buffer allocated
*
* Returns       :   XSTATUS
*
*****************************************************************************/

XSTATUS DBP_SessionSignupGetContent(_in_ XULONG session_handle,
                                        _in_ XULONG signup_id,
                                        _in_ XUCHAR *filter,
                                        _in_out_ XULONG *num_of_content_element,
                                        _in_out_ DBP_XTV_CONTENT_ELEMENT *content_element);

/*****************************************************************************
*
* Function Name :   DBP_GetSignupPropertyName
* Description   :   Gets database column name for the corresponding xtv
*                   property
*
* Parameters    :   _in_ property_id - xtv signup property id
*
* Returns       :   NULL if no match found, non-null when found
*
*****************************************************************************/

XUCHAR *DBP_GetSignupPropertyName(_in_ XULONG property_id);

/*****************************************************************************
*
* Function Name :   DBP_SignupFormatWhereQuery
* Description   :   Creates the where query's single property part
*                   Ex: For integer - "<column name> = <value>"
*                       For string - "<column name> = <string>"
*                       For boolean - "(<column name> & <position mask>) =
*                                                           <XTRUE/XFALSE>"
*
* Parameters    :   _in_ where_prop : property_id - xtv property id
*                                     data - union in which corresponding
*                                               value to be filled
*                                               (XUCHAR* must be null terminated string)
*
* Returns       :   length of string formed
*
*****************************************************************************/

XULONG DBP_SignupFormatWhereQuery(_in_ DBP_XTV_WHERE_PROP *where_prop, _out_ XUCHAR *query);

/*****************************************************************************
*
* Function Name :   DBP_GetEpisodeNumberFromEventTitle
* Description   :   wraper for DBP_UTIL_GetEpisodeNumberFromEventTitle
* Parameters    :   _in_ event_title: string to search for episode number
*                   _in_ length: length of sreach string
*
* Returns       :   XULONG - episode number --> if available
*                            0 --> if not available
*
*****************************************************************************/
XULONG DBP_GetEpisodeNumberFromEventTitle(XUCHAR *event_title, XUSHORT length);

#ifdef __cplusplus
}
#endif
#endif /* __INC_DB_XTVUTIL_H__ */


