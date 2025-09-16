/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  ===========================================================================
  VSS file:    $Workfile: xinfo.h $    $Revision: 22 $
  VSS last change:    $Author: Snovogro $    $Date: 9/22/04 7:09p $    $Modtime: 9/22/04 12:56p $

\*****************************************************************************/

#ifndef TRANSCODE_DB_H
#define TRANSCODE_DB_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdb.h"
#include "xinfo.h"
#include "ctlg_msp.h"
#include "ctlg.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef XDB_CURSOR *TRANSCODE_DBCURSOR;
typedef XDB_CLIENT *TRANSCODE_DBCLIENT;

typedef XUSHORT	TRANSCODE_DBPROGHANDLE;
//typedef XUSHORT	XRECHANDLE;

//typedef XDB_FILTER filterFUNC;
//typedef XDB_SORT sortFUNC;

typedef int TRANSCODE_DB_PROP;
typedef int TRANSCODE_PROP;
typedef int TRANSCODE_DB_INTERNAL_PROP	;

#ifdef CONFIG_PROJECT_XTRANSCODE_MAX_ENTRIES
#define XTRANSCODE_MAX_SIZE_INCREASE                    (1)
#else  /* CONFIG_PROJECT_XTRANSCODE_MAX_ENTRIES */
#define XTRANSCODE_MAX_SIZE_INCREASE                    (0)
#endif  /* CONFIG_PROJECT_XTRANSCODE_MAX_ENTRIES */

#define XTV_PROJECT_TRANSCODE_DB_SCHEMA_VERSION  (8 + XTRANSCODE_MAX_SIZE_INCREASE)        /*Data Base version*/

//typedef XDB_FILTER filterFUNC;
//typedef XDB_SORT sortFUNC;


#define MAX_TRANSCODE_INDEXES 45/*TODO - check the exact number we need */
/* = 26 Initial + 4 for Master Planner + 4 For Slave Planner + 1 more ... */

typedef enum{
	E_TRANSCODE_PROP_INTERNAL_PROGRAM_ID,
	E_TRANSCODE_PROP_INTERNAL_NULLMAP,
	E_TRANSCODE_PROP_INTERNAL_BOOL_PROPERTIES,
	E_TRANSCODE_PROP_SOURCE_REC_PROG_ID,
	E_TRANSCODE_PROP_SOURCE_PROG_HANDLE,
	E_TRANSCODE_PROP_PROFILE_ID,
	E_TRANSCODE_PROP_BOOKING_CLIENT_NAME,
	E_TRANSCODE_PROP_BOOKING_STATUS,
	E_TRANSCODE_PROP_ERROR_REASON,
	E_TRANSCODE_PROP_PROGRAM_SIZE_KB,
	E_TRANSCODE_PROP_LAST_POSITION,
	E_TRANSCODE_PROP_TRANSFERRING_CLIENTS,
	E_TRANSCODE_PROP_LICENSE_BLOB,
	E_TRANSCODE_PROP_LICENSE_BLOB_LENGTH,
	E_TRANSCODE_PROP_SUB_LICENSE_INDEX,
	E_TRANSCODE_PROP_SUB_LICENSE_INDEX_LENGTH,
	E_TRANSCODE_PROP_DURATION_REAL,
	E_TRANSCODE_PROP_BOOKING_TIME,
	E_TRANSCODE_PROP_BOOKING_TYPE,
	E_TRANSCODE_PROP_BOOKING_CLIENT_ID,
	E_TRANSCODE_PROP_DISK_QUOTA_ID,
	E_TARNSCODE_PROP_DISK_LABEL,
	E_TRANSCODE_PROP_FILE_NAME,
	E_TRANSCODE_PROP_UNIQUE_DISK_ID,
	E_TRANSCODE_PROP_EXPIRATION_TIME,
    E_TRANSCODE_PROP_MSP_SESSION_CONFIG_OPTIONS,
    E_TRANSCODE_PROP_MSP_LIST_POSITION,
    E_TRANSCODE_PROP_MSP_SESSION_TYPE,
    E_TRANSCODE_PROP_MSP_SESSION_SUSPEND_REASON,
    E_TRANSCODE_PROP_MSP_SESSION_RESUME_ORDER,
    E_TRANSCODE_PROP_MSP_SESSION_LAST_ERROR,
    E_TRANSCODE_PROP_MSP_SESSION_STATE,
    E_TRANSCODE_PROP_CONTENT_PARTIAL_STATUS,
    E_TRANSCODE_LICENSE_EXPIRATION_TIME,
    E_TRANSCODE_PROP_TOTAL_TRANSFER_COUNT,
    E_TRANSCODE_PROP_AUDIO_LANGUAGE,
    E_TRANSCODE_PROP_AUDIO_ENCODING_TYPE,
    E_TRANSCODE_PROP_TRANSFERRED_TO_DEVICE,
    E_TRANSCODE_PROP_TRANSFORM_COMPLETION_TIME,
    E_TRANSCODE_PROP_MSP_SCHEDULE_REASON,
    E_TRANSCODE_PROP_CURRENT_TRANSFER_COUNT,
    E_TRANSCODE_PROP_MSP_REORDER_STATUS,
    E_TRANSCODE_PROP_TRANSFORM_PERCENTAGE,
    E_TRANSCODE_PROP_SUBTITLE_LANGUAGE,
    E_TRANSCODE_PROP_SUBTITLE_ENCODING_TYPE,
    E_TRANSCODE_PROP_TRANSCODE_SIGNUP_ID,
    E_TRANSCODE_PROP_SERIES_ID,
    E_TRANSCODE_PROP_IS_LINKED_TO_SERIES,
	E_TRANSCODE_PROP_INTERNAL_LAST
}E_TRANSCODE_INTERNAL_PROP;

typedef enum _BOOL_BITS_BITMASK {
    BIT_PROP_STRATEGY_TRANSCODE = 0,
    BIT_PROP_IS_QUOTA_RESERVED = 1,
    BIT_PROP_IS_DELETED = 2,
    BIT_PROP_IS_FAILED = 3,
    BIT_PROP_IS_SRC_CONTENT_READY = 4,
    BIT_PROP_IS_MSP_SESSION_TO_BE_STARTED = 5,
    BIT_PROP_IS_PLAYING = 6,
    BIT_PROP_IS_TO_BE_REMOVED = 7,
    BIT_PROP_IS_SESSION_TO_BE_RESUMED = 8,
    BIT_PROP_IS_BEING_TRANSFERRED = 9,
    BIT_PROP_IS_LINKED_TO_SERIES = 10,
    BIT_PROP_IS_RB_EVENT_TRANSCODE=11   /*used to indicate if transcoding initiated on RB event*/
} BOOL_BITS_BITMASK;

#define XTRANSCODE_NULLMAP_SIZE			7
#define TRANSCODE_MAX_CLIENT_NAME		32
#define TRANSCODE_MAX_LICENSE_BLOB_LEN		(4*1024)
#define TRANSCODE_MAX_SUB_LICENSE_BLOB_LEN	32
#define  TRANSCODE_MAX_LANG_SIZE 4


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Init(void);
/*!<
  \Description: initialize the DataBase.
				This function is called, at system initialization time,
				to initialize the DataBase.
  \Parameters:
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Term(void);
/*!<
  \Description: terminate the Data Base
				This function is called, at termination time.
  \Parameters:
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Open(TRANSCODE_DBCURSOR *cursor);
/*!<
  \Description: opens the database
				NOTE: this function is depricated and should no longer be used
				This function is called any time
				a user wants to open the database
  \Parameters:
      \- cursor :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Close(TRANSCODE_DBCURSOR cursor);
/*!<
  \Description: closes the Data Base
				NOTE: this function is depricated and should no longer be used
				This function closes the Data Base for a user
  \Parameters:
      \- cursor :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_ClientAdd(TRANSCODE_DBCLIENT *client);
/*!<
  \Description:
  \Parameters:
      \- client :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_ClientRemove(TRANSCODE_DBCLIENT client);
/*!<
  \Description:
  \Parameters:
      \- client :
  \Returns:
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_CursorAdd(TRANSCODE_DBCLIENT client, TRANSCODE_DBCURSOR *cursor);
/*!<
  \Description:
  \Parameters:
      \- client :
      \- cursor :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_CursorRemove(TRANSCODE_DBCURSOR cursor);
/*!<
  \Description:
  \Parameters:
      \- cursor :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_CursorGetClient(TRANSCODE_DBCURSOR cursor, TRANSCODE_DBCLIENT *client);
/*!<
  \Description:
  \Parameters:
      \- cursor :
      \- client :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_SetIndex(TRANSCODE_DBCURSOR cursor, XUSHORT index_id);
/*!<
  \Description:
  \Parameters:
      \- cursor :
      \- index_id :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_GetIndex(TRANSCODE_DBCURSOR cursor, XUSHORT *index_id);
/*!<
  \Description:
  \Parameters:
      \- cursor :
      \- index_id :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Close_Program_Handles(TRANSCODE_DBCURSOR db_cursor);
/*!<
  \Description:
  \Parameters:
      \- db_cursor :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Lock(TRANSCODE_DBCLIENT client);
/*!<
  \Description: locks the Data Base
				This function locks the Data Base
  \Parameters:
      \- client :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Unlock(TRANSCODE_DBCLIENT client);
/*!<
  \Description: unlocks the Data Base
				This function unlocks the Data Base
  \Parameters:
      \- client :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/



/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_New_Program(TRANSCODE_DBCURSOR cursor,
								  TRANSCODE_DBPROGHANDLE *prog_handle);
/*!<
  \Description: creates new program
  \Parameters:
      \- cursor :
      \- prog_handle :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Get_Num_Items(TRANSCODE_DBCURSOR cursor, XULONG *num);
/*!<
  \Description: returns the number of records in the filter
  \Parameters:
      \- cursor :
      \- num :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Get_Item(TRANSCODE_DBCURSOR cursor,
							   TRANSCODE_DBPROGHANDLE *prog_handle,
							   XULONG num);
/*!<
  \Description: This function searches for the program and returns
				its program handle (if found)
  \Parameters:
      \- cursor :
      \- prog_handle :
      \- num :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Delete(TRANSCODE_DBCURSOR db_cursor,TRANSCODE_DBPROGHANDLE prog_handle);
/*!<
  \Description: This function actually deletes the Data Base
  \Parameters:
      \- name :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Clever_Refresh(TRANSCODE_DBCURSOR db_cursor,
									 TRANSCODE_DBPROGHANDLE prog_handle);
/*!<
  \Description:	refeshes the filter actions :
				1 -add 2 - delete 3 - change prop
   \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- action :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

#if 0


/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Filter_Sort(TRANSCODE_DBCURSOR cursor,
								  filterFUNC filter,
								  sortFUNC sort);
/*!<
  \Description: This function does filtering and sorting
  \Parameters:
      \- cursor :
      \- filter :
      \- sort :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Get_Filter_Sort(TRANSCODE_DBCURSOR cursor,
									  filterFUNC *filter,
									  sortFUNC *sort);
/*!<
  \Description: This function returns pointers to filter and sort
				test functions of application
  \Parameters:
      \- cursor :
      \- filter :
      \- sort :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Set_Filter_Sort(TRANSCODE_DBCURSOR db_cursor,
									  filterFUNC filter,
									  sortFUNC sort);
/*!<
  \Description: sets filter and sort
  \Parameters:
      \- db_cursor :
      \- filter :
      \- sort :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

#endif

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Is_Initialized(TRANSCODE_DBCURSOR cursor,
									 TRANSCODE_DBPROGHANDLE prog_handle,
									 TRANSCODE_PROP xcat_prop_num,
									 XBOOL *what);
/*!<
  \Description: This function tells whether the property
				of a record is initialized
  \Parameters:
      \- cursor :
      \- prog_handle :
      \- prop_num :
      \- what :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_ConvertProperty(TRANSCODE_PROP catProp,
									  TRANSCODE_DB_PROP* pInfoProp,
									  XUCHAR* pBit);
/*!<
  \Description: converts XCATALOG_PROP properties to TRANSCODE_DB_PROP properties.
				If it is boolean property - returns bit in TRANSCODE_DB_PROP property,
				where it is stored
  \Parameters:
      \- catProp :		property to convert
      \- pInfoProp :	converted property
      \- pBit :			bit of the pInfoProp (for boolean property only)
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_GetPropInfo(TRANSCODE_DBCURSOR	db_cursor,
								  TRANSCODE_PROP xcat_prop_num,
								  XUSHORT	*prop_max_len,
								  XPROP_TYPE *prop_type);
/*!<
  \Description:
  \Parameters:
      \- db_cursor :
      \- xcat_prop_num :
      \- prop_max_len :
      \- prop_type :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Read_Prop_Num(TRANSCODE_DBCURSOR cursor,
									TRANSCODE_DBPROGHANDLE prog_handle,
									TRANSCODE_PROP xcat_prop_num,
									XULONG *val);
/*!<
  \Description: reads the number property from the Data Base
  \Parameters:
      \- cursor :
      \- prog_handle :
      \- prop_num :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Write_Prop_Num(TRANSCODE_DBCURSOR cursor,
									 TRANSCODE_DBPROGHANDLE prog_handle,
									 TRANSCODE_PROP xcat_prop_num,
									 XULONG val);
/*!<
  \Description: This function writes the number property
  \Parameters:
      \- cursor :
      \- prog_handle :
      \- prop_num :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Read_Prop_Str(TRANSCODE_DBCURSOR cursor,
									TRANSCODE_DBPROGHANDLE prog_handle,
									TRANSCODE_PROP xcat_prop_num,
									XUCHAR *val);
/*!<
  \Description: This function reads the string property
  \Parameters:
      \- cursor :
      \- prog_handle :
      \- prop_num :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Write_Prop_Str(TRANSCODE_DBCURSOR cursor,
									 TRANSCODE_DBPROGHANDLE prog_handle,
									 TRANSCODE_PROP xcat_prop_num,
									 XUCHAR *str);
/*!<
  \Description: This function writes the string property
  \Parameters:
      \- cursor :
      \- prog_handle :
      \- xcat_prop_num :
      \- str :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Read_Prop_Data(TRANSCODE_DBCURSOR cursor,
									 TRANSCODE_DBPROGHANDLE prog_handle,
									 TRANSCODE_PROP xcat_prop_num,
									 XDATA *val);
/*!<
  \Description: reads the data property from the Data Base
  \Parameters:
      \- cursor :
      \- prog_handle :
      \- xcat_prop_num :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Read_Prop_XI64(TRANSCODE_DBCURSOR cursor,
									 TRANSCODE_DBPROGHANDLE prog_handle,
									 TRANSCODE_PROP xcat_prop_num,
									 XI64 *pVal);
/*!<
  \Description: reads the XI64 property from the Data Base
  \Parameters:
      \- cursor :
      \- prog_handle :
      \- xcat_prop_num :
      \- pVal :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Write_Prop_Data(TRANSCODE_DBCURSOR cursor,
									  TRANSCODE_DBPROGHANDLE prog_handle,
									  TRANSCODE_PROP xcat_prop_num,
									  XDATA *val);
/*!<
  \Description: This function writes the number property
  \Parameters:
      \- cursor :
      \- prog_handle :
      \- xcat_prop_num :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Write_Prop_XI64(TRANSCODE_DBCURSOR cursor,
									  TRANSCODE_DBPROGHANDLE prog_handle,
									  TRANSCODE_PROP xcat_prop_num,
									  XI64*	val);
/*!<
  \Description: This function writes the XI64 property
  \Parameters:
      \- cursor :
      \- prog_handle :
      \- xcat_prop_num :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Read_Prop_Bool(TRANSCODE_DBCURSOR db_cursor,
									 TRANSCODE_DBPROGHANDLE prog_handle,
									 TRANSCODE_PROP	xcat_prop_num,
									 XBOOL *val);
/*!<
  \Description: reads boolean property from DB
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- xcat_prop_num :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Write_Prop_Bool(TRANSCODE_DBCURSOR db_cursor,
									  TRANSCODE_DBPROGHANDLE prog_handle,
									  TRANSCODE_PROP xcat_prop_num,
									  XBOOL	val);
/*!<
  \Description: writes boolean property to DB
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- xcat_prop_num :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

PUBFUNC XSTATUS TRANSCODE_DB_Refresh(TRANSCODE_DBCURSOR db_cursor) ;

PUBFUNC XSTATUS TRANSCODE_DB_Filter_Sort(TRANSCODE_DBCURSOR db_cursor,
								  filterFUNC filter,
								  sortFUNC sort);

PUBFUNC XSTATUS TRANSCODE_DB_Clean_Filter(TRANSCODE_DBCURSOR db_cursor,
								   XBOOL f,
								   XBOOL s);
PUBFUNC XSTATUS TRANSCODE_DB_Set_Filter_Sort(TRANSCODE_DBCURSOR db_cursor,
									  filterFUNC filter,
									  sortFUNC sort);
PUBFUNC XSTATUS TRANSCODE_DB_Get_Filter_Sort(TRANSCODE_DBCURSOR db_cursor,
										  filterFUNC *filter,
										  sortFUNC *sort);
PUBFUNC XSTATUS TRANSCODE_DB_Set_Id(TRANSCODE_DBCURSOR db_cursor,XULONG num);

PUBFUNC XSTATUS TRANSCODE_DB_Get_Id(TRANSCODE_DBCURSOR db_cursor, XULONG *num);


#if 0

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Find_By_Id(TRANSCODE_DBCURSOR cursor,
								 TRANSCODE_DBPROGHANDLE *prog_handle,
								 XPROGRAM_ID id);
/*!<
  \Description: finds program by its program id
  \Parameters:
      \- cursor :
      \- prog_handle :
      \- id :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*PUBFUNC XSTATUS TRANSCODE_DB_Find_Str(TRANSCODE_DBCURSOR cursor, XUCHAR prop, XUCHAR *str_val);
PUBFUNC XSTATUS TRANSCODE_DB_Find_Num(TRANSCODE_DBCURSOR cursor, XUCHAR *prop, XULONG *val, XUCHAR count);
 deleted - not implemented*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Get_Id(TRANSCODE_DBCURSOR cursor, XULONG *num);
/*!<
  \Description: Gets misc param of filter db
  \Parameters:
      \- cursor :
      \- num :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Set_Id(TRANSCODE_DBCURSOR cursor,XULONG num);
/*!<
  \Description: Sets misc param of filter db
  \Parameters:
      \- cursor :
      \- num :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_GetItemIndex(TRANSCODE_DBCURSOR db_cursor,
								   TRANSCODE_DBPROGHANDLE prog_handle,
								   XUSHORT* pIndex);
/*!<
  \Description:
  \Parameters:
      \- cursor :
      \- sort :
      \- rec_old :
      \- rec_new :
  \Returns:
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS TRANSCODE_DB_Get_Prop_Len(TRANSCODE_DBCURSOR cursor,
								   TRANSCODE_PROP xcat_prop_num,
								   XUSHORT *prop_max_len,
								   XDB_PROP_FLAGS *prop_flags);
/*!<
  \Description: Get property length and flags
  \Parameters:
      \- cursor :
      \- prop_num :
      \- prop_max_len :
      \- prop_flags :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/


#endif

#endif
