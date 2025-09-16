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

#ifndef XINFO_H
#define XINFO_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdb.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

struct  _xinfohandle;
typedef struct _xinfohandle *XINFOHANDLE;

typedef XDB_CURSOR *XINFOCURSOR;
typedef XDB_CLIENT *XINFOCLIENT;

typedef XUSHORT	XINFOPROGHANDLE;
typedef XUSHORT	XRECHANDLE;

typedef XDB_FILTER filterFUNC;
typedef XDB_SORT sortFUNC;

typedef int XINFO_PROP;




#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
#define MAX_INDEXES_JOPA_TRANSCODE 10  /*Maximum indexes that can hold 2000 entries-(1000 from jopa and 2000 from transcode */
    #define MAX_INDEXES 60 /*This will include 45 + 10 for linked views*/
#else
    #define MAX_INDEXES 45/*TODO - check the exact number we need */
#endif

/* = 26 Initial + 4 for Master Planner + 4 For Slave Planner + 1 more ... */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Init(void);
/*!<
  \Description: initialize the DataBase.
				This function is called, at system initialization time,
				to initialize the DataBase.
  \Parameters:
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Term(void);
/*!<
  \Description: terminate the Data Base
				This function is called, at termination time.
  \Parameters:
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Open(XINFOCURSOR *cursor);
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
PUBFUNC XSTATUS XINFO_Close(XINFOCURSOR cursor);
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
PUBFUNC XSTATUS XINFO_ClientAdd(XINFOCLIENT *client);
/*!<
  \Description:
  \Parameters:
      \- client :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_ClientRemove(XINFOCLIENT client);
/*!<
  \Description:
  \Parameters:
      \- client :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_CursorAdd(XINFOCLIENT client, XINFOCURSOR *cursor);
/*!<
  \Description:
  \Parameters:
      \- client :
      \- cursor :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_CursorRemove(XINFOCURSOR cursor);
/*!<
  \Description:
  \Parameters:
      \- cursor :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_CursorGetClient(XINFOCURSOR cursor, XINFOCLIENT *client);
/*!<
  \Description:
  \Parameters:
      \- cursor :
      \- client :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_SetIndex(XINFOCURSOR cursor, XUSHORT index_id);
/*!<
  \Description:
  \Parameters:
      \- cursor :
      \- index_id :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_GetIndex(XINFOCURSOR cursor, XUSHORT *index_id);
/*!<
  \Description:
  \Parameters:
      \- cursor :
      \- index_id :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Close_Program_Handles(XINFOCURSOR db_cursor);
/*!<
  \Description:
  \Parameters:
      \- db_cursor :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Lock(XINFOCLIENT client);
/*!<
  \Description: locks the Data Base
				This function locks the Data Base
  \Parameters:
      \- client :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Unlock(XINFOCLIENT client);
/*!<
  \Description: unlocks the Data Base
				This function unlocks the Data Base
  \Parameters:
      \- client :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

#ifdef	SEM_DEBUG
PUBFUNC XSTATUS DEBUG_XINFO_Lock(char * File, XLONG Line,XINFOCLIENT client);
#define XINFO_Lock(_db_client)	DEBUG_XINFO_Lock(File, Line, _db_client)
PUBFUNC XSTATUS DEBUG_XINFO_Unlock(char * File, XLONG Line,XINFOCLIENT client);
#define XINFO_Unlock(_db_client) DEBUG_XINFO_Unlock(File, Line, _db_client)
#endif

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_New_Program(XINFOCURSOR cursor,
								  XINFOPROGHANDLE *prog_handle);
/*!<
  \Description: creates new program
  \Parameters:
      \- cursor :
      \- prog_handle :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Get_Num_Items(XINFOCURSOR cursor, XULONG *num);
/*!<
  \Description: returns the number of records in the filter
  \Parameters:
      \- cursor :
      \- num :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Get_Item(XINFOCURSOR cursor,
							   XINFOPROGHANDLE *prog_handle,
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
PUBFUNC XSTATUS XINFO_Free_Program_Handle(XINFOCURSOR cursor,
										  XINFOPROGHANDLE prog_handle);
/*!<
  \Description: frees program handle
  \Parameters:
      \- cursor :
      \- prog_handle :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Delete(XCHAR *name);
/*!<
  \Description: This function actually deletes the Data Base
  \Parameters:
      \- name :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Commit_Delete_Program(XINFOCURSOR cursor,
											XINFOPROGHANDLE prog_handle);
/*!<
  \Description: This function actually deletes the program from the Data Base
  \Parameters:
      \- cursor :
      \- prog_handle :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Delete_Program(XINFOCURSOR cursor,
									 XINFOPROGHANDLE prog_handle);
/*!<
  \Description: This function designates program as deleted but not deletes it
  \Parameters:
      \- cursor :
      \- prog_handle :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Undelete_Program(XINFOCURSOR cursor,
									   XINFOPROGHANDLE prog_handle);
/*!<
  \Description: This function designates program as not deleted
  \Parameters:
      \- cursor :
      \- prog_handle :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Is_Delete(XINFOCURSOR cursor,
								XINFOPROGHANDLE prog_handle,
								XBOOL *val);
/*!<
  \Description: This function tells whether the program
				is designated as deleted
  \Parameters:
      \- cursor :
      \- prog_handle :
      \- val :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

// redo the full qsort for the specified indx.
//   ** WARNING: VERY EXPENSIVE OPERATION **
/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Simple_Refresh(XINFOCURSOR cursor);
/*!<
  \Description: refeshes the filter
				this is called only during Open procedures - agreed with Mika
  \Parameters:
      \- cursor :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Clever_Refresh(XINFOCURSOR db_cursor,
									 XINFOPROGHANDLE prog_handle,
									 XCHAR action);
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

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Clean_Filter(XINFOCURSOR cursor,XBOOL f,XBOOL s);
/*!<
  \Description: cleans the filter or/and sort
  \Parameters:
      \- cursor :
      \- f :
      \- s :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC	XSTATUS XINFO_FilterFromView(XINFOCURSOR db_cursor, XINFOCURSOR src_db_cursor);
/*!<
  \Description: Copies the filtered  records from the source view using destination filter to destintion view
  \Parameters:
      \- db_cursor :
      \- src_db_cursor:
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS XINFO_CopyFromView(XINFOCURSOR db_cursor,XINFOCURSOR src_db_cursor);
/*!<
  \Description: Copies the records from the source view to destintion view
  \Parameters:
      \- db_cursor :
      \- src_db_cursor:
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS XINFO_GetViewByFilterSort(XINFOCURSOR db_cursor,filterFUNC filter, sortFUNC sort, XINFOCURSOR* src_db_cursor);
/*!<
  \Description: Returns the existing view with same filter and sort passed
  \Parameters:
      \- db_cursor :
      \- filter :
      \- sort:
      \- src_db_cursor:
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/



/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Filter_Sort(XINFOCURSOR cursor,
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
PUBFUNC XSTATUS XINFO_Get_Filter_Sort(XINFOCURSOR cursor,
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
PUBFUNC XSTATUS XINFO_Set_Filter_Sort(XINFOCURSOR db_cursor,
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

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Is_Initialized(XINFOCURSOR cursor,
									 XINFOPROGHANDLE prog_handle,
									 XCATALOG_PROP xcat_prop_num,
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
PUBFUNC XSTATUS XINFO_Find_By_Id(XINFOCURSOR cursor,
								 XINFOPROGHANDLE *prog_handle,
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

/*PUBFUNC XSTATUS XINFO_Find_Str(XINFOCURSOR cursor, XUCHAR prop, XUCHAR *str_val);
PUBFUNC XSTATUS XINFO_Find_Num(XINFOCURSOR cursor, XUCHAR *prop, XULONG *val, XUCHAR count);
 deleted - not implemented*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Get_Id(XINFOCURSOR cursor, XULONG *num);
/*!<
  \Description: Gets misc param of filter db
  \Parameters:
      \- cursor :
      \- num :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Set_Id(XINFOCURSOR cursor,XULONG num);
/*!<
  \Description: Sets misc param of filter db
  \Parameters:
      \- cursor :
      \- num :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Find_First(XINFOCURSOR cursor,
								 sortFUNC sort,
								 XINFOPROGHANDLE *rec_h);
/*!<
  \Description:
  \Parameters:
      \- cursor :
      \- sort :
      \- rec_h :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Find_Next(XINFOCURSOR cursor,
								sortFUNC sort,
								XINFOPROGHANDLE rec_old,
								XINFOPROGHANDLE *rec_new);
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
XSTATUS XINFO_Find_Prev(XINFOCURSOR db_cursor,
						sortFUNC sort,
						XINFOPROGHANDLE rec_old,
						XINFOPROGHANDLE *rec_new);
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
PUBFUNC XSTATUS XINFO_GetItemIndex(XINFOCURSOR db_cursor,
								   XINFOPROGHANDLE prog_handle,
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
PUBFUNC XSTATUS XINFO_GetNextItem(XINFOCURSOR db_cursor,
								  XINFOPROGHANDLE prog_handle,
								  XINFOPROGHANDLE *pNext_prog_handle);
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
PUBFUNC XSTATUS XINFO_GetPrevItem(XINFOCURSOR db_cursor,
								  XINFOPROGHANDLE prog_handle,
								  XINFOPROGHANDLE *pNext_prog_handle);
/*!<
  \Description:
  \Parameters:
      \- cursor :
      \- sort :
      \- rec_old :
      \- rec_new :
  \Returns:
\*===========================================================================*/

/*PUBFUNC XSTATUS XINFO_Find_Next_Alarm(XINFOCURSOR cursor,filterFUNC filter,sortFUNC sort,XINFOPROGHANDLE *prog_h);
deleted - not implemented*/


/*===========================================================================*/
PUBFUNC XSTATUS XINFO_ConvertProperty(XCATALOG_PROP catProp,
									  XINFO_PROP* pInfoProp,
									  XUCHAR* pBit);
/*!<
  \Description: converts XCATALOG_PROP properties to XINFO_PROP properties.
				If it is boolean property - returns bit in XINFO_PROP property,
				where it is stored
  \Parameters:
      \- catProp :		property to convert
      \- pInfoProp :	converted property
      \- pBit :			bit of the pInfoProp (for boolean property only)
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Get_Prop_Len(XINFOCURSOR cursor,
								   XCATALOG_PROP xcat_prop_num,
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

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_GetPropInfo(XINFOCURSOR	db_cursor,
								  XCATALOG_PROP xcat_prop_num,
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
PUBFUNC XSTATUS XINFO_IsRecordAvailable(XINFOCURSOR db_cursor,
								        XINFOPROGHANDLE prog_handle,
                                        XBOOL* pPrim_data_is_available,
                                        XBOOL* pSec_data_is_available);
/*!<
  \Description:
  \Parameters:
      \- db_cursor :
      \- prog_handle :
      \- pPrim_data_is_available : Whether primary properties are available
      \- pSec_data_is_available : Whether secondary properties are available
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Read_Prop_Num(XINFOCURSOR cursor,
									XINFOPROGHANDLE prog_handle,
									XCATALOG_PROP xcat_prop_num,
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
PUBFUNC XSTATUS XINFO_Read_Prop_Num2(XINFOCURSOR cursor,
									 XINFOPROGHANDLE prog_handle,
									 XCATALOG_PROP xcat_prop_num,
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
PUBFUNC XSTATUS XINFO_Write_Prop_Num(XINFOCURSOR cursor,
									 XINFOPROGHANDLE prog_handle,
									 XCATALOG_PROP xcat_prop_num,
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
PUBFUNC XSTATUS XINFO_Read_Prop_Str(XINFOCURSOR cursor,
									XINFOPROGHANDLE prog_handle,
									XCATALOG_PROP xcat_prop_num,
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
PUBFUNC XSTATUS XINFO_Write_Prop_Str(XINFOCURSOR cursor,
									 XINFOPROGHANDLE prog_handle,
									 XCATALOG_PROP xcat_prop_num,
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
PUBFUNC XSTATUS XINFO_Read_Prop_Data(XINFOCURSOR cursor,
									 XINFOPROGHANDLE prog_handle,
									 XCATALOG_PROP xcat_prop_num,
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
PUBFUNC XSTATUS XINFO_Read_Prop_XI64(XINFOCURSOR cursor,
									 XINFOPROGHANDLE prog_handle,
									 XCATALOG_PROP xcat_prop_num,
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
PUBFUNC XSTATUS XINFO_Write_Prop_Data(XINFOCURSOR cursor,
									  XINFOPROGHANDLE prog_handle,
									  XCATALOG_PROP xcat_prop_num,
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
PUBFUNC XSTATUS XINFO_Write_Prop_XI64(XINFOCURSOR cursor,
									  XINFOPROGHANDLE prog_handle,
									  XCATALOG_PROP xcat_prop_num,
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
PUBFUNC XSTATUS XINFO_Read_Prop_Bool(XINFOCURSOR db_cursor,
									 XINFOPROGHANDLE prog_handle,
									 XCATALOG_PROP	xcat_prop_num,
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
PUBFUNC XSTATUS XINFO_Write_Prop_Bool(XINFOCURSOR db_cursor,
									  XINFOPROGHANDLE prog_handle,
									  XCATALOG_PROP xcat_prop_num,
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

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Disk_Write(XINFOCURSOR db_cursor);
/*!<
  \Description: writes database to the disk
				NOTE: For now do nothing
  \Parameters:
      \- db_cursor :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Skip_Point_Num(XINFOCURSOR cursor,
									 XINFOPROGHANDLE prog_handle,
									 XLONG *num);
/*!<
  \Description:	returns the number of skip points
				tests which indx in array is empty
				returns the number for add, i.e. the smallest empty indx
  \Parameters:
      \- cursor :
      \- prog_handle :
      \- num :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Skip_Point_Get(XINFOCURSOR cursor,
									 XINFOPROGHANDLE prog_handle,
									 XULONG indx,
									 XDURATION *dur);
/*!<
  \Description: returns the skip_point according to indx (first is 0)
  \Parameters:
      \- cursor :
      \- prog_handle :
      \- indx :
      \- dur :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Skip_Point_Remove(XINFOCURSOR cursor,
										XINFOPROGHANDLE prog_handle,
										XLONG indx);
/*!<
  \Description: removes a skip point
  \Parameters:
      \- cursor :
      \- prog_handle :
      \- indx :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Skip_Point_Add(XINFOCURSOR cursor,
									 XINFOPROGHANDLE prog_handle,
									 XDURATION current);
/*!<
  \Description: adds skip point according to its value
  \Parameters:
      \- cursor :
      \- prog_handle :
      \- current :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Skip_Point_Get_Next(XINFOCURSOR cursor,
										  XINFOPROGHANDLE prog_handle,
										  XULONG current,
										  XULONG *offset,
										  XLONG *indx);
/*!<
  \Description: finds the next skip point goes through all skip points
				and returns the next biggest
  \Parameters:
      \- cursor :
      \- prog_handle :
      \- current :
      \- offset :
      \- indx :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XINFO_Skip_Point_Get_Previous(XINFOCURSOR cursor,
											  XINFOPROGHANDLE prog_handle,
											  XULONG current,
											  XULONG *offset,
											  XLONG *indx);
/*!<
  \Description:
  \Parameters:
      \- cursor :
      \- prog_handle :
      \- current :
      \- offset :
      \- indx :
  \Returns:		X_OK if successful,
				failure status if not
\*===========================================================================*/

PUBFUNC XSTATUS XINFO_Refresh(XINFOCURSOR db_cursor) ;

PUBFUNC XSTATUS XINFO_ResetIndex(XINFOCURSOR	db_cursor);

#ifdef XTVSER_FEATURE_EMD_SUPPORT
PUBFUNC XSTATUS XINFO_Commit_Update_To_DP(XINFOCURSOR db_cursor,
									XINFOPROGHANDLE prog_handle);
#endif

PUBFUNC XSTATUS XINFO_GetLastAssignedSequenceIdInJopa(XULONG *pLastAssignedSequenceID);

#endif
