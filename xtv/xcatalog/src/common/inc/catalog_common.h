/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: CATALOG common definitions

  ===========================================================================
  VSS file:    $Workfile: PSC_common.h $    $Revision: 64 $
  VSS last change:    $Author: Snovogro $    $Date: 9/26/04 1:42p $    $Modtime: 9/26/04 1:41p $

\*****************************************************************************/


#ifndef _CATALOG_COMMON_H_
#define _CATALOG_COMMON_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */


/* project include files */
#include "pscser_common.h"
#include "xinfo.h"
#include "ctlg.h"
#include "appfunc.h"
#include "proputils.h"
#include "view.h"
#include "ctlg_plugins.h"
#include "ctlg_upgrade.h"
#include "ctlg_debug.h"
#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) || defined(XTVSER_CONFIG_PROJECT_MOR)
#include "epg_bridge.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#ifdef XTVSER_FEATURE_DB_OVER_SQLITE
typedef int (*XDB_SQLITE_FILTER)(XCATHANDLE cat_handle,char* filterQ);
typedef XDB_SQLITE_FILTER SqlitefilterFUNC;

typedef int (*XDB_SQLITE_SORT)(char* filterQ);
typedef XDB_SQLITE_SORT SqlitesortFUNC;
#endif

#ifdef XTVSER_FEATURE_PULLVOD
	#define XTVSER_FEATURE_IP_PROGRAMS
#endif /* XTVSER_FEATURE_PULLVOD */

#ifdef XTVSER_FEATURE_PDL
	#ifndef XTVSER_FEATURE_IP_PROGRAMS
		#define XTVSER_FEATURE_IP_PROGRAMS
	#endif /* XTVSER_FEATURE_IP_PROGRAMS */
#endif /* XTVSER_FEATURE_PDL */


/*  may need to be defined in tv_core.h
	in SKIT the synopsis is 512 bytes, but the rest text fields should stay 256 */
#ifdef XTVSER_CONFIG_EXTENDED_SYNOPSIS
#define XTVSER_CONFIG_MAX_SYNOPSIS_SIZE		MW_MAX_EVENT_EXT_SYNOPSIS
#else
#define XTVSER_CONFIG_MAX_SYNOPSIS_SIZE		MW_MAX_EVENT_SYNOPSIS
#endif

#define MAX_STRING_PROPERTY_SIZE		(XTVSER_CONFIG_MAX_SYNOPSIS_SIZE+1)

#ifdef XTVSER_CONFIG_PROJECT_MOR

#ifdef PURCHASE_DATA_WITH_BUNDLE
#define MAX_PURCHASE_PACKET_SIZE MAX_PURCHASE_BUNDLE_SIZE
#else
#define MAX_PURCHASE_PACKET_SIZE MW_MAX_PURCHASE_DATA_SIZE
#endif /* PURCHASE_DATA_WITH_BUNDLE */

#else /*XTVSER_CONFIG_PROJECT_MOR*/
#define MAX_PURCHASE_PACKET_SIZE MW_MAX_PURCHASE_DATA_SIZE
#endif /*XTVSER_CONFIG_PROJECT_MOR*/

#define XINFO_EXTENDED_INFO_PROP_1_LEN (1024)	/*!< @brief length for #XINFO_EXTENDED_EVENT_INFO xinfo property - 1024 bytes */

/* if extended info is 4KBytes long, then it is stored in two properties. */
#ifdef XTVSER_CONFIG_EXTENDED_EVENT_INFO_4KBYTES
#define XINFO_EXTENDED_INFO_PROP_2_LEN (3072) /*!< @brief length for #XINFO_EXTENDED_EVENT_INFO_ADDITIONAL xinfo property - 3072 bytes */
#endif


/*****************************************************************************/

#define CATALOG_INTERNAL_HANDLE_NAME "CTLG_HANDLE"

#define XCATALOG_MAX_SAME_IP_PROGRAM_LOC_ITEMS_COMMITTED 1/*!< @brief Max allowed committed items of the same IP_PROGRAM locator. i.e. how much items with same locator can exists after finishProcess commit*/

#ifdef XTV_CUSTOM_HD_VIDEO_BIT_RATE

#define HD_VIDEO_BIT_RATE XTV_CUSTOM_HD_VIDEO_BIT_RATE

#else

#define HD_VIDEO_BIT_RATE  (11)

#endif

#ifdef XTV_CUSTOM_SD_VIDEO_BIT_RATE

#define SD_VIDEO_BIT_RATE XTV_CUSTOM_SD_VIDEO_BIT_RATE

#else

#define SD_VIDEO_BIT_RATE  (5.5)

#endif


#ifdef XTVSER_FEATURE_DB_OVER_SQLITE

#define MAX_SQLITE_PROP_NAME_LEN  (25)
#define MAX_SQLITE_TBL_NAME_LEN   (20)
#define MAX_SQLITE_QUERY_LEN      (255)
#ifdef XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE
#define MAX_SQLITE_PROG_NUMBER ((XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE) - 1)
#else  /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */
#define MAX_SQLITE_PROG_NUMBER    (999)
#endif /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */

#define MAX_SQLITE_FILTER_QUERY_LEN  (1536)

#define E_XCATALOG_PROP_INFO_DELETED  (375)
#define E_XCATALOG_LC_TAG			(376)
#define E_XCATALOG_LC_EID			(377)
#define E_XCATALOG_LC_TL			(378)



//#define E_XCATALOG_SPLITTED_PROP_IN_ARRY E_XCATALOG_PROP_INT_LAST_IN_ARRAY+5

#define E_SQLITE_SPECIFIC_PROP_IN_ARRY E_XCATALOG_PROP_INT_LAST_IN_ARRAY+5



#define MAX_BITS_PER_BYTE         (8)

#define MAX_PREPARED_STAMENTS      (100)
#endif /*XTVSER_FEATURE_DB_OVER_SQLITE*/

#ifndef XTVSER_FEATURE_EMD_SUPPORT
/* For EMD+PPVR these internal properties will become part of sqlite database ,defined in dataprovider */
/* These properties are moved to x37_ctlg.h for EMD+PPVR */
typedef enum _E_XCATALOG_PROP_XCATALOG_INTERNAL
{
	E_XCATALOG_PROP_VALID_FROM_VERSION_NUMBER=XCATALOG_PROP_CTLG_RANGE_START,	/*	indicates from which XTV version																		this entry shall be recognized. if entry is not recognize in current version, it will be deleted by XCATALOG during clean up processe | XULONG |	*/

	E_XCATALOG_PROP_IS_GROUP_HEADER, /*!< \general Is this program represents a group.
								   i.e. are there other Catalog programs that have E_XCATALOG_PROP_GROUP_PROGRAM_ID
								   which equals E_XCATALOG_PROP_PROGRAM_ID of this entry.
													\prop_type  XBOOL */

	//TBD - put those properties on Sky specific section
	E_XCATALOG_PROP_IPVOD_CATALOGUE_ID,		/*!< \SKY Supplied STB catalogue identifier.
													\prop_type numeric, size: #XUSHORT*/

	E_XCATALOG_PROP_IPVOD_PROGRAMME_ID,		/*!< \SKY Asset programme identifier on VCS.
													\prop_type numeric, size: #XULONG */

	E_XCATALOG_PROP_IPVOD_GROUP_PROGRAMME_ID,	/*!< \SKY Group programme identifier that the asset is a member of.
													\prop_type numeric, size: #XULONG */


	E_XCATALOG_PROP_COLLAPSE_HIDDEN, /*!< @brief @SKY Collapse type of event on Planner screen.
											Calculated according E_XFILTER_HIDDEN.
										   values are define in #E_COLLAPSE_CATEGORY.
										  @prop_type numeric, size: #XUCHAR */

	E_XCATALOG_PROP_COLLAPSE_VIEWED, /*!< @brief @SKY Collapse type of event on Viewed screen.
										   values are define in #E_COLLAPSE_CATEGORY.
											Calculated according E_XFILTER_VIEWED.
										  @prop_type numeric, size: #XUCHAR */

	E_XCATALOG_PROP_COLLAPSE_RECORDED, /*!< @brief @SKY Collapse type of event on Recorded screen.
										   values are define in #E_COLLAPSE_CATEGORY.
											Calculated according E_XFILTER_RECORDED.
										  @prop_type numeric, size: #XUCHAR */

	E_XCATALOG_PROP_COLLAPSE_ON_DEMAND, /*!< @brief @SKY Collapse type of event on Push VOD screen.
										   values are defined in #E_COLLAPSE_CATEGORY.
										   Calculated acording E_XFILTER_ON_DEMAND.
										  @prop_type numeric, size: #XUCHAR */

	E_XCATALOG_PROP_COLLAPSE_ON_DEMAND_BOX_OFFICE, /*!< @brief @SKY Collapse type of event on Box Office screen.
										   values are defined in #E_COLLAPSE_CATEGORY.
										   Calculated according to E_XFILTER_ON_DEMAND_BOX_OFFICE.
										  @prop_type numeric, size: #XUCHAR */
	E_XCATALOG_PROP_SEARCH_BY_PARAMS, /*!< @brief @SKY Collapse type of event on Search screen.
										   values are defined in #E_COLLAPSE_CATEGORY.
										   Calculated acording E_XFILTER_SEARCH_BY_PARAMS.
										  @prop_type numeric, size: #XUCHAR */

	E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER_HIDDEN, /*!< @brief @SKY Whether a header had a member which is RECORDING
															on Planner screen.
															Calculated acording E_XFILTER_ON_DEMAND.
															@prop_type #XBOOL */
	E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER_RECORDED, /*!< @brief @SKY Whether a header had a member which is RECORDING
															on Recorded screen.
															Calculated acording E_XFILTER_RECORDED.
															@prop_type #XBOOL */

    E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER_VIEWED, /*!< @brief @SKY Whether a header had a member which is RECORDING
															on Viewed screen.
															Calculated acording E_XFILTER_VIEWED.
															@prop_type #XBOOL */

	E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER_SEARCH_BY_PARAMS, /*!< @brief @SKY Whether a header had a member which is RECORDING
															on Search screen.
															Calculated acording E_XFILTER_SEARCH_BY_PARAMS.
															@prop_type #XBOOL */


	/* Reserved properties - used only for backward compatability - defined internally, can change order*/
	E_XCATALOG_PROP_RESERVED_1,
	E_XCATALOG_PROP_RESERVED_2,
	E_XCATALOG_PROP_RESERVED_3,
	E_XCATALOG_PROP_RESERVED_4,

	/* end */
	E_XCATALOG_PROP_XCATALOG_INTERNAL_LAST				/*  Last element in XCATALOG internal properties */

}E_XCATALOG_PROP_XCATALOG_INTERNAL;
#endif

#ifdef XTVSER_FEATURE_DB_OVER_SQLITE

#define E_XCATALOG_PROP_XCATALOG_INTERNAL_LAST_IN_ARRAY 	E_XCATALOG_PROP_IMPEXP_LAST+50

typedef enum _E_XCATALOG_SQLITE_ENTRY_ORDER
{
	E_XCATALOG_SQLITE_FIND_FIRST = 0,
	E_XCATALOG_SQLITE_FIND_NEXT,
	E_XCATALOG_SQLITE_FIND_PREV,
	E_XCATALOG_SQLITE_FIND_INVALID
}E_XCATALOG_SQLITE_ENTRY_ORDER;

#endif /* XTVSER_FEATURE_DB_OVER_SQLITE */


/* Lock xcatalog if needed */
#define	LOCK_XCATALOG(status, cat_handle, is_lock)		\
	{ if (is_lock == XFALSE)							\
	  {													\
		status = XCATALOG_Lock(cat_handle);				\
		XDEBUG_ASSERT(status == XSTATUS_OK);			\
		if (status == XSTATUS_OK) is_lock = XTRUE;		\
	  }													\
	}

/* Unlock xcatalog if needed */
#define	UNLOCK_XCATALOG(status, cat_handle, is_lock)	\
	{ if (is_lock == XTRUE)								\
	  {													\
		status = XCATALOG_Unlock(cat_handle);			\
		XDEBUG_ASSERT(status == XSTATUS_OK);			\
		if (status == XSTATUS_OK) is_lock = XFALSE;		\
	  }													\
	}


#ifdef XTVSER_FEATURE_DB_OVER_SQLITE

typedef struct tagXCATALOG_SQLITE_CONTEXT_INFO
{
	XCATHANDLE  cat_handle;
	XUCHAR 		catalogueName[CATALOG_MAX_NAME_SIZE];
	filterFUNC  pfilterfunc;
	sortFUNC 	psortFUNC;
	XPROGHANDLE prog_handle[MAX_SQLITE_PROG_NUMBER];
	XUSHORT 	max_items;
	XCHAR 		queryString[MAX_SQLITE_FILTER_QUERY_LEN];
	XPROGHANDLE Alternateprog_handle[MAX_SQLITE_PROG_NUMBER];
	sortFUNC	AlternateSortFunc;
	XULONG 		BindValues;
	XCLIENT_ID	clientId;
	XBOOL 		isRefreshReq;
}XCATALOG_SQLITE_CONTEXT_INFO,*PXCATALOG_SQLITE_CONTEXT_INFO;

typedef struct tagXCATALOG_SQLITE_FILTER_INFO
{
	XFILTER_FUNC_TYPE filterType;
	XLONG   		  filterMask[(NUM_PROPS/MAX_BITS_PER_BYTE) + 1];
}XCATALOG_SQLITE_FILTER_INFO;

typedef struct tagXCATALOG_SQLITE_SORT_INFO
{
	XSORT_FUNC_TYPE sortType;
	XLONG   		sortMask[(NUM_PROPS/MAX_BITS_PER_BYTE) + 1];
}XCATALOG_SQLITE_SORT_INFO;

#endif /* XTVSER_FEATURE_DB_OVER_SQLITE */


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetInternalHandle (XCATHANDLE *cat_handle _out_);
/*!<
  \Description: return the internal, unfiltered catalog handle
  \Parameters:
		Out:
			cat_handle:		the handle of the catalog
  \Returns:
\*===========================================================================*/
	
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetTimeReverseCtlgHandle (XCATHANDLE *cat_handle _out_);
/*!<
  \Description: return the Time Reverse Ctlg handle, unfiltered catalog handle
  \Parameters:
		Out:
			cat_handle: 	the handle of the catalog
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsInternalHandle (XCATHANDLE cat_handle _in_, XBOOL* is_interanl _out_);
/*!<
  \Description: return if the catalog_handle is the Catalog_internal_handle
  \Parameters:
		Out:
			is_internal:		is the catalog_handle is the Catalog_internal_handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_OpenInternal ( XCATHANDLE *cat_handle _out_,
									  	filterFUNC filter _in_,
									  	sortFUNC sort _in_,
										const XUCHAR *cat_name _in_);
/*!<
  \Description:
  \Parameters:
			dup_cat_handle:		handle for duplicating filter and sort,
								 XCATHANDLE_ILLEGAL - create new index
								 with new filter and sort
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_StartAddItem(_in_ XCATHANDLE cat_handle, _out_ XPROGHANDLE *prog_handle);
/*!<
  \Description:	Start insertion of a Catalog item into the database.
		A call to CATALOG_CommitAddItem should follow in order to commit insertion on database.
  \Parameters:
		In:
			cat_handle:		The handle for the catalog
		Out:
			prog_handle:	Point to the handle for the added item
			stat:			status of the calling function
  \Returns:
\*===========================================================================*/

#ifdef XTVSER_FEATURE_EMD_SUPPORT
PUBFUNC XSTATUS CATALOG_StartAddItemEx(_in_ XCATHANDLE cat_handle,_in_ XPROGRAM_ID ppvrProgID,
										_out_ XPROGHANDLE *prog_handle);

PUBFUNC XSTATUS CATALOG_actualAddIpProgramItemEx (_in_ XCATHANDLE cat_handle,
											_in_ XPROGRAM_ID ppvr_prog_id,
											_out_ XPROGHANDLE *prog_handle,
											_in_ XLOCATOR_IP_PROGRAM    *pIp_vod_loc,
											_in_ XIP_PROGRAM_BOOKING_PARAMS *pBooking_params);
#endif
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_CommitAddItem(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
/*!<
  \Description:	Commit insertion of a Catalog item on database.
  \Parameters:
		In:
			cat_handle:		The handle for the catalog
			prog_handle:	the handle for the added item
		Out:
			stat:			status of the calling function
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_OpenInternalCatalog(XCATHANDLE *cat_handle _out_, filterFUNC filter _in_, sortFUNC sort _in_, _in_ XUCHAR *cat_name);
/*!<
  \Description:	Open an internal catalog
  \Parameters:
		In:
			filter:   The filter function
			sort:     The sort filter
			cat_name: Catalog name
		Out:
			cat_handle: Catalog handle to new catalog

			stat:	status of the calling function
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_StartProcessInternal(
        _in_  XCATHANDLE  cat_handle,
        _in_  XPROGHANDLE prog_handle);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetFirstDestIDOfClient(
        _in_   	XCATHANDLE  clientCatHandle,
    	_out_ 	XULONG  *pClientDestId);
/*!<
  \Description: Retrieves id of first destination of client belonging to the catalog, in case
 				there is no such destination, return "any" destination.
  \Parameters:
		in: clientCatHandle - catalog handle of the relevant client.
		out: pClientDestId - id of the relevant destination.
  \Returns:
		XSTATUS_OK - on success
		Other XSTATUS values on failure.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetProgramApproxSize (XCATHANDLE cat_handle,
											  XPROGHANDLE prog_handle,
											  XULONG *size);
/*!<
  \Description: approximated size of program (for current-future program),
				real size otherwise
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_notifyPropertyChanged(XCATHANDLE cat_handle,
											  XPROGHANDLE prog_handle,
											  XCATALOG_PROP prop_num,
											  XBOOL notify_clients
											 );
/*!<
  \Description: Auxiliary function for setProp, notify that property
				has changed.
  \Parameters:
		In:
			cat_handle:		catalog handle.
			prog_handle:	program handle.
			prop_num:		Property being changed.
  \Returns:
\*===========================================================================*/
PUBFUNC XSTATUS CATALOG_notifyPropertySetChanged(XCATHANDLE cat_handle,
                                                 XPROGHANDLE prog_handle);
/*!<
  \Description: Notifies that a set of property has changed property

  \Parameters:
		In:
			cat_handle:		catalog handle.
			prog_handle:	program handle.

  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Catalog_DeleteGroupMembers(_in_ XCATHANDLE cat_handle,
										   _in_ XPROGHANDLE prog_handle);
/*!<
  \Description: delete all Catalog programs which are members of the input program, i.e.
				all entries with E_XCATALOG_PROP_GROUP_PROGRAM_ID = input->E_XCATALOG_PROP_PROGRAM_ID.

  \Parameters:
		In:
		cat_handle:		The handle for the catalog
		prog_handle:		The handle of the item to be deleted.
		delete_strategy:	Strategy of deletion.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
/** @brief Initialize confirm-deletion callback array
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_InitConfirmDeletion(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Get delete-confirmation before actual deletion of an event
    \Parameters:
		In:
			prog_id :		            The program id
		Out:
        	confirm_deletion_stat :		Delete confirmation status (one of the XCATALOG_CONFIRM_DELETION_STATUS values)
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS CATALOG_GetDeleteConfirmation(_in_ XPROGRAM_ID prog_id,
											  _out_ XCATALOG_CONFIRM_DELETION_STATUS *confirm_deletion_stat);
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_actualDelete (XCATHANDLE cat_handle,
                                      XPROGHANDLE prog_handle,
                                      XULONG delete_strategy);
/*!<
  \Description: Does actual deletion of program assuming program
				is not currently during record or playback.
  \Parameters:
		In:
			cat_handle :		The handle for the catalog
			prog_handle :		The handle of the item to be deleted.
			delete_strategy :	Strategy of deletion.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SendMessage (XMSG *msg _in_);
/*!<
  \Description: send catalog messages
				(should we seperate initial messages then external messages?)
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_addDeletedToDiskSpace (XCATHANDLE cat_handle,
											   XPROGHANDLE prog_handle,
											   XLONG *free_size);
/*!<
  \Description: add to disk space programs which are marked to delete
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_removeBookedFromDiskSpace (XCATHANDLE cat_handle,
												   XPROGHANDLE prog_handle,
												   XLONG *free_size);
/*!<
  \Description: remove from disk space booked recording
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetBookingStrategy(XCATHANDLE cat_handle,
										   XPROGHANDLE prog_handle,
										   XBOOKING_STRATEGY* strategy);
/*!<
\Description: Get booking strategy of event.
\Parameters
\in cat_handle      The handle for the catalog.
\in prog_handle     The handle for the item that was added or changed.
\out strategy		The booking strategy to set.
\Returns
- #XSTATUS_OK             Upon successful completion.
- Other #XSTATUS value if an error occurred.

\Returns:
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetBookingStrategy(XCATHANDLE cat_handle,
								  XPROGHANDLE prog_handle,
								  XBOOKING_STRATEGY strategy,
								  XBOOL do_commit);
/*!<
\Description: Set booking strategy of event.
\Parameters:
\in cat_handle      The handle for the catalog.
\in prog_handle     The handle for the item that was added or changed.
\in strategy		The booking strategy to set.
\in do_commit        Whether changes should be committed.
\Returns:
\*===========================================================================*/


#ifdef CATALOG_TEST
PUBFUNC XSTATUS Catalog_test(int execute);
PUBFUNC XSTRING Catalog_testGetString(int index);
PUBFUNC XSTATUS CATALOG_testAddXEvents(void);
#endif /* CATALOG_TEST */

/* FIT- Begin */

#ifdef XTVSER_FEATURE_FIT_SUPPORT
#define CATALOG_MSG_FAKE_EVENT_QUOTA_ID		info.l[0]

/*==========================================================================*/
/** @brief Adds events asyncrounously. To be called only from ReceiveMessage
    @param[in]  quota_id		Quota id
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC void XCATALOG_AddFakeEventAsync(XQUOTA_ID quota_id);
/*==========================================================================*/
#endif /*XTVSER_FEATURE_FIT_SUPPORT*/

/* FIT- End*/


/* temp functions for calculating new booking properties as virtual properties
In the future these properties will be actual properties and will be set directly */

/*===========================================================================*/
/** @brief
    @param[in] booking_stat
    @param[in] internal_record_stat
    @param[out] is_failed
    @param[out] content_stat
    @param[out] record_booking_stat
    @param[out] remind_booking_stat
    @return XSTATUS_OK if ok, XSTATUS_PARAM_ERROR otherwise
*/
PUBFUNC XSTATUS	CATALOG_GetNewScheduledEventStatus(_in_  XULONG	booking_stat,
												   _in_  XULONG	internal_record_stat,
												   _out_ XBOOL	*is_failed,
												   _out_ XULONG	*content_stat,
												   _out_ XULONG	*record_booking_stat,
												   _out_ XULONG	*remind_booking_stat);
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetApplicationData(_in_ XCATHANDLE cat_handle,_in_ XPROGHANDLE prog_handle,_in_ const APPLICATION_PRIVATE_DATA *pData );
PUBFUNC XSTATUS XCATALOG_GetApplicationData(_in_ XCATHANDLE cat_handle,_in_ XPROGHANDLE prog_handle,_in_ APPLICATION_PRIVATE_DATA *pData);

PUBFUNC XSTATUS Catalog_PbagInit(void);

#ifdef XTVSER_FEATURE_DB_OVER_SQLITE

PUBFUNC XSTATUS CATALOG_GetSqliteHandle(_out_ int **hdl);
PUBFUNC XSTATUS CATALOG_GetSqlPropertyandTableName(XCATALOG_PROP ctlgProp,
											  	   XCHAR *sqlPropName,
											  	   XCHAR *tblName);
PUBFUNC XSTATUS CATALOG_UpdateSqlProperty(XPROGHANDLE prog_handle _in_,
										  XCATALOG_PROP ctlgProp _in_,
										  XULONG Value _in_);
PUBFUNC XSTATUS CATALOG_UpdateSqlStringProperty(XPROGHANDLE prog_handle _in_,
										  		XCATALOG_PROP ctlgProp _in_,
										        XUCHAR *strVal _in_);

PUBFUNC XSTATUS CATALOG_UpdateSqlBlobProperty(XPROGHANDLE prog_handle _in_,
										  		XCATALOG_PROP ctlgProp _in_,
										        XDATA *dataVal _in_);
PUBFUNC XSTATUS XCATALOG_GetSqlitePropNumberValue(XPROGHANDLE prog_handle _in_,
								  				  XCATALOG_PROP ctlgProp _in_,
								  			      XULONG *val);
PUBFUNC XSTATUS XCATALOG_GetSqlitePropStringValue(XPROGHANDLE prog_handle _in_,
								  				  XCATALOG_PROP ctlgProp _in_,
								  			      XUCHAR *str);
PUBFUNC XSTATUS XCATALOG_GetSqlitePropDataValue(XPROGHANDLE prog_handle _in_,
								  				XCATALOG_PROP ctlgProp _in_,
								  			    XDATA *data);

PUBFUNC XSTATUS CATALOG_DeleteProgramFromSqlDb(XPROGHANDLE prog_handle _in_);

PUBFUNC XSTATUS CATALOG_PopulateCatalogueInformation(XCATHANDLE catalogueHandle,
													 const XUCHAR *cat_name,
												     filterFUNC filter _in_,
									  				 sortFUNC sort _in_);
PUBFUNC XSTATUS CATALOG_ResetCatalogueInformation(void);

PUBFUNC XSTATUS CATALOG_FindEntryInRequestedOrder(XCATHANDLE cat_handle,
										sortFUNC sort,
									    E_XCATALOG_SQLITE_ENTRY_ORDER order,
									    XSORT_FUNC_TYPE sort_type,
									    XPROGHANDLE oldPrgId,
									    XPROGHANDLE *prog_handle);

PUBFUNC XSTATUS CATALOG_RefreshCatalogueInformation(XINFOPROGHANDLE prog_handle,
												    XCATALOG_PROP property,
									 				XCHAR action);

PUBFUNC XSTATUS CATALOG_PopulateFilterInformation(void);

PUBFUNC XSTATUS CATALOG_PopulateSortFilterInformation(void);

PUBFUNC XSTATUS CATALOG_SqliteSetFilterData( _in_ XCATHANDLE cat_handle,
											_in_ XULONG data);

PUBFUNC XSTATUS CATALOG_SqliteGetFilterData( _in_ XCATHANDLE cat_handle,
											_in_ XULONG *pData);

PUBFUNC XSTATUS CATALOG_SqliteIsPrimaryProperty( _in_ XCATALOG_PROP property,
												 _out_ XBOOL *isPrimary);

PUBFUNC XSTATUS CATALOG_SqliteGetNumPropFromRamTable( _in_ XPROGHANDLE prog_handle,
												 	 _in_ XCATALOG_PROP xcat_prop,
												 	 _out_ XULONG *val);

PUBFUNC XSTATUS CATALOG_SqliteGetStringPropFromRamTable(XPROGHANDLE prog_handle _in_,
								  				  		XCATALOG_PROP ctlgProp _in_,
								  			      		XUCHAR *str);

PUBFUNC XSTATUS CATALOG_SqliteSetStringToRamTable(XPROGHANDLE prog_handle _in_,
										  			XCATALOG_PROP ctlgProp _in_,
										        	XUCHAR *strVal _in_);

PUBFUNC XSTATUS CATALOG_SqliteSetNumPropFromRamTable(_in_ XPROGHANDLE prog_handle,
												 	_in_ XCATALOG_PROP xcat_prop,
												 	 XULONG Value _in_);

PUBFUNC XSTATUS CATALOG_SqliteSetBlobToRamTable(XPROGHANDLE prog_handle _in_,
										  	  	  XCATALOG_PROP ctlgProp _in_,
										      	  XDATA *dataVal _in_);

PUBFUNC XSTATUS XCATALOG_GetSqlitePropDataFromRAMTable(XPROGHANDLE prog_handle _in_,
								  					   XCATALOG_PROP ctlgProp _in_,
								  			    	   XDATA *data);

PUBFUNC XSTATUS CATALOG_RefreshCatalogueInfoOnFilterSortChange(XCATHANDLE cat_handle,
												    		   filterFUNC filter _in_,
									  						   sortFUNC sort _in_);

PUBFUNC XSTATUS getNextFree(XUSHORT *prgHndl);

PUBFUNC XSTATUS setHndlFree(XUSHORT prgHndl);
PUBFUNC XSTATUS CATALOG_RegistertoXDBForSqliteFlush(void);

PUBFUNC XSTATUS XCATALOG_SqliteGetItem(XCATHANDLE catalogueHandle,XSHORT *prgHndl,XULONG num);
PUBFUNC XSTATUS XCATALOG_SqliteGetNumItem(XCATHANDLE catalogueHandle,XULONG *num);

PUBFUNC XSTATUS CATALOG_GetFilterSortContextInfo (XCATHANDLE cat_handle,
									   			  filterFUNC *filter,
									   			  sortFUNC *sort);

PUBFUNC XSTATUS CATALOG_GetSqliteItemIndex(XCATHANDLE cat_handle,
										   XSHORT prgHndl,
										   XUSHORT *pIndex);

PUBFUNC XSTATUS XCATALOG_SqliteGetNextPrevItem(XCATHANDLE cat_handle,XSHORT prgHndl,
								  	   XBOOL isNext,XSHORT *nextPrgHndl);

PUBFUNC XSTATUS CATALOG_GetSqliteHndlFrmID(XSHORT *prgHndl,XPROGRAM_ID id);

PUBFUNC XSTATUS CATALOG_SqliteSetClntData( _in_ XCATHANDLE cat_handle,
											_in_ XCLIENT_ID client);

PUBFUNC XSTATUS CATALOG_SqliteGetClntData( _in_ XCATHANDLE cat_handle,_in_ XCLIENT_ID *client);

PUBFUNC XSTATUS CATALOG_GetCatalogAtIndex(int index, XCATHANDLE * catalog_handle);
PUBFUNC XSTATUS CATALOG_GetFilterSortContextInfo (XCATHANDLE cat_handle,filterFUNC *filter,sortFUNC *sort);

PUBFUNC XSTATUS CATALOG_GetBindValue (XCATHANDLE cat_handle,XFILTER_FUNC_TYPE  filterType,XULONG* bindVal);

PUBFUNC XSTATUS CATALOG_IsBindRequiredforFilter(XFILTER_FUNC_TYPE  filterType,XBOOL	*BindParamas);
PUBFUNC XSTATUS CATALOG_RemoveFromContextArray (XCATHANDLE cat_handle);
PUBFUNC XSTATUS CATALOG_RefreshCatalogueAtIndex(XCHAR index);

PUBFUNC XSTATUS CATALOG_GetCatalogueIdFromPtr(XCATHANDLE catalogueHandle,
											 XUSHORT *counter);
PUBFUNC XSTATUS CATALOG_CheckIfPrgIdPartofList (XUSHORT CatalogueIndx,XPROGHANDLE prgHndl);

PUBFUNC XSTATUS XCATALOG_SqliteGetNumWoRefresh(XCATHANDLE catalogueHandle,XULONG *num);

PUBFUNC XSTATUS CATALOG_GetPrgHndlFromLocator(XCATHANDLE cat_handle,
                                   			  XPROGHANDLE *prog_handle,
                                   			  XLOCATOR_EVENT *event_ref,
                                   			  XTIME *pTime);

PUBFUNC XSTATUS XCATALOG_GetAllPrgHndlFromLocator(_in_  XCATHANDLE     cat_handle,
        										  _in_  XLOCATOR_EVENT *pEvent_ref,
        								          _in_  XTIME          *pTime,
        										  _out_ int            *pNum_items_found,
        										  _out_ XPROGHANDLE    *pProg_handle);

PUBFUNC XSTATUS CATALOG_AddInRAMCache(XPROGRAM_ID prghndl, XPROGRAM_ID rowId);

PUBFUNC XSTATUS CATALOG_GetEventRefAndOthers(void);

PUBFUNC XSTATUS CATALOG_GetSqliteContextInfo(XCATALOG_SQLITE_CONTEXT_INFO ** t_SqliteContextInfo);

PUBFUNC XSTATUS CATALOG_GetSqlPropertyName(XCATALOG_PROP ctlgProp,
										   XCHAR *sqlPropName);
PUBFUNC XSTATUS CATALOG_FinalizePreparedSqliteStatements(void);

PUBFUNC XSTATUS CATALOG_PrepareSqliteStatements(void);

#endif /* XTVSER_FEATURE_DB_OVER_SQLITE */


#endif /* _CATALOG_COMMON_H_ */


