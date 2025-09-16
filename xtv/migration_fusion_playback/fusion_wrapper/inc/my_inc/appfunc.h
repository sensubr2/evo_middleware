/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  ===========================================================================
  VSS file:    $Workfile: appfunc.h $    $Revision: 14 $
  VSS last change:    $Author: Dtoubian $    $Date: 3/30/04 6:27p $    $Modtime: 3/30/04 1:56p $

\*****************************************************************************/

#ifndef _APPFUNC_H_
#define _APPFUNC_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define _APPFUNC_MODULE 37

/*invalid parameters given*/
#define E_APPFUNC_INVALID_PARAMS    X_ERR_CREATE(_APPFUNC_MODULE,XSTATUS_INVALID_PARAMS,"")


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_GetFilterByType(XFILTER_FUNC_TYPE filter_type,
										filterFUNC *filter);
/*!<
  \Description: Get filter function by enumaration.
				Those filters are used for filtering catalogs.
  \Parameters:
      \- filter_type : Filter type.
      \- filter : Filter function.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_GetTypeByFilter(filterFUNC filter, XFILTER_FUNC_TYPE* filter_type);
/*!<
  \Description: Get enumaration of filter by function.
				Those filters are used for filtering catalogs.
  \Parameters:
      \- filter : Filter function.
      \- filter_type : Filter type.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_GetSortByType(XSORT_FUNC_TYPE sort_type,
									  sortFUNC *sort);
/*!<
  \Description: Get sort function by enumeration.
  \Parameters:
      \- sort_type : Sort type.
      \- sort : Sort function.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_GetTypeBySort(sortFUNC sort_func,
			  XSORT_FUNC_TYPE* sort_type);
/*!<
  \Description: Get sort enumeration by function.
  \Parameters:
      \- sort : Sort function.
      \- sort_type : Sort type.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_GetTypeByFilter (filterFUNC filter,
										 XFILTER_FUNC_TYPE *filter_type);
/*!<
  \Description: Get enum. value from filter function.
  \Parameters:
      \- filter : Filter function.
      \- filter_type : Filter type.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_GetTypeBySort(sortFUNC sort,
									  XSORT_FUNC_TYPE *sort_type);
/*!<
  \Description: Get enumeration value from sort function.
  \Parameters:
      \- sort : Sort function.
      \- sort_type : Sort type.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_ComputeBitrate (XCATHANDLE cat_handle,
										XPROGHANDLE prog_handle,
										XULONG *max_bitrate,
                                        XULONG *ave_bitrate);
/*!<
  \Description: Compute Bitrate Function.
  \Parameters:
      \- cat_handle : Catalog handle
      \- prog_handle : Program handle
      \- max_bitrate : Maximum possible bitrate
      \- ave_bitrate : Expected average of program
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL APPFUNC_filterReviewBufferAndFG(_in_ XCATHANDLE cat_handle,
								_in_ XPROGHANDLE prog_handle);
/*!<
  \Description: Filter in programs marked as review buffer and had foreground startegy
  \Parameters:
      \- cat_handle : Catalog handle
      \- prog_handle : Program handle
  \Returns: is in filter
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_GetLastCopyIndex(_in_ XCATHANDLE cat_handle,
										 _out_ XUCHAR * LastIndex);

/*!<
  \Description Returns the copy index of the last event from a list of selected events to be copied to an external device (e.g, VCR).
 					This value is used to enable the application to assign a value to the next event that the viewer selects to
 					be copied to the device.
  \Parameters
      \in cat_handle     The handle for the catalog.
      \out pLastIndex    The copy index of the last event.
  \Returns
      - #XSTATUS_OK             Upon successful completion.
      - Other #XSTATUS value if an error occurred.
*//*=========================================================================*/

/*===========================================================================*/
PUBFUNC XLONG APPFUNC_sortCollapseRule ( XCATHANDLE cat_handle,
									 XPROGHANDLE progHandle1,
									 XPROGHANDLE progHandle2);
/*!<
  \Description: Sort according the Collaspe rule.
				- Full Event name
				- Channel name
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
*//*=========================================================================*/

/*===========================================================================*/
PUBFUNC XLONG APPFUNC_sortCollapseRuleTime ( XCATHANDLE cat_handle,
									 XPROGHANDLE progHandle1,
									 XPROGHANDLE progHandle2);
/*!<
  \Description: Sort according the Collaspe rule + time.
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
*//*=========================================================================*/

/*===========================================================================*/
PUBFUNC void APPFUNC_GetDvbSortSubStringBoundaries(
	_in_  XUCHAR *string,
	_in_  int size,
	_out_ int *subStringStartIndex,
	_out_ int *subStringLength);
/*!<
  \Description: look for the sort start/end chars (spechial DVB chars) in string and return
      the the first sub-string char index and the length of the sub-string

  \Parameters:
      \- string: pointer to the DVB string
      \- size : the size of the event name buffer (including the terminating null)
      \- subStringStartIndex : the index of the first char in the sub-sting
      \- subStringLength : the length of the sub-string
  \Returns:
*//*=========================================================================*/

/*===========================================================================*/
PUBFUNC void APPFUNC_RemoveDvbCharacters(_in_ const XUCHAR *str, _out_ XUCHAR *cleanStr);
/*!<
  \Description: Removes DVB characters from string.
  \Parameters:

      \- str : Null terminated string
      \- cleanStr : String without DVB characters
  \Returns: 
*//*=========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS	APPFUNC_CalcIsRembook(	_in_ XCATHANDLE cat_handle,	
										_in_ XPROGHANDLE prog_handle,
										_out_ XBOOL *val);

/*!<
\Description: Calculate if program was booked by the remote booking mechanism
\Parameters:
\- cat_handle 
\- prog_handle
\- val
\Returns: 
*//*=========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS	APPFUNC_UpdateProjectVersion(_in_ XUCHAR currentVersion,
											 _in_ XUCHAR prevVersion);
/*!<
\Description: Do all project specific updates required if upgrading from previous version.
\Parameters:
\- currentVersion :
\- prevVersion :
\Returns: 
*//*=========================================================================*/

PUBFUNC XBOOL APPFUNC_filterMarkedForDeletionEvent(XCATHANDLE cat_handle,XPROGHANDLE prog_handle);
/*!<
\Description: filter to filter out marked for deletion of the event as per the project.
\Parameters:
\- currentVersion :
\- prevVersion :
\Returns: 
*//*=========================================================================*/

/* TODO: Consider moving this to a separate file. Also names to be capitalised.  */

#ifdef XTVSER_FEATURE_DB_OVER_SQLITE


PUBFUNC int Sqlite_sortEventNameAlpbhabetical(void *foo, int len, void * data1, int len2, void *data2);
PUBFUNC int Sqlite_sortEventNameAZ(void *foo, int len, void * data1, int len2, void *data2);
PUBFUNC int Sqlite_sortTimeInternal(void *foo, int len, void * data1, int len2, void *data2);

#endif 

#endif /* _APPFUNC_H_ */
