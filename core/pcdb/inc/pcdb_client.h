/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        		: PCDB
*  Task/Module Name    	    :
*  File Name           		: PCDBCLIENT
*  Author              		: Jithendra Devegowda
*  Originated          		:
*
*  Description         		: This file is internal to pcdb for client related functionalities 
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef _PCDBCLIENT_H
#define _PCDBCLIENT_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


#define PCDB_MAX_SEARCH_HANDLE						(0xFFFE)
#define	PCDB_INITIAL_SEARCH_HANDLE					(0x1)
	
#define PCDB_SSN_HNDL_CLIENT_ID_MASK                (0xFF000000)
#define PCDB_SSN_HNDL_SSN_INDEX_MASK                (0x00FF0000)
#define PCDB_SSN_HNDL_COUNTER_MASK                  (0x0000FFFF)

#define PCDB_SSN_HNDL_CLIENT_ID_SHIFT_BITS          (24)
#define PCDB_SSN_HNDL_SSN_INDEX_SHIFT_BITS	    	(16)

//#ifdef XTVSER_FEATURE_MRDVR_PCDB_SUPPORT
/*2 sessions for MDM and Media aggregator*/
/*this define will be moved to PCDB.cfg later*/
//#define PCDB_MAX_SEARCH_SESSIONS					((XUCHAR)PCDB_MAX_SESSIONS + (XUCHAR)2 )
//#else 
//#define PCDB_MAX_SEARCH_SESSIONS					((XUCHAR)PCDB_MAX_SESSIONS + (XUCHAR)1 )
//#endif

//#define PCDB_MAX_SUPPORTED_CLIENTS					(5)

#define PCDB_FIRST_CLIENT_INDEX						(1)

#define PCDB_INVALID_INTERNAL_CLIENT_HANDLE			(-1)

#define PCDB_PROG_ID_CRIERIA_SIZE					(25)

#define PCDB_CREATE_SSN_HNDL(client,indx,pSsn)      \
    ((PCDB_SSN_HNDL_CLIENT_ID_MASK & (client << PCDB_SSN_HNDL_CLIENT_ID_SHIFT_BITS)) | \
       (PCDB_SSN_HNDL_SSN_INDEX_MASK & (indx << PCDB_SSN_HNDL_SSN_INDEX_SHIFT_BITS)) | \
                              (pSsn->ui16SrchSsnHandle & PCDB_SSN_HNDL_COUNTER_MASK))
#define PCDB_GET_CLIENT_HANDLE(pcdbSsnHndl)     ((pcdbSsnHndl >> PCDB_SSN_HNDL_CLIENT_ID_SHIFT_BITS) &\
                                                PCDB_BYTE_MASK) 


	
	
#define PCDB_GET_SESSION_INDEX(handle)	    ((handle & PCDB_SSN_HNDL_SSN_INDEX_MASK) >>\
						                          PCDB_SSN_HNDL_SSN_INDEX_SHIFT_BITS )
	
#define PCDB_IS_SEARCH_SSN_FREE(ssn)		(PCDB_SESSION_STATUS_FREE == ssn->eUsageStatus)
	
#define PCDB_EVAL_SEARCH_INDEX(idx) 		(idx < PCDB_MaxSearchSessions)
	
#define PCDB_EVAL_CLIENT_HANDLE(handle) 	((handle >= 1) && (handle <= PCDB_MaxSupportedClients))

/*max search session for particular client to be checkeed*/
#define PCDB_CLIENT_IS_FREE_SESSION(pclientCntxtParm)			(pclientCntxtParm->sessionCount < PCDB_MaxSearchSessions)

/* No of results to be retrieved from DB before interleaving sessions*/
#define PCDB_SSN_INTERLEAVE_RESULT_COUNT	((XUSHORT)10)

#define RELVANCY_SCORE_MAX_VAL              PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH

//#define PCDB_SEARCH_MAX_QUERY_LEN 			(5120)

#define PCDB_TRUE_CHAR                      ((XUCHAR)1)
#define PCDB_FALSE_CHAR                     ((XUCHAR)0)

#define PCDB_TITLE_SEARCH_ENABLE            (0x01)
#define PCDB_SYNOPSIS_SEARCH_ENABLE         (0x02)

#define PCDB_EVENT_NONVIEWED                 (0)
#define PCDB_EVENT_VIEWED                    (1)

/*session flags*/

#define PCDB_SESSION_FLAG_DO_GROUP          (0x0001)

#define PCDB_SESSION_FLAG_REL_SORT          (0x0010)

#define PCDB_SESSION_FLAG_START_TIME_ASC_SORT   (0x0020)
#define PCDB_SESSION_FLAG_TRANSCODE_AVAILABLE   (0x0040)
#define PCDB_SESSION_FLAG_IS_TAG_AUTOCOMPLETE   (0x0080)
#define PCDB_SESSION_FLAG_OFFLINE_CACHED        (0x0100)
#define PCDB_SESSION_FLAG_IS_CIRC_NAV_ENABLED   (0x0200)

//Sahana to take implementation of set bit and clear bit to use session flags

typedef XUCHAR  PCDB_SESSION_INDEX;
/*pointer to the node in the result list with a diff relevancy score*/
typedef void* RelevancyListHead;

typedef XUCHAR* PCDB_QUERRY_STRING;

typedef XUSHORT PCDB_SEARCHFIELDS;

/*PCDB session semaphore handle*/
typedef PCDB_SEM_HNDL   PCDB_SemHandle;

typedef enum                     /* PCDB Task Events */
{
   PCDB_EVENT_POPULATE_DATABASE,
   PCDB_EVENT_TIMER_FIRED,
   PCDB_EVENT_START_SEARCH_SESSION,
   PCDB_EVENT_CONTINUE_SEARCH_SESSION,
   PCDB_EVENT_STOP_SEARCH_SESSION,
   PCDB_EVENT_GET_RESULTS_ASYNC,
   PCDB_EVENT_FLUSH_SCHEMA,
   PCDB_NUM_EVENTS
} PCDB_TASK_EVENTS_ENUM;

/*pcdb Session status*/
typedef enum
{
    PCDB_SESSION_STATUS_UNDEF,     
    PCDB_SESSION_STATUS_FREE,      /* @brief: when the session is unused */
    PCDB_SESSION_STATUS_CREATED,   /* @brief: when the session is created */
    PCDB_SESSION_STATUS_START,     /* @brief: after the search is requested by client,
                                              b4 posting a message to start search*/
    PCDB_SESSION_STATUS_STARTED,   /* @brief: after the search query string is prepared,
                                              b4 posting a message to continue search*/
    PCDB_SESSION_STATUS_CONTINUE,  /* @brief: already some searching done, some results in the result list 
                                              should be set at the time of interleaving*/
    PCDB_SESSION_STATUS_COMPLETE,  /* @brief: All the results for the criteria are fetched*/
    PCDB_SESSION_STATUS_STOPPED,   /* @brief: stop is called and no more search with the current param bag
                                              current param bag and result list will be retained*/
    PCDB_SESSION_STATUS_ERROR,     /* @brief: error in search*/                                                      
    PCDB_SESSION_STATUS_CLOSED,    /* @brief: */
} PCDB_SESSION_STATUS;

/* structure holding the result list handle and array of relevancy head pointers*/
typedef struct _PCDB_SEARCH_RESULT_LIST
{
    RelevancyListHead               pRelLstHead[RELVANCY_SCORE_MAX_VAL];
	PCDB_RESULT_SYSTEM_DLIST		pResultList;    /*results from sqlite are stored in this list*/    
}PCDB_SEARCH_RESULT_LIST;

/*structure of data of a node in the main list*/
typedef struct _PCDB_RESULT	
{
	XPROGRAM_ID			           programId;
	XLONG				           startTime;
    PCDB_GROUP_TYPE                groupType;
    XLONG                          groupId;
    XUSHORT                        logical_channel_no;
    XUSHORT                        numCollapsedItems;
    XUSHORT                        numOfViewedItems; /*numCollapsedItems - number of NonViewed*/	
	XUCHAR				           relScore;
}PCDB_SEARCH_RESULT;

#ifdef XTVSER_FEATURE_XTAG
typedef struct _PCDB_TAG_RESULT_
{
    XULONG     tag_handle;
}PCDB_TAG_RESULT;
#endif

typedef enum _PCDB_CLIENT_STATE
{
	PCDB_CLIENT_STATE_INVALID = 0,
	PCDB_CLIENT_STATE_IN_USE,
	PCDB_CLIENT_STATE_FREE,
	PCDB_CLIENT_STATE_UNDEF
}PCDB_CLIENT_STATE;

typedef struct _PCDB_CLIENT_CONTEXT_PARAM
{
	XULONG				sessionCount;
	XULONG				updateSessionCount;
	XULONG				retrieveSessionCount;
    PCDB_CLIENT_STATE	clientState;
    PCDB_CLIENT			pcdbClientInfo;
    XUCHAR				clientId;
}PCDB_CLIENT_CONTEXT_PARAM;

typedef struct _PCDB_RESULT_SHORT_INFO
{
    XPROGRAM_ID         programId;
	XULONG				group_id;
    PCDB_GROUP_TYPE     groupType;
    XUSHORT             logical_channel_no;
#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE
    XULONG              startTime;
	XULONG				recSTime;
#endif
    XUSHORT             numberOfViewed;
    XUSHORT             numberOfCollapsed;
    XUCHAR			    relScore;
    XUCHAR              bIsCollapsed;
}PCDB_RESULT_SHORT_INFO;


typedef struct _PCDB_SEARCH_SESSION
{
    PCDB_SESSION_HANDLE             hSessionHandle;
    PCDB_SemHandle         		    hSsnSemHndl;
    XCATHANDLE                      sessionCatHandle; 

    PCDB_CLIENT_USER_DATA           pcdbStartClientData;
    PCDB_CLIENT_USER_DATA           pcdbStopClientData;
    PCDB_CLIENT_USER_DATA           pcdbRetrieveAsyncData;
    PCDB_SESSION_STATUS      	    eUsageStatus; 
    PCDB_SEARCH_PARAM*       	    pSearchParam;
    PCDB_SESSION_DATA               sessionData;
    XULONG                          session_flags;
    XULONG                          numElementsRetrieved;
    XULONG*                 	    pLastPreparedStatement;
#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE
    XULONG*                 	    pOfflineCachetableStmt;
    XUCHAR                          cachetable_nM[40];
#endif
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    XULONG                          *prepInsStmtMapTbl;
#endif
    XUCHAR*                 	    pInputString; 
    XBOOL                  		    bIsRelevencySortEnabled;
    XBOOL                           bIsCollapsed;
    XBOOL                           bIsStartTimeAscSortEnabled;
    XBOOL                           bIsCachLocked;
    PCDB_GROUP_TYPE                 groupType;
    PCDB_STRING_ENCODING            pcdbResultEncoding;
    PCDB_SEARCH_RESULT_LIST		    pstSearchResultList;

    union{
		PCDB_PROG_INFO*				pvr_resultElement;
		PCDB_LIVE_PROG_INFO*		live_resultElement;
#ifdef XTVSER_FEATURE_XTAG
        PCDB_TAG_INFO*              tag_resultElement;
#endif
	}resElement;

#ifdef XTVSER_FEATURE_METADATA 
    PCDB_RMD_PROG_INFO*         rmd_resultElement;
#endif
    /*short info -> rel score and is_collapsed*/
    PCDB_RESULT_SHORT_INFO*         pShortInfo; 
    PCDB_STRING_LANGUAGE            pcdbResultLang;
    XUSHORT                         ui16SrchSsnHandle;
    XUCHAR                          string_field_flags;
    XUCHAR			                collapseRelScore;
    XUCHAR							bIsSearchAlive;
#ifdef PERFORMANCE_MEASUREMENT
    struct timeval			        pcdbsearchStartTime;
    struct timeval			        pcdbsearchEndTime;
    struct timeval			        pcdbretrieveResultStartTime;
    struct timeval			        pcdbretrieveResultEndTime;
#endif /*PERFORMANCE_MEASUREMENT*/


} PCDB_SEARCH_SESSION;

/* Enumerations to map the fields stored in result table */
typedef enum _pcdb_rslt_table_fields_
{
	PCDB_RET_PROG_ID_INDEX,
	PCDB_RET_START_TIME_INDEX,
	PCDB_EVENT_NAME_INDEX,
	PCDB_EVENT_CRITERIA_FLAG,
    PCDB_RET_LOGICAL_CHANNEL_NO_INDEX,
    PCDB_RET_XLOCATOR_INDEX,
#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE
    PCDB_RET_LANG_CODE_INDEX,
    PCDB_RET_SERVICE_NAME_INDEX,
#endif
    PCDB_SERIES_ID_INDEX,
    PCDB_SIGNUP_ID_INDEX,
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD    
    PCDB_GROUP_SET_ID_INDEX, 
    PCDB_GROUP_TYPE_INDEX,
#endif
#ifdef XTVSER_FEATURE_METADATA
    PCDB_RET_SEASON_INDEX,
#endif
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT   
	PCDB_TRANS_PROG_ID_INDEX   
#endif
} PCDB_RSLT_TABLE_FIELDS;

#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE
typedef enum _pcdb_offline_cachetable_fields_
{
    PCDB_OFFLINE_CACHE_FLD_INDEX,
    PCDB_OFFLINE_CACHE_FLD_ENAME,
	PCDB_OFFLINE_CACHE_FLD_SERVICE_NAME,
    PCDB_OFFLINE_CACHE_FLD_PID,
	PCDB_OFFLINE_CACHE_FLD_CHNO,
}PCDB_OFFLINE_CACHETBL_FLDS;
#endif /*XTVSER_FEATURE_PLANNER_OFFLINE_CACHE*/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

extern PCDB_SEM_HNDL	 	hPCDBSsnSemHndl;
extern PCDB_SEM_HNDL	 	clientSemaphoreHandle;

extern PCDB_SEARCH_SESSION* 		gPcdbSearchSessions;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/* error codes */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/*!<
  \Description: Read the short info saved in sesssion structure to result info
   \Parameters:
      \- param[in] programid
      \- param[in_out] pointer to session structure      
      \- param[in] is offline caching enabled for this progrm id?
      
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
 */
PUBFUNC XSTATUS PCDB_CLIENT_ReadShortInfo(XPROGRAM_ID          program_id,
                                          PCDB_SEARCH_SESSION* pSearchSsn,
                                          XBOOL                bCacheOfflineTbl);
										  
/*===========================================================================*/		
/*!<
  \Description: Read the live mode short info saved in sesssion structure to result info
   \Parameters:
      \- param[in] programid
      \- param[in_out] pointer to session structure      
      \- param[in] is offline caching enabled for this progrm id?
      
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
 */						  
PUBFUNC XSTATUS PCDB_CLIENT_ReadLiveShortInfo(XPROGRAM_ID program_id,
                                          PCDB_SEARCH_SESSION* pSearchSsn,
                                          XBOOL          bCacheOfflineTbl);

/*===========================================================================*/
/*!<
  \Description: Allocate free slot for client and save the client information to client context params
   \Parameters:
      \- param[out] client handle
      \- param[in] client information
      
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
 */
PUBFUNC XSTATUS PCDB_CLIENT_AddClient(PCDB_CLIENT *pClient ,PCDB_CLIENT_HANDLE *pClient_handle);


/*===========================================================================*/
/*!<
  \Description: Decrement the session count for a client
  \Parameters:
      \- param[in] client handle
	  \-param[in] session type - search/update/retrieve
       
  \Returns: XTRUE if there is a free session slot for the client
        otherwise XFALSE
 */
PUBFUNC XUCHAR PCDB_CLIENT_IsFreeSsnForClient(PCDB_CLIENT_HANDLE client_handle, PCDB_SESSION_TYPE session_type);

/*===========================================================================*/
/*!<
  \Description: Get client context for the client handle
  \Parameters:
      \- param[out] Client context address
      \- param[in] client handle
       
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
 */
PUBFUNC XSTATUS PCDB_CLIENT_GetClientContextParam(
                                PCDB_CLIENT_CONTEXT_PARAM** pclientCntxtParm,
                                PCDB_CLIENT_HANDLE          clientHandle);   

/*===========================================================================*/
/*!<
  \Description: Send DB status notification to client
  \Parameters:
      \- param[in] DB Status notification information
       
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
 */
PUBFUNC XSTATUS PCDB_CLIENT_DBStatNotify(PCDB_DB_STATUS dbStatus);

/*===========================================================================*/
/*!<
  \Description: Send search start notification to client
  \Parameters:
      \- param[in] session handle
      \- param[in] Start search notification information
       \- param[in] client user data
       
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
 */
PUBFUNC XSTATUS PCDB_CLIENT_SearchStatNotify(PCDB_SESSION_HANDLE sessionHandle,
                                             PCDB_SEARCH_STATUS searchStatus,
                                             XULONG num_results,
                                             PCDB_CLIENT_USER_DATA userData);

/*===========================================================================*/
/*!<
  \Description: Send search stop notification to client
  \Parameters:
      \- param[in] session handle
      \- param[in] Stop search notification information
       \- param[in] client user data
       
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
 */
PUBFUNC XSTATUS PCDB_CLIENT_SearchStopNotify(PCDB_SESSION_HANDLE sessionHandle,
                                             PCDB_SEARCH_STATUS searchStatus,
                                             PCDB_CLIENT_USER_DATA userData);

/*===========================================================================*/
/*!<
  \Description: Send async retrieval notification to the to client
  \Parameters:
      \- param[in]  session handle
      \- param[in]  async retrieval notification information
       \- param[in] client user data
       
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
 */
PUBFUNC XSTATUS PCDB_CLIENT_RetrieveAsyncNotify(PCDB_SESSION_HANDLE sessionHandle,
                                             PCDB_CLIENT_USER_DATA userData);

/*===========================================================================*/

/*!<
  \Description: Send property update notification to client
  \Parameters:
      \- param[in] session handle
      \- param[in] event update notification information
       \- param[in] client user data
       
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
 */



PUBFUNC XSTATUS PCDB_CLIENT_SearchUpdateNotify(_in_ PCDB_SESSION_HANDLE sessionHandle,
                                             _in_ 	PCDB_NOTIFY_EVENT event,
                                             _in_ 	PCDB_CLIENT_USER_DATA userData);


/*===========================================================================*/

/*!<
  \Description: Send batch update notification to client
  \Parameters:
      \- param[in] session handle
      \- param[in] update_seq_no
       
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
 */
 

PUBFUNC XSTATUS PCDB_CLIENT_SearchBatchUpdateNotify(PCDB_SESSION_HANDLE sessionHandle,
                                                 _in_ PCDB_UPDATE_SEQ_NO update_seq_no);



/*===========================================================================*/
/*!<
  \Description: Free client 
  \Parameters:
      \- param[in] client handle to free the client context params
  \Returns: XSTATUS_OK successful completion
        other XSTATUS value if error occured
 */
PUBFUNC XSTATUS PCDB_CLIENT_RemoveClient(PCDB_CLIENT_HANDLE client_handle);

/*===========================================================================*/
/*!<
  \Description: Allocate memory for the client and session structures
  \Parameters:
      \- param[in] void
  \Returns: XSTATUS_OK successful completion
        other XSTATUS value if error occured
        ERROR in this functon is fatal.
 */

PUBFUNC XSTATUS PCDB_CLIENT_AllocClientsAndSessions(void);

/*===========================================================================*/
/*!<
  \Description: Init client context params
  \Parameters:
	  \-void
  \Returns: XSTATUS_OK successful completion
		other XSTATUS value if error occured
 */
PUBFUNC XSTATUS PCDB_CLIENT_InitClients( void );

/*===========================================================================*/
/*!<
  \Description: Close all active client context params
  \Parameters:
	  \-void
  \Returns: XSTATUS_OK successful completion
		other XSTATUS value if error occured
 */

PUBFUNC XSTATUS PCDB_CLIENT_Term_Active_Sessions( void );

/*===========================================================================*/
/*!<
  \Description: Close all client context params
  \Parameters:
	  \-void
  \Returns: XSTATUS_OK successful completion
		other XSTATUS value if error occured
 */

PUBFUNC XSTATUS PCDB_CLIENT_TermClients( void );
	

/*===========================================================================*/
/*!<
  \Description: Allocate free search session for client
  \Parameters:
      \- param[in] Client Handle for which search session has to be allcoated:
	  \- param[in] Session Data  Says whether it is an update or search session
      \- param[out] Search Handle for the allocated search session :
  \Returns: XSTATUS_OK successful completion
		other XSTATUS value if error occured
 */

PUBFUNC XSTATUS PCDB_CLIENT_AllocSsn(_in_ PCDB_CLIENT_HANDLE client_handle, 
                                           _in_  PCDB_SESSION_DATA  session_data,
                                           _out_ PCDB_SESSION_HANDLE *pSession_handle );



/*===========================================================================*/
/*!<
  \Description: Initiate all avaible search sessions for all clients
  \Parameters:
      \-void
  \Returns: XSTATUS_OK successful completion
		other XSTATUS value if error occured
 */

PUBFUNC XSTATUS PCDB_CLIENT_InitSearchSessions(void);

/*===========================================================================*/
/*!<
  \Description: Terminate all the search sessions
  \Parameters:
      \- param void

  \Returns: XSTATUS_OK successful completion
		other XSTATUS value if error occured
 */
PUBFUNC XSTATUS PCDB_CLIENT_TermSessions(void);

/*===========================================================================*/
/*!<
  \Description: Free search session
  \Parameters:
      \- param[in] input search handle to free the particular session :
      \- param[in] tells if the sesssion is only closed or released

  \Returns: XSTATUS_OK successful completion
		other XSTATUS value if error occured
 */
PUBFUNC XSTATUS PCDB_CLIENT_FreeSearchSsnParams(PCDB_SESSION_HANDLE session_handle,
                                              XBOOL isSessionClosed);

/*===========================================================================*/
/*!<
  \Description: Get search session for the session handle
  \Parameters:
      \- param[in] input search handle to free the particular session :
      \- param[out] output pointer to a session structure for the session handle 

  \Returns: XSTATUS_OK successful completion
		other XSTATUS value if error occured
 */
XSTATUS PCDB_CLIENT_GetSearchSession(_in_ PCDB_SESSION_HANDLE sessionHandle,
								_out_ PCDB_SEARCH_SESSION **pSearchSsn);


/*===========================================================================*/
/*!<
  \Description: Read string fields from the pvr database
  \Parameters:
      \- param[in] input prepared statement to execute :
      \- param[in] input search session structure pointer

  \Returns: XSTATUS_OK successful completion
		other XSTATUS value if error occured
 */

XSTATUS	PCDB_CLIENT_ReadPvrStringFields(XULONG*              preparedStatement, 
                                     PCDB_SEARCH_SESSION* pSearchSsn );

/*===========================================================================*/
/*!<
  \Description: Read integer fields from the pvr database
  \Parameters:
      \- param[in] input prepared statement to execute :
      \- param[in] input search session structure pointer

  \Returns: XSTATUS_OK successful completion
		other XSTATUS value if error occured
 */
XSTATUS PCDB_CLIENT_ReadPvrIntegerFields(XULONG*              preparedStatement,        
                                      PCDB_SEARCH_SESSION* pSearchSsn );
/*===========================================================================*/
/*!<
  \Description: Read Blob fields from the pvr database
  \Parameters:
      \- param[in] input prepared statement to execute :
      \- param[in] input search session structure pointer

  \Returns: XSTATUS_OK successful completion
		other XSTATUS value if error occured
 */
XSTATUS PCDB_CLIENT_ReadPvrBlobFields(XULONG*              preparedStatement,        
                                   PCDB_SEARCH_SESSION* pSearchSsn );
/*===========================================================================*/
/*!<
  \Description: Read string fields from the live database
  \Parameters:
      \- param[in] input prepared statement to execute :
      \- param[in] input search session structure pointer

  \Returns: XSTATUS_OK successful completion
		other XSTATUS value if error occured
 */

XSTATUS	PCDB_CLIENT_ReadLiveStringFields(XULONG*              preparedStatement, 
                                     PCDB_SEARCH_SESSION* pSearchSsn );

/*===========================================================================*/
/*!<
  \Description: Read integer fields from the live database
  \Parameters:
      \- param[in] input prepared statement to execute :
      \- param[in] input search session structure pointer

  \Returns: XSTATUS_OK successful completion
		other XSTATUS value if error occured
 */
XSTATUS PCDB_CLIENT_ReadLiveIntegerFields(XULONG*              preparedStatement,        
                                   PCDB_SEARCH_SESSION* pSearchSsn );

/*===========================================================================*/
/*!<
  \Description: Fetch the integer field from the database
  \Parameters:
      \- param[out] output fetched integer field will be stored:
      \- param[in] input sqlite table field index to read fetch the integer

  \Returns: XSTATUS_OK successful completion
		other XSTATUS value if error occured
 */
XSTATUS PCDB_CLIENT_FetchIntegerField(XULONG* ptrInt,
					PCDB_CTLG_TABLE_FIELDS catField,XULONG* prprdStmnt);

/*===========================================================================*/
/*!<
  \Description: Fetch the string field from the database
  \Parameters:
      \- param[out] output fetched string field will be stored:
      \- param[in] input sqlite table field index to read fetch the string

  \Returns: XSTATUS_OK successful completion
		other XSTATUS value if error occured
 */
XSTATUS PCDB_CLIENT_FetchStringField(XUCHAR *ptrStr,
				PCDB_CTLG_TABLE_FIELDS catField,XULONG* prprdStmnt);

/*===========================================================================*/
/*!<
  \Description: Get the Program ID from the result List
  \Parameters:
      \- param

  \Returns: XSTATUS_OK successful completion
		other XSTATUS value if error occured
 */
PUBFUNC XSTATUS PCDB_CLIENT_GetProgramIdsFromResultList( _in_ PCDB_SESSION_HANDLE session_handle, 
                                             _in_ SYSTEMUTIL_DLIST_List_t resultList,
                                             _in_ XULONG 			retrivel_index,
                                             _in_out_ XULONG* pNum_elems,
                                             _in_out_ XPROGRAM_ID* pProgram_ids,
                                             _in_ const XULONG offset);



PUBFUNC XSTATUS PCDB_CLIENT_IsAnySearchInProgress(XUCHAR *bIsInProgress);

PUBFUNC XSTATUS PCDB_ClientHandleUpdate(PCDB_XCATALOG_NOTIFY_INFO notificationInfo);
/* pass allocated pointer for PCDB_SEARCH_RESULT (do not use static mem)*/
PUBFUNC XSTATUS PCDB_Search_Fetch_Result(PCDB_SEARCH_SESSION* pSession,
                                         PCDB_SEARCH_RESULT* pSearchResult,
                                         XULONG*              pStatement);
#ifdef XTVSER_FEATURE_XTAG
PUBFUNC XSTATUS PCDB_Build_Tag_Result_List(PCDB_SEARCH_SESSION*     pSession,
                                                      XULONG*              pStatement);
#endif
PUBFUNC XSTATUS PCDB_Search_AddResult(PCDB_SEARCH_SESSION*     pSession,
                                      PCDB_SEARCH_RESULT*      pSearchResult) ;


#endif //_PCDBCLIENT_H


