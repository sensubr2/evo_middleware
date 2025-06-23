/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  SI Service Event Module                             *
*  File Name           :  DVBSIM.h                                            *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG Service database         *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.20  $$Author:   rajeshj  $$Date:   14 Jun 2007 13:13:28  $ *
*                                                                             *
******************************************************************************/


#ifndef _DVBSIM_H_
#define _DVBSIM_H_

#include "apidbm.h"

#include "service_common.h"

#ifndef ENABLE_EMD_SUPPORT
#include "sdbm.h"
#endif

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/* MAX_DVB_TITLE is defined in tv_core.h */
#ifndef MAX_DVB_TITLE
    #define MAX_DVB_TITLE           (30)
#endif

#define INVALID_FILTER_LIST_INDEX       (0xFF)
#define EPG_SERVICE_LINKAGE_TYPE        (0x04)
#define LINKAGE_TYPE_UNKNOWN            (0xFF)

#define CATCHUP_AVAILABLE_MASK  (0x10)  /* Bit 4 */
#define RESTART_AVAILABLE_MASK  (0x40)  /* Bit 6 */

#define TIMESHIFT_AVAILABLE_MASK	(0x01)
/*This macro indicate number of bits to be used for mask calculation*/
#define NUMBER_OF_BITS_IN_VOD_BARKER_TS  (0x10)
#define RECORD_REPLAY_DESC_LEN (1)

/*These macros used while enabling PVR mode with XTV. delay is in sec*/
#define LIVE_TUNE_TIMER_DELAY 10

/*Default mask value when VOD_SGD_MASK_TYPE_MASKING is used*/
#define VOD_SGD_DEFAULT_MASK  0xFFFF

#ifndef PRIV_DESCRIPTOR
#define PRIV_DESCRIPTOR (0x00006001)
#endif

typedef enum
    _SITableID
    {
        UNDEF_TABLE_ID      = 0x0000,
        NIT_TABLE_ID        = 0x0040,
        BAT_TABLE_ID        = 0x004A,
        SDT_TABLE_ID        = 0x0042,
        EIT_PF_TABLE_ID     = 0x004E,
        EIT_SCH_TABLE_ID    = 0x0050,
        EIT_REF_TABLE_ID    = 0x0051,
        TDT_TABLE_ID        = 0x0070,
        TOT_TABLE_ID        = 0x0073,
        SDT_ALL_DUMMY_TABLE_ID  = 0x009F /*This doesn't represents any DVB table, Used to indicates that SDT acquired for all TPs */
    } SITableID;

typedef enum _SOURCE_TYPE
{
    SOURCE_TYPE_ALL         = 0x00,
    SOURCE_TYPE_FAV         = 0x01,
    SOURCE_TYPE_BROADCASTER = 0x02
}SOURCE_TYPE;

typedef enum
    _RESPONSE_STATUS
    {
        RESPONSE_STATUS_OK = 0,
        RESPONSE_STATUS_ASYNC = 1,
        RESPONSE_STATUS_ERROR = -1
    }RESPONSE_STATUS;

typedef enum
    _SI_QUERY_TYPE
    {
        SI_QUERY_TYPE_OFFER = 0x01,
        SI_QUERY_TYPE_EVENT_LIST,
        SI_QUERY_TYPE_EVENT,
        SI_QUERY_TYPE_GRID,
        SI_QUERY_TYPE_RESERVED
    } SI_QUERY_TYPE;
typedef enum
    _SI_UPDATE_INDEX
  {

     SI_UPDATE_BAT_SERVICE_LIST = 0x01,
     SI_UPDATE_NIT_VER_CHG_FOR_MFN = 0x2,   /* NIT version change after last MFN scan */
     SI_UPDATE_BROADCASTER_SERVICE_LIST = 0x3
  }SI_UPDATE_INDEX;

/* Enumerations for service list source types */
typedef enum _SERVICE_LIST_SOURCE
{
    SOURCE_HOME_NETWORK = 0x01,
    SOURCE_OTHER_NETWORK = 0x02,
    SOURCE_FAVOURITE = 0x03,
    SOURCE_SKIP_SERVICE_LIST = 0x04
}SERVICE_LIST_SOURCE;

/* Enumerations for service list status types */
typedef enum _SERVICE_LIST_STATUS
{
    STATUS_NOT_AVAILABLE = 0x00,
    STATUS_SUCCESS = 0x01,
    STATUS_TIME_OUT = 0x02,
    STATUS_TIME_OUT_SAC_FAILURE = 0x03,
    STATUS_UPDATE = 0x04
}SERVICE_LIST_STATUS;

/* Enumerations for Table Id Mask */
typedef enum _TABLE_ID_MASK
{
    NIT_TABLE_ID_MASK           = 0x0001,
    BAT_TABLE_ID_MASK           = 0x0002,
    SDT_TABLE_ID_MASK           = 0x0004,
    EIT_PF_TABLE_ID_MASK        = 0x0008,
    EIT_SCH_TABLE_ID_MASK       = 0x0010,
    EIT_REF_TABLE_ID_MASK       = 0x0020,
    TDT_TABLE_ID_MASK               = 0x0040,
    TOT_TABLE_ID_MASK               = 0x0080,
    SDT_ALL_TABLE_ID_MASK       = 0x0100
}TABLE_ID_MASK;

typedef struct
    _SERVICE_LIST_UPDATE_INFO
    {
        SERVICE_LIST_SOURCE srv_list_source;
        SERVICE_LIST_STATUS srv_list_status;
        TABLE_ID_MASK table_id_mask;
    }SERVICE_LIST_UPDATE_INFO;


typedef struct
    _OFFER_SI_QUERY_REQUEST_FILTER
    {
        USHORT offer_id;
        USHORT request_filter_type;
    } OFFER_SI_QUERY_REQUEST_FILTER;

typedef struct
    _SI_QUERY_RESPONSE
    {
        ULONG resp_tag;
        USHORT resp_status;
    } SI_QUERY_RESPONSE;

typedef struct
    _BROADCASTER_NETWORK_AUTO_TUNE_TIMER_INFO
    {
        BOOLEAN         timer_enabled   ;
        TIMEUTIL_TIMER  timer           ;
    } BROADCASTER_NETWORK_AUTO_TUNE_TIMER_INFO;

typedef struct
    _NEAREST_DCA_SEARCH_INFO
    {
        BOOLEAN enable_nearest_search;
        BOOLEAN boundary_check;
    }NEAREST_DCA_SEARCH_INFO;


#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

typedef struct _FILTERED_BROADCASTER_SERVICE_LIST
{
    UBYTE               in_use;
    USHORT              num_services;
    USHORT              mark_cache_index[EPGE_DVBSIM_MAX_NUM_SERVICES];
	EPG_SERVICE_LIST_FILTER	service_filter;
}FILTERED_BROADCASTER_SERVICE_LIST;

typedef struct
    _FILTERED_CATEGORY_SERVICE_LIST
    {
        UBYTE               in_use;
        USHORT              num_services;
        USHORT              mark_cache_index[EPGE_DVBSIM_MAX_NUM_SERVICES];
        EPG_SERVICE_LIST_FILTER service_filter;
    } FILTERED_CATEGORY_SERVICE_LIST;
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

/* Service Group ID mask type*/
typedef enum
	_VOD_SGD_MASK_TYPE
    {
        VOD_SGD_MASK_TYPE_NONE		= 0x00,
        VOD_SGD_MASK_TYPE_MASKING	= 0x01,
        VOD_SGD_MASK_TYPE_SHIFTING	= 0x02
    } VOD_SGD_MASK_TYPE;

/* It directly refers to DescriptorTag.java */
typedef enum _PRIVATE_DESCRIPTOR_TAG
{
    DT_EPG_INFORMATION_DESC     = 0xCC,
    RECORD_REPLAY_DESC          = 0xCF,
    CA_ASSOCIATION_DESC         = 0xEB,
    EXTENDED_SERVICE_DESC       = 0xC0,
    DESCRIPTOR_TAG_NONE         = 0xFF
}PRIVATE_DESCRIPTOR_TAG;

typedef enum _DCSS_LNB_REPROGRAM_METHOD
{
    DCSS_LNB_REPROGRAM_METHOD_NONE,
    DCSS_LNB_REPROGRAM_METHOD_LEGACY,
    DCSS_LNB_REPROGRAM_METHOD_FORCED
}DCSS_LNB_REPROGRAM_METHOD;

typedef enum _PRIV_EPG_INFO_BITS_MASK_ID
{
    ALLOW_NO_BACKGROUND_DECODE_MASK_ID
}PRIV_EPG_INFO_BITS_MASK_ID;

typedef struct _CLIENT_PRIV_EPG_INFO_BITS_MASK
{
    UBYTE mask_id;
    UBYTE mask;
} CLIENT_PRIV_EPG_INFO_BITS_MASK;

typedef void
    (*SITableAquiredClBk)(USHORT SITableId, LOCATOR *loc, USHORT numSchDays);

typedef void
    (*UnAuthorizeSITableAquiredClBk)(USHORT SITableId, LOCATOR *loc );

typedef void
    (*BroadcasterNetworkTuneClBk)(void);

typedef void
    (*SIQueryClBk)(ULONG id, USHORT status);

typedef void
    (*ServiceListUpdateClBk)(USHORT source, USHORT status , USHORT table_mask);

typedef void
    (*ServiceLogoUpdateClbk)(USHORT status);

typedef void
    (*ScheduleUpdateClBk)(void);

typedef void
    (*TOTUpdateClBk)(LONG offset);

typedef void
    (*TDTUpdateClBk)(ULONG time);


typedef void
    (*PAT_NOTIFICATION_CALLBACK)(USHORT ts_id, UBYTE version );

typedef void (*DCSSScanStatusCB)(void);

/*******************External Functions Exposed************************/

/*********************************************************************/
/* Function: ENGAPIDvbSimRegisterSIChangeHandler                     */
/*                                                                   */
/* Description: Notification Handler for SI Updates,                 */
/*                                                                   */
/* Returns:                                                          */
/*    void                                                           */
/* Parameters: Handler : Function pointer to handler.                */
/*********************************************************************/
void
    ENGAPIDvbSimRegisterSIChangeHandler(_in_ SITableAquiredClBk clbkFunc);

/*********************************************************************/
/* Function: ENGAPIDvbSimRegisterUnAuthorizeSITableHandler	         */
/*                                                                   */
/* Description: Notification Handler for un authorize SI Updates     */
/*                                                                   */
/* Returns: void                                                     */
/* Parameters: Handler : Function pointer to handler.                */
/*********************************************************************/
void
    ENGAPIDvbSimRegisterUnAuthorizeSITableHandler(_in_ UnAuthorizeSITableAquiredClBk clbkFunc);


/*******************************************************************************
* Function : ENGAPIDvbSimRegisterSIQueryHandler
* Description : This functions initializes the handled with call back function
* Parameters :
*            _in_ SIQueryClBk : name of the callback function
********************************************************************************/
void
    ENGAPIDvbSimRegisterSIQueryHandler(_in_ SIQueryClBk clbkFunc);

/*********************************************************************************************
*Function: ENGAPIDvbSimSendSIQueryRequest
*  Description: This function accepts the query request and gets the query tag from Core
*               after calling Core API APIRequestEventInfo(...). This tag is to be returned
*               to EPG for fetching the response.
*  Parameters:
*             _in_ SI_QUERY_REQUEST_FILTER : This provides the input as the query type
*                                            and the id for which the request is made.
*             _out_ SI_QUERY_RESPONSE* : This provides the output value containing the tag and
*                                       status associated with the query request.
*  Returns:   STATUS : returns the core status:
*                   STATUS_ASYNC : If the request will be served asynchronously
*                   DATA_NOT_AVAILABLE: if the data is not available.
*                   ERROR: for any other errors.
***********************************************************************************************/
STATUS
	ENGAPIDvbSimSendSIQueryRequest(_in_ OFFER_SI_QUERY_REQUEST_FILTER *request_filter, _out_ SI_QUERY_RESPONSE* query_resp);

/*****************************************************************************************
* Function : ENGAPIDvbSimGetSIQueryResponse
* Description : This function fetches the response for the query request made by EPG.
*               Same Core API APIRequestEventInfo(...) is used to fetch the response.
* Parameters:
*           _in_ ULONG tag: This is the tag value which was issued when the request was
*                           successfully made.
*           _out_ EVENT_INFO_RES* : This is the response structure filled by Core with the
*                                   respective value obtained from the private tables.
* Returns: STATUS:
*                   STATUS_SYNC : If the request will be served synchronously
*                   DATA_NOT_AVAILABLE: if the data is not available.
*                   ERROR: for any other errors.
*******************************************************************************************/
STATUS
	ENGAPIDvbSimGetSIQueryResponse(_in_ ULONG tag,	 _out_ EVENT_INFO_RES *event_info_res);

/*********************************************************************/
/* Function: ENGAPIDvbSimCancelSiQuery		                         */
/*                                                                   */
/* Description: To Cancel the on-going request.		                 */
/*                                                                   */
/* Returns:                                                          */
/*    void                                                           */
/* Parameters: Handler : Function pointer to handler.                */
/*********************************************************************/
STATUS
	ENGAPIDvbSimCancelSiQuery(_in_ SI_QUERY_TYPE siquery_type, _in_ ULONG tag);

/*********************************************************************/
/* Function: ENGAPIDvbSimGetSITableLoadStatus                        */
/*                                                                   */
/* Description: Notification Handler for SI Updates,                 */
/*                                                                   */
/* Returns:                                                          */
/*    void                                                           */
/* Parameters: Handler : Function pointer to handler.                */
/*********************************************************************/
STATUS
    ENGAPIDvbSimGetSITableLoadStatus(_in_ SITableID table_id,
        _out_ BOOLEAN *is_loaded);

STATUS
    ENGAPIDvbSimSetSITableLoadStatus(_in_ SITableID table_id,
        _in_ BOOLEAN load_status);

/*********************************************************************/
/* Function: ENGAPIDvbSimRegisterBroadcasterNetworkTuneHandler       */
/*                                                                   */
/* Description: Notification Handler for broadcaster network tune    */
/*                                                                   */
/* Returns:                                                          */
/*    void                                                           */
/* Parameters: Handler : Function pointer to handler.                */
/*********************************************************************/
void
    ENGAPIDvbSimRegisterBroadcasterNetworkTuneHandler(
        _in_ BroadcasterNetworkTuneClBk clbkFunc);

/*********************************************************************/
/* Function: ENGAPIDvbSimRegisterTMSBroadcasterNetworkTuneHandler    */
/*                                                                   */
/* Description: Method to register service list update callback      */
/*              function by RNC.                                     */
/*                                                                   */
/* Returns:                                                          */
/*    void                                                           */
/* Parameters: Handler : Function pointer to handler.                */
/*********************************************************************/
void ENGAPIDvbSimRegisterTMSBroadcasterNetworkTuneHandler(
        _in_ BroadcasterNetworkTuneClBk clbkFunc);

/*********************************************************************/
/* Function: ENGAPIDvbSimStartBroadcasterNetworkTuneTimer            */
/*                                                                   */
/* Description: starts the timer for broadcaster network tune        */
/*                                                                   */
/* Returns:                                                          */
/*    void                                                           */
/* Parameters: serv_loc : service locator                            */
/*********************************************************************/
void
    ENGAPIDvbSimStartBroadcasterNetworkTuneTimer(LOCATOR *serv_loc);

/*********************************************************************/
/* Function: ENGAPIDvbSimResetBroadcasterNetworkTuneTimer            */
/*                                                                   */
/* Description: resets the timer for broadcaster network tune        */
/*                                                                   */
/* Returns:                                                          */
/*    void                                                           */
/* Parameters: duration :Duration of the timer      .                */
/*********************************************************************/
void
    ENGAPIDvbSimResetBroadcasterNetworkTuneTimer(_in_ ULONG duration);

/*********************************************************************/
/* Function: ENGAPIDvbSimClearBroadcasterNetworkTuneTimer            */
/*                                                                   */
/* Description: clears the timer for broadcaster network tune        */
/*                                                                   */
/* Returns:                                                          */
/*    void                                                           */
/* Parameters: NONE                                 .                */
/*********************************************************************/
void
    ENGAPIDvbSimClearBroadcasterNetworkTuneTimer(void);

/*********************************************************************/
/* Function: ENGAPIDvbSimIsBroadcasterService                        */
/*                                                                   */
/* Description: Notification Handler for broadcaster network tune    */
/*                                                                   */
/* Returns:                                                          */
/*    BOOLEAN                                                        */
/* Parameters: serv_loc : service locator                            */
/*********************************************************************/
BOOLEAN
    ENGAPIDvbSimIsBroadcasterService(_in_ LOCATOR *serv_loc);

/*********************************************************************/
/* Function: ENGAPIDvbSimGetServiceListCache                         */
/*                                                                   */
/* Description: get service list cache                               */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
STATUS
    ENGAPIDvbSimGetServiceListCache(_in_ DVB_SERVICE_FILTER *srv_filter,
        _out_ DVB_SERVICE_LIST *srv_list);

/*********************************************************************/
/* Function: ENGAPIDvbSimDestroyServiceListCache                     */
/*                                                                   */
/* Description: Service list cache will be destroyed                 */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
STATUS
    ENGAPIDvbSimDestroyServiceListCache(_in_ DVB_SERVICE_FILTER *srv_filter);

/*********************************************************************/
/* Function: ENGAPIDvbSimGetServiceType                              */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
STATUS
    ENGAPIDvbSimGetServiceType(_in_ LOCATOR *serv_loc, _out_ SERVICE_TYPE *service_type);

/*********************************************************************/
/* Function: ENGAPIDvbSimGetServiceInfo                              */
/*                                                                   */
/* Description: get service info                                     */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
STATUS
    ENGAPIDvbSimGetServiceInfo(_in_ LOCATOR *serv_loc,
        _out_ DVB_SERVICE_INFO *service_info);

/*********************************************************************/
/* Function: ENGAPIDvbSimGetServiceName                              */
/*                                                                   */
/* Description: Service Name                                         */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
STATUS
    ENGAPIDvbSimGetServiceName(_in_ LOCATOR *serv_loc, _out_ UBYTE *serv_name,
        _in_out_ USHORT *size);

/*********************************************************************/
/* Function: ENGAPIDvbSimGetServiceDescription                       */
/*                                                                   */
/* Description: Service Description                                  */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
STATUS
    ENGAPIDvbSimGetServiceDescription(_in_ LOCATOR *serv_loc, _out_ UBYTE *serv_desc,
        _in_out_ USHORT *size);

/*********************************************************************/
/* Function: ENGAPIDvbSimGetServiceProviderName                      */
/*                                                                   */
/* Description: Service Description                                  */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
STATUS
    ENGAPIDvbSimGetServiceProviderName(_in_ LOCATOR *serv_loc, _out_ UBYTE *serv_provider,
        _in_out_ USHORT *size);

/*********************************************************************/
/* Function: ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber    */
/*                                                                   */
/* Description:  converts the pseudo chan number to service ref list */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
STATUS ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber(_in_ SERVICE_CHANNEL_NUM chan_num,
        _in_ SOURCE_TYPE source_type, _in_ BOOLEAN find_nearest_serv, _out_ LOCATOR *serv_loc);

/*********************************************************************/
/* Function: ENGAPIDvbSimGetExtendedServiceInfo                      */
/*                                                                   */
/* Description: get service info                                     */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
STATUS
    ENGAPIDvbSimGetExtendedServiceInfo(_in_ LOCATOR *serv_loc,
        _out_ EXTENDED_DVB_SERVICE_INFO *ext_service_info);

/*********************************************************************/
/* Function: ENGAPIDvbSimGetLinkageService                           */
/*                                                                   */
/*  Description   :This function looks up the specified linkage      */
/*                 type in the NIT or looks up the specified service */
/*                 in the BAT and then parses the linkage descriptor */
/*                 If one is present, and returns the contained      */
/*                 service.                                          */
/*                                                                   */
/* Returns:        OK if success, ERROR otherwise                    */
/*                                                                   */
/* Parameters:        _in_  UBYTE       table_type,                  */
/*                      _in_  UBYTE       linkage_type,              */
/*                      _out_ UBYTE*      buffer,                    */
/*                      _out_ USHORT*     length,                    */
/*                      _out_ LOCATOR*    service_locator            */
/*********************************************************************/
STATUS
    ENGAPIDvbSimGetLinkageService(_in_  UBYTE       table_type,
                                  _in_  UBYTE       linkage_type,
                                  _out_ UBYTE*      buffer,
                                  _out_ USHORT*     length,
                                  _out_ LOCATOR*    service_locator);

/*********************************************************************/
/* Function: ENGAPIDvbSimGetPrivateEPGInfoBits			             */
/*                                                                   */
/* Description          :Gets the private EPG info byte from SDT	 */
/*                                                                 	 */
/*                                                                   */
/* Returns:              OK if success, ERROR otherwise              */
/*                         							                 */
/*                                                     				 */
/* Parameters           :	_in_ locator *serv_locator				 */
/*						,	_in_ int epgInfoMask, 					 */
/*							_in_ int descriptor_Tag,				 */
/*							_out_ UBYTE *epg_info					 */
/*						,	_in_out_ *info_buffer_length				 */
/*********************************************************************/

STATUS
   	ENGAPIDvbSimGetPrivateEPGInfoBits(_in_ LOCATOR *serv_locator, _in_ int descriptor_Tag, _out_ UBYTE *epg_info, _in_out_ USHORT *info_buffer_length );


/************************************************************************/
/* Function: ENGAPIDvbSimGetStreamCompType					           	*/
/*                                                                     	*/
/* Description          :Gets the stream_content and component_type    	*/
/*								of component descriptor  from SDT      	*/
/*                        component_descriptor(){						*/
/*									descriptor_tag						*/
/*									descriptor_length					*/
/*									stream_content_ext					*/
/*									stream_content						*/
/*									component_type						*/
/*									component_tag						*/
/*									ISO_639_language_code 				*/
/*									for (i=0;i<N;i++){					*/
/*														text_char		*/
/*													 }					*/
/*									}									*/
/*                                       								*/
/*                                                						*/
/* Returns:              OK if success, ERROR otherwise  				*/
/*                         							              		*/
/*                                                     					*/
/* Parameters           :			_in_ locator *serv_locator			*/
/*						,	_out_ UBYTE *service_content, 				*/
/*						,	_out_ UBYTE *component_type			 		*/
/************************************************************************/
STATUS ENGAPIDvbSimGetStreamCompType(_in_ LOCATOR *serv_locator,
		_out_ UBYTE *stream_content, _out_ UBYTE *component_type);

/*********************************************************************/
/* Function				: ENGAPIDvbSimResetUpdateStatus			     */
/*                                                                   */
/* Description          :To reset the for corrosponding update       */
/*                       by mode type	                             */
/* Parameters           : _in_ mode 								 */
/*********************************************************************/

void ENGAPIDvbSimResetUpdateStatus( _in_ SI_UPDATE_INDEX mode);

/*********************************************************************/
/* Function: ENGAPIDvbSimGetUpdateStatus                             */
/*                                                                   */
/* Description          :find the update  for corrosponding mode     */
/*                       of inquiry                                  */
/*                                                                   */
/*                                                                   */
/* Returns:              BOOLEAN *ret                                */
/*                                                     				 */
/* Parameters           :	_in_ mode			                     */
/*********************************************************************/

 void  ENGAPIDvbSimGetUpdateStatus( _in_ SI_UPDATE_INDEX mode ,_out_ BOOLEAN *update_status );

/*********************************************************************/
/* Function: ENGAPIDvbSimGetFirstBroadcasterNetworkService	 		 */
/*                                                                   */
/* Description          : Function which will provide the first		 */
/*						  broadcaster network service				 */
/*                                                                   */
/* Returns				: STATUS     OK      if success ful otherwise*/
/*						  returns ERROR								 */
/*																	 */
/* Parameters           : _out_ LOCATOR *serv_loc					 */
/*				          _in_ SERVICE_TYPE svc_type				 */
/*********************************************************************/
STATUS ENGAPIDvbSimGetFirstBroadcasterNetworkService(_out_ LOCATOR *serv_loc, _in_ SERVICE_TYPE svc_type);

/************************************************************************/
/* Function: ENGAPIDvbSimGetBroadcasterNetworkService	 	     	    */
/*                                                                      */
/* Description          : Function provides the service locator         */
/*                        at given  		                            */
/*                        index		                                    */
/*						  broadcaster network service		            */
/*                                                                   	*/
/* Returns				: STATUS     OK  if success ful otherwise	    */
/*						  returns ERROR				                    */
/*												                        */
/* Parameters           : _out_ LOCATOR *serv_loc					    */
/*				          _in_ SERVICE_TYPE svc_type		            */
/*				          _in_ SITableID table_id   			        */
/*				          _in_ int index            				    */
/************************************************************************/
STATUS ENGAPIDvbSimGetBroadcasterNetworkService(_out_ LOCATOR *serv_loc,
	_in_ SERVICE_TYPE svc_type, _in_ SITableID table_id, _in_ USHORT service_index);

/************************************************************************/
/* Function: ENGAPIDvbSimGetMaxServiceGenreListSize                     */
/*                                                                      */
/* Description          : Get the maximum genre list size               */
/*                                                                      */
/* Returns              : return the maximum genre list size            */
/*                                                                      */
/************************************************************************/
ULONG ENGAPIDvbSimGetMaxServiceGenreListSize(void);

/************************************************************************/
/* Function : ENGAPIDvbSimRegisterServiceListUpdateHandler				*/
/*																		*/
/* Description : Method to register service list update callback		*/
/*				 function.												*/
/* Parameters : _in_ ServiceListUpdateClBk : callback function			*/
/*																		*/
/************************************************************************/
void ENGAPIDvbSimRegisterServiceListUpdateHandler(
    _in_ ServiceListUpdateClBk clbkFunc);

/************************************************************************/
/* Function : ENGAPIDvbSimRegisterTMSServiceListUpdateHandler			*/
/*																		*/
/* Description : Method to register service list update callback		*/
/*				 function by RNC.										*/
/* Parameters : _in_ ServiceListUpdateClBk : callback function			*/
/*																		*/
/************************************************************************/
void ENGAPIDvbSimRegisterTMSServiceListUpdateHandler(
        _in_ ServiceListUpdateClBk clbkFunc);

void ENGAPIDvbSimRegisterTMSServiceLogoUpdateHandler(
        _in_ ServiceLogoUpdateClbk clbkFunc);

void ENGAPIDvbSimRegisterTMSScheduleUpdateHandler(
        _in_ ScheduleUpdateClBk clbkFunc);

/************************************************************************/
/* Function : ENGAPIDvbSimGetIPServiceDeliveryInfo                      */
/*                                                                      */
/* Description : Method to get URL information for IP service.          */
/*                                                                      */
/* Parameters : _in_ SERVICE_REF *service_ref                           */
/*          _out_ IP_DELIVERY_DESC_EX *ip_delivery_desc                 */
/************************************************************************/

STATUS ENGAPIDvbSimGetIPServiceDeliveryInfo(_in_ SERVICE_REF *service_ref,
                             _out_ IP_DELIVERY_DESC_EX *ip_delivery_desc);

/************************************************************************/
/* Function : ENGAPIDvbSimGetGetRestartInfo                             */
/*                                                                      */
/* Description : Method to get restart information for service.         */
/*                                                                      */
/* Parameters : _in_ LOCATOR * serv_loc                                 */
/*          _out_ RESTART_SERVICE_PROPERTY *restart_info                */
/************************************************************************/
STATUS ENGAPIDvbSimGetGetRestartInfo(
                                _in_ LOCATOR                    *serv_loc,
                                _out_ RESTART_SERVICE_PROPERTY  *restart_info);

/************************************************************************/
/* Function : ENGAPIDvbSimGetRecordReplayInfo                           */
/*                                                                      */
/* Description : Method to get record/replay descriptor information     */
/*               for a service which includes record/replay/catcup/     */
/*               restart/npvr info                                      */
/*                                                                      */
/* Parameters : _in_ LOCATOR *serv_loc                                  */
/*              _out_ UBYTE *rec_rep_info                               */
/************************************************************************/
STATUS ENGAPIDvbSimGetRecordReplayInfo(_in_ LOCATOR *serv_loc,
                                       _out_ UBYTE *rec_rep_info);

/************************************************************************/
/* Function : ENGAPIDvbSimGetTimeshifAvailableInfo                      */
/*                                                                      */
/* Description : Method to get TSTV information for service.            */
/*                                                                      */
/* Parameters : _in_ LOCATOR * serv_loc                                 */
/*              _out_ BOOLEAN *timeshift_available                      */
/************************************************************************/

STATUS ENGAPIDvbSimGetTimeshiftAvailableInfo(_in_ LOCATOR   *serv_loc,
                                             _out_ BOOLEAN  *timeshift_available);

/************************************************************************/
/* Function : ENGAPIDvbSimIsBroadcasterNetworkService					*/
/*																		*/
/* Description : Method to check whether passed service n/w id belongs  */
/*				 to broadcaster n/w id or not							*/
/*																		*/
/* Parameters : _in_ USHORT nw_id										*/
/*                                                                      */
/* Returns : STATUS OK if success ful otherwise ERROR					*/
/************************************************************************/
BOOLEAN ENGAPIDvbSimIsBroadcasterNetworkService(_in_ USHORT nw_id);

/*********************************************************************/
/* Function: ENGAPIDvbSimRegisterTOTUpdateHandler                    */
/*                                                                   */
/* Description: Notification Handler for TOT Updates,                */
/*                                                                   */
/* Returns: void                                                     */
/*                                                                   */
/* Parameters: Handler : Function pointer to handler.                */
/*********************************************************************/
void ENGAPIDvbSimRegisterTOTUpdateHandler(_in_ TOTUpdateClBk clbkFunc);

/************************************************************************/
/* Function : ENGAPIDvbSimRegisterTMSTOTUpdateHandler                   */
/*                                                                      */
/* Description : Method to register tot update callback                 */
/*               function by RNC.                                       */
/*                                                                      */
/* Returns: void                                                        */
/*                                                                      */
/* Parameters : _in_ TOTUpdateClBk : callback function                  */
/************************************************************************/
void ENGAPIDvbSimRegisterTMSTOTUpdateHandler(_in_ TOTUpdateClBk clbkFunc);

/************************************************************************/
/* Function : ENGAPIDvbSimRegisterTMSTDTUpdateHandler                   */
/*                                                                      */
/* Description : Method to register tdt update callback                 */
/*               function by RNC.                                       */
/*                                                                      */
/* Returns: void                                                        */
/*                                                                      */
/* Parameters : _in_ TDTUpdateClBk : callback function                  */
/************************************************************************/
void ENGAPIDvbSimRegisterTMSTDTUpdateHandler(_in_ TDTUpdateClBk clbkFunc);


/*********************************************************************************/
/* Function     : ENGAPIDvbSimGetDefaultSiLanguagePref                           */
/*                                                                               */
/*  Description :This function reads the client definition for default si        */
/*                language and fills the out param with this info                */
/*                                                                               */
/* Returns      : OK if success, ERROR otherwise                                 */
/* Parameters   : _out_  ISO639*       arg_default_si_lang                       */
/*********************************************************************************/
STATUS ENGAPIDvbSimGetDefaultSiLanguagePref( _out_ ISO639* arg_default_si_lang);

/*********************************************************************************/
/* Function     : ENGAPIDvbSimSetSiLanguagePref                                  */
/*                                                                               */
/*  Description :This function sets the default si language with CORE            */
/*                                                                               */
/* Returns      : OK if success, ERROR otherwise                                 */
/* Parameters   : _in_  ISO639       default_si_lang                             */
/*********************************************************************************/
STATUS ENGAPIDvbSimSetSiLanguagePref(_in_ ISO639  default_si_lang);

/*********************************************************************************/
/* Function     : ENGAPIDvbSimGetTimeOffset                                      */
/*                                                                               */
/*  Description :This function reads teh last cached value of time offset        */
/*                extracted from TOT notification.                               */
/*                                                                               */
/* Returns      : OK if success, ERROR otherwise                                 */
/* Parameters   : _out_  LONG*       offset                                      */
/*********************************************************************************/
STATUS ENGAPIDvbSimGetTimeOffset( _out_ LONG* offset);


/***********************Internal Functons To AppEngine************************/

/********************************************************************************/
/* Function: DVBSIM_InitGlobals													*/
/*																				*/
/* Description: Function To Initialize Unitialized global variable				*/
/*			   																	*/
/* Returns: void																*/
/*																				*/
/*Parameters: void 																*/
/*			 																	*/
/********************************************************************************/
void DVBSIM_InitGlobals(void);


/*********************************************************************/
/* Function: DVBSI_Init                                              */
/*                                                                   */
/* Description: DVB SI Database Initialization function              */
/*                Called at the time of app init. Informs the core   */
/*                about schedule requirement for the EPG.            */
/* Note: Multitasking wouldn't start by this time.                   */
/*                                                                   */
/* Returns:                                                          */
/*   void                        .                                   */
/*                                                                   */
/* Parameters:                                                       */
/*********************************************************************/
void
    DVBSIM_Init(void);


/*********************************************************************/
/* Function: DVBSIM_Handler                                          */
/*                                                                   */
/* Description:  Event handler                                       */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*  ULONG       event               IN                               */
/*  void*       payload             IN                               */
/*********************************************************************/
STATUS
    DVBSIM_Handler(_in_ ULONG event, _in_ void *payload);

/*********************************************************************/
/* Function: DVBSIM_GetPseudoChannel                                 */
/*                                                                   */
/* Description:  converts the service ref to pseudo chan number      */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
STATUS
    DVBSIM_GetPseudoChannelNumber(_in_ LOCATOR *serv_loc,
        _out_ SERVICE_CHANNEL_NUM *chan_number);

STATUS
    DVBSIM_GetReplacementServiceBATLinkage(_in_ UBYTE linkageType, _out_ UBYTE* buffer,
        _out_ USHORT* length, _out_ SERVICE_REF* service_ref);

/*********************************************************************/
/* Function: DVBSIM_GetReplacementServiceBATLinkage                  */
/*                                                                   */
/* Description: Get the service reference of the service of the      */
/*              specified linkage type.                              */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/

STATUS
    DVBSIM_GetReplacementServiceBATLinkage(_in_ UBYTE linkageType, _out_ UBYTE* buffer,
        _out_ USHORT* length, _out_ SERVICE_REF* service_ref);

/*********************************************************************/
/* Function: DVBSIM_ServTypeMaskFromServType                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
ULONG
    DVBSIM_ServTypeMaskFromServType(_in_ SERVICE_TYPE service_type);

/*********************************************************************/
/* Function : DVBSIM_EnableAllScheduleInfo                           */
/*                                                                   */
/* Description : Enable the acquisition of the EIT subtable.         */
/*                                                                   */
/* Returns :  STATUS     OK   if success else returns ERROR			 */
/*********************************************************************/
STATUS DVBSIM_EnableAllScheduleInfo(void);

/*********************************************************************/
/* Function : DVBSIM_DisableAllEITScheduleInfo                       */
/*                                                                   */
/* Description : Disable the acquisition of the EIT subtable		 */
/*               (by clearing serv_status(SERV_EIT_ENABLED) flag in	 */
/*				 BAT index array.									 */
/*                                                                   */
/* Returns :  STATUS     OK   if success else returns ERROR			 */
/*********************************************************************/
STATUS DVBSIM_DisableAllEITScheduleInfo(void);

#ifdef FEATURE_HYBRID_SERVICE_LIST
/*********************************************************************/
/* Function : DVBSIM_EnableScheduleInfo								 */
/*                                                                   */
/* Description : Enable the acquisition of the EIT subtable based on */
/*				 input param bouquet_id.							 */
/*                                                                   */
/* Returns :  STATUS     OK   if success else returns ERROR			 */
/*																	 */
/* Parameters : _in_ USHORT bouquet_id								 */
/*                                                                   */
/* NOTE : Use DVBSIM_EnableAllScheduleInfo() API if purpose is to 	 */
/*        enable the sch info for all the services.					 */
/*********************************************************************/
STATUS DVBSIM_EnableScheduleInfo(_in_ USHORT bouquet_id);

/*********************************************************************/
/* Function : DVBSIM_GetStartAndEndIndex                             */
/*                                                                   */
/* Description : Method returns the start index and end_index of IP  */
/*               logical BAT table(BAT service data array) if        */
/*               FEATURE_HYBRID_SERVICE_LIST is defined. And also it */
/*               returns STATUS error when start & end index values  */
/*               are same i.e. when the IP logical BAT table doesn't */
/*               contain any IP services                             */
/* Parameters : _in_out_ USHORT *start_index                         */
/*              _in_out_ USHORT *end_index                           */
/*                                                                   */
/* Returns : STATUS                                                  */
/*********************************************************************/

STATUS DVBSIM_GetStartAndEndIndex(_in_out_ USHORT *start_index,
    _in_out_ USHORT *end_index);

#endif /*FEATURE_HYBRID_SERVICE_LIST*/

/**********************************************************************/
/* Function : DVBSIM_DisableEITScheduleAndPFInfo                      */
/*                                                                    */
/* Description : Disable the acquisition of the EIT subtable          */
/*               (by clearing serv_status(SERV_EIT_ENABLED) flag in   */
/*               Broadcaster list index (BAT/NIT) array)based on input*/
/*                param delivery_tag.                                 */
/* Returns :  STATUS     OK   if success else returns ERROR           */
/*                                                                    */
/* Parameters : _in_ UBYTE delivery_tag                               */
/*                                                                    */
/* NOTE : Use DVBSIM_DisableAllEITScheduleInfo() API if purpose is    */
/*        to disable the sch info for all the services.               */
/**********************************************************************/
STATUS DVBSIM_DisableEITScheduleAndPFInfo( _in_ UBYTE delivery_tag);

XSTATUS
	DVBSIM_DisableEITPFScheduleInfo(_in_ LOCATOR *loc);

XSTATUS
	DVBSIM_EnableEITPFScheduleInfo(_in_ LOCATOR *loc);

/*********************************************************************/
/* Function: DVBSIM_DisableScheduleInfo                              */
/*                                                                   */
/* Description          :Get the service info from BAT table 		 */
/*                        and synopsis) for specified services       */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :                                            */
/*                      :                                            */
/* Parameters           : _in_ LOCATOR *service_loc                  */
/*********************************************************************/
STATUS
    DVBSIM_getDVBServiceInfo(_in_ LOCATOR *serv_loc, _in_out_ DVB_SERVICE_INFO *serv_info);

/*********************************************************************/
/* Function: DVBSIM_CheckIfPseudoChIsInTable                         */
/*                                                                   */
/* Description          : Checks for the presence of the given       */
/*                        pseudo channel number in the BAT table     */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :                                            */
/*                      :                                            */
/* Parameters           : _in_  USHORT              pseudo_ch        */
/*                        _out_ BOOLEAN             *ch_found        */
/*                        _out_ USHORT              *index           */
/*********************************************************************/
STATUS
    DVBSIM_CheckIfPseudoChIsInTable (_in_ USHORT pseudo_ch, _out_
            BOOLEAN *ch_found, _out_ USHORT *serv_index, _in_ BOOLEAN find_nearest_serv);


/*********************************************************************/
/* Function: DVBSIM_ResetServiceExtendedLocatorInfo					 */
/*                                                                   */
/* Description          : resets the static variables which holds the*/
/*  service extended information									 */
/*                                                                   */
/* Returns				: NONE										 */
/* Parameters           : NONE										 */
/*********************************************************************/
void
    DVBSIM_ResetServiceExtendedLocatorInfo (void);

/*********************************************************************/
/* Function: DVBSIM_ResetServiceExtendedLocatorInfo			 		 */
/*                                                                   */
/* Description          : resets the static variables which holds the*/
/*  service extended information	 								 */
/*                                                                   */
/* Returns				: STATUS     OK      if success ful otherwise*/
/*						  returns ERROR								 */
/*																	 */
/* Parameters           : _in_ DVB_SERVICE_REF service_ref			 */
/*				      _out_ DVB_EVENT_REF   *event_ref				 */
/*********************************************************************/
STATUS
	DVBSIM_GetEventRefFromServiceRef(_in_ SERVICE_REF *service_ref,_out_ DVB_EVENT_REF   *event_ref );

#ifdef FEATURE_EPG_COLOURING
/*********************************************************************/
/* Function: ENGAPIDvbSimGetServiceInfoExtn                          */
/*                                                                   */
/* Description          : gets the Extended Service Information.     */
/*      It constitutes 1. Enable status of the service in the card.  */
/*      2. Bit position, using whcih Service is enabled.             */
/*                                                                   */
/* Returns              : STATUS     OK      if successful otherwise */
/*                        returns ERROR                              */
/*                                                                   */
/* Parameters           : _in_ LOCATOR *loc                          */
/*                    _out_ DVB_SERVICE_INFO_EXTN  *service_info_extn*/
/*********************************************************************/
STATUS
    ENGAPIDvbSimGetServiceInfoExtn(_in_ LOCATOR *loc,
                                _out_ DVB_SERVICE_INFO_EXTN *service_info_extn);

/*********************************************************************/
/* Function: DVBSIM_UpdateRegionDataBlock                            */
/*                                                                   */
/* Description          : Updates the EPG Colouring data block       */
/*                                                                   */
/* Returns              : STATUS     OK      if successful otherwise */
/*                        returns ERROR                              */
/*                                                                   */
/* Parameters           : _in_ UBYTE *region_data_block              */
/*                                                                   */
/*********************************************************************/
STATUS
    DVBSIM_UpdateRegionDataBlock(_in_ UBYTE *region_data_block);

/*********************************************************************/
/* Function: DVBSIM_GetRegionDataBuffer                              */
/*                                                                   */
/* Description          : Retrieves the EPG colouring data block info*/
/*                                                                   */
/* Returns              : STATUS     OK      if successful otherwise */
/*                        returns ERROR                              */
/*                                                                   */
/* Parameters           : _out_ UBYTE *region_data_block             */
/*                                                                   */
/*********************************************************************/
STATUS
    DVBSIM_GetRegionDataBuffer(_out_ UBYTE *region_data_block);

/*********************************************************************/
/* Function: DVBSIM_UpateServiceEnabledData                          */
/*                                                                   */
/* Description          : Updates Service enabled info for all       */
/*                        services by CA Descriptor svc_enable_bit   */
/*                                                                   */
/* Returns              : STATUS OK if successful otherwise ERROR    */
/*                                                                   */
/* Parameters           : void                                       */
/*                                                                   */
/*********************************************************************/
STATUS DVBSIM_UpateServiceEnabledData(void);

#endif /* FEATURE_EPG_COLOURING */

/*********************************************************************/
/* Function: DVBSIM_CheckIfServRefIsInTable                         */
/*                                                                   */
/* Description          : Checks for the presence of the given       */
/*                       service locator in the BAT table     */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :                                            */
/*                      :                                            */
/* Parameters           : _in_  LOCATOR service_loc        */
/*                        _out_ BOOLEAN             *service_found        */
/*                        _out_ USHORT              *service_index           */
/*********************************************************************/
STATUS DVBSIM_CheckIfServRefIsInTable(_in_ LOCATOR *service_loc,
    _out_ BOOLEAN *service_found, _out_ USHORT *service_index);

/*********************************************************************/
/* Function: DVBSIM_GetServiceLocatorAtIndex			 			 */
/*                                                                   */
/* Description          : Function Get Service Locator At given Index*/
/*  	 															 */
/*                                                                   */
/* Returns				: STATUS     OK      if success ful otherwise*/
/*						  returns ERROR								 */
/*																	 */
/* Parameters           : _in_ USHORT serv_index			         */
/*                        _out_ LOCATOR *service_locator		     */
/*                                                                   */
/*********************************************************************/
STATUS DVBSIM_GetServiceLocatorAtIndex(_in_ USHORT serv_index,
    _out_ LOCATOR *service_locator);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

/*********************************************************************/
/* Function: DVBSIM_FindNearestChannelNumber                         */
/*                                                                   */
/* Description: To find the nearest match if input channel number    */
/*              not found in broadcaster list(NIT/BAT)               */
/*                                                                   */
/* Returns : STATUS OK if success otherwise                          */
/*                        returns ERROR                              */
/*                                                                   */
/*                                                                   */
/*  Parameters _in_ SERVICE_CHANNEL_NUM chan_num                     */
/*              _out_ SERVICE_CHANNEL_NUM *serv_chan_num             */
/*              _out_ BOOLEAN *ch_found                              */
/*********************************************************************/
STATUS DVBSIM_FindNearestChannelNumber(_in_ SERVICE_CHANNEL_NUM chan_num,
            _out_ SERVICE_CHANNEL_NUM *serv_chan_num, _out_ BOOLEAN *ch_found);

/*********************************************************************/
/* Function: DVBSIM_GetFilteredBroadcasterServiceList			 	 */
/*                                                                   */
/* Description          : Function to get the filtered broadcaster   */
/*                          List according to passed filter		     */
/*									 								 */
/*                                                                   */
/* Returns				: STATUS     OK      if success ful otherwise*/
/*						  returns ERROR								 */
/*																	 */
/* Parameters           : _in_ EPG_SERVICE_LIST_FILTER *serv_filter  */
/*						  _out_ FILTER_BAT_SERVICE_LIST              */
/*							**filtered_broadcaster_list		  		 */
/*********************************************************************/
STATUS DVBSIM_GetFilteredBroadcasterServiceList(_in_ EPG_SERVICE_LIST_FILTER *serv_filter,
		_out_ FILTERED_BROADCASTER_SERVICE_LIST **filtered_broadcaster_list);

/*********************************************************************/
/* Function: DVBSIM_GetFilteredCategoryServiceList			 		 */
/*                                                                   */
/* Description          : Function to get the filtered broadcaster 	 */
/*						  List according to passed filter			 */
/*									 								 */
/*                                                                   */
/* Returns				: STATUS     OK      if success ful otherwise*/
/*						  returns ERROR								 */
/*																	 */
/* Parameters           : _in_  EPG_SERVICE_LIST_FILTER *serv_filter */
/*                        _out_ FILTERED_CATEGORY_SERVICE_LIST       */
/*                                  **category_serv_list             */
/*                        _in_ LIST_SORT_CRITERIA *criteria          */
/*********************************************************************/
STATUS
    DVBSIM_GetFilteredCategoryServiceList(_in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                                            _out_ FILTERED_CATEGORY_SERVICE_LIST **category_serv_list,
                                            _in_ LIST_SORT_CRITERIA *criteria);

/*********************************************************************/
/* Function: DVBSIM_InitialiseBlockedInfo	        		 		 */
/*                                                                   */
/* Description          : Function to Initialise Blocked Info		 */
/*						  In Broadcaster List	 	    			 */
/*                                                                   */
/* Returns				:											 */
/*						  											 */
/*																	 */
/* Parameters           : _in_ BOOLEAN flush						 */
/*				      	  TRUE: if block Service List Updates		 */
/*						   so it will reset favourite info	         */
/*						  in BAT Array before re					 */
/*						  populate the Block Information.		     */
/*						  FALSE:on BAT/NIT Updates					 */
/*																	 */
/*																	 */
/*********************************************************************/
void DVBSIM_InitialiseBlockedInfo(_in_ BOOLEAN flush);

/*********************************************************************/
/* Function: DVBSIM_InitialiseFavouriteInfo		            	 	 */
/*                                                                   */
/* Description          : Function to Initialise Favourite Info		 */
/*						  In Broadcaster List	 					 */
/*                                                                   */
/* Returns				:											 */
/*						  											 */
/*																	 */
/* Parameters           : _in_ BOOLEAN flush						 */
/*				      	  TRUE: if Favourite Service List			 */
/*						  Updates so it will reset favourite info	 */
/*						  in BAT Array before re					 */
/*						  populate the Favourite Information.		 */
/*						  FALSE:on BAT/NIT Update					 */
/*																	 */
/*																	 */
/*********************************************************************/
 void DVBSIM_InitialiseFavouriteInfo(_in_ BOOLEAN flush);

/*********************************************************************/
/* Function: DVBSIM_ResetUserInfo                                    */
/*                                                                   */
/* Description          : Function to reset User Info in BAT List    */
/*                                                                   */
/* Returns              :                                            */
/*                                                                   */
/*                                                                   */
/* Parameters           : _in_ reset_mask                            */
/*                        USER_INFO_BLOCKED_RESET_MASK               */
/*                              to reset blocked info OR             */
/*                        USER_INFO_FAV_RESET_MASK                   */
/*                              to reset fav info OR                 */
/*                        USER_INFO_PROFILE_SERVICE_RESET_MASK       */
/*                              to reset profile service info        */
/*********************************************************************/
void DVBSIM_ResetUserInfo(_in_ USHORT reset_mask);

/*********************************************************************/
/* Function: DVBSIM_UpdateUserInfo                                   */
/*                                                                   */
/* Description          : Function to update User Info in BAT List   */
/*                                                                   */
/* Returns              :                                            */
/*                                                                   */
/*                                                                   */
/* Parameters           : _in_ USHORT serv_index                     */
/*                        _in_ USHORT user_mask                      */
/*********************************************************************/
void DVBSIM_UpdateUserInfo(_in_ USHORT serv_index, _in_ USHORT user_mask);

/*********************************************************************/
/* Function: DVBSIM_ProcessService			 						 */
/*                                                                   */
/* Description          : Function to process the service.			 */
/*						  In BAT List based on channel number        */
/*                                                                   */
/* Returns				: BOOLEAN									 */
/*						  											 */
/*																	 */
/* Parameters           _in_ SERVICE_REF service_ref                 */
/*				      	  _in_ SERVICE_TYPE service_type             */
/*                        _in_ EPG_SERVICE_LIST_FILTER *filter       */
/*						  _in_ BOOLEAN *is_first_radio_service		 */
/*                        _in_ LIST_SORT_TYPE *criteria              */
/*                        _out USHORT *genre_order                   */
/*********************************************************************/

BOOLEAN
	    DVBSIM_ProcessService(_in_ SERVICE_REF service_ref,
                          _in_ SERVICE_TYPE service_type,
                          _in_ SERVICE_CHANNEL_NUM pseudo_ch,
                          _in_ EPG_SERVICE_LIST_FILTER *filter,
                            _in_ BOOLEAN *is_first_radio_service,
                            _in_ LIST_SORT_CRITERIA *criteria,
                            _in_ USHORT *genre_order);

/*********************************************************************/
/* Function: DVBSIM_ProcessServiceCAType                             */
/*                                                                   */
/* Description          : Function to determine the CA type & check  */
/*                        if filter CA type matches with a particular*/
/*                                  service                          */
/*                                                                   */
/* Returns              : BOOLEAN                                    */
/*                                                                   */
/*                                                                   */
/* Parameters           _in_ ULONG ca_type_mask    -> of filter      */
/*                       _in_ UBYTE free_ca_mode   -> of a service   */
/*********************************************************************/

BOOLEAN
    DVBSIM_ProcessServiceCAType(_in_ ULONG ca_type_mask, _in_ UBYTE free_ca_mode);


/*********************************************************************/
/* Function: DVBSIM_ProcessServiceBasedOnSlot                        */
/*                                                                   */
/* Description          : Function to process the service.			 */
/*						  In BAT List based on service index         */
/*                                                                   */
/* Returns				: BOOLEAN									 */
/*						  											 */
/*																	 */
/* Parameters               _in_ EPG_SERVICE_LIST_FILTER *filter     */
/*                          _in_ USHORT slot                   */
/*********************************************************************/

BOOLEAN
    DVBSIM_ProcessServiceBasedOnSlot(_in_ EPG_SERVICE_LIST_FILTER *filter,
                          _in_ USHORT slot);

/*********************************************************************/
/* FUNCTION: DVBSIM_ProcessEITInfo                                   */
/*                                                                   */
/* Description: Function to process the service                      */
/*              based on the EIT information                         */
/*                                                                   */
/* Returns: BOOLEAN - TRUE if the service can be added in the list   */
/*                    FALSE if it cannot be added in the list        */
/*                                                                   */
/*Parameters : _in_ UBYTE filter_eit_bit                             */
/*             _in_ SERV_INFO *serv_info                             */
/*********************************************************************/
BOOLEAN
    DVBSIM_ProcessEITInfo(_in_ UBYTE filter_eit_bit,
                            _in_ SERV_INFO *serv_info);


/******************************************************************************
* Function Name : DVBSIM_GetNewFilteredBroadcasterServiceList
* Description   : Function to get the free available static DVB service  list
*
*
* Parameters    : OUT FILTERED_BROADCASTER_SERVICE_LIST filtered_broadcaser_list
*                   :pointer to the filtered list
*
* Returns       : STATUS - OK if success, ERROR otherwise
******************************************************************************/
STATUS DVBSIM_GetNewFilteredBroadcasterServiceList(_out_
        FILTERED_BROADCASTER_SERVICE_LIST **filtered_broadcaser_list);

/******************************************************************************
* Function Name : DVBSIM_GetNumberOfService
* Description   : Function to get the number of Broadcaster services
*
*
* Parameters    : Void
*
* Returns       : USHORT: total number of Broadcaster services
******************************************************************************/
USHORT DVBSIM_GetNumberOfService(void);

/******************************************************************************
* Function Name : DVBSIM_GetNewFilteredCategoryServiceList
* Description   : Function to get the free available static DVB category service list
*
*
* Parameters    : OUT FILTERED_CATEGORY_SERVICE_LIST filtered_category_list:
*                 pointer to the filtered list
*
* Returns       : STATUS - OK if success, ERROR otherwise
******************************************************************************/
STATUS DVBSIM_GetNewFilteredCategoryServiceList(_out_ FILTERED_CATEGORY_SERVICE_LIST **filtered_category_list);

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

/*********************************************************************/
/* Function: DVBSIM_GetEPGServiceInfoAtIndex			 			 */
/*                                                                   */
/* Description          : Function Get EPGService Info At given Index*/
/*  	 															 */
/*                                                                   */
/* Returns				: STATUS     OK      if success ful otherwise*/
/*						  returns ERROR								 */
/*																	 */
/* Parameters           : _in_ USHORT serv_index			         */
/*                        _out_ EPG_SERVICE_INFO *serv_info          */
/*                                                                   */
/*********************************************************************/
STATUS
    DVBSIM_GetEPGServiceInfoAtIndex(_in_ USHORT serv_index, _out_ EPG_SERVICE_INFO *serv_info);

/*********************************************************************/
/* Function: DVBSIM_IsServiceAvailable                               */
/*                                                                   */
/* Description: To check whether service is found in BAT list        */
/*                                                                   */
/* Returns: BOOLEAN - TRUE if found else FALSE                       */
/*                                                                   */
/* Parameters: _in_ USHORT pseudo_ch                                 */
/*********************************************************************/
BOOLEAN DVBSIM_IsServiceAvailable(_in_ USHORT pseudo_ch);


/*********************************************************************/
/* Function				: DVBSIM_LockNewTableProcessing				 */
/*                                                                   */
/* Description          : Lock the table processing during scanning  */
/*                                                                   */
/* Returns				: void										 */
/*																	 */
/* Parameters           : void										 */
/*********************************************************************/
void
    DVBSIM_LockNewTableProcessing(void);

/*********************************************************************/
/* Function				: DVBSIM_UnlockNewTableProcessing			 */
/*                                                                   */
/* Description          : Unlock the table processing only after	 */
/*                        scanning                                   */
/* Returns				: void										 */
/*																	 */
/* Parameters           : void										 */
/*********************************************************************/
void
    DVBSIM_UnlockNewTableProcessing(void);

/*********************************************************************/
/* Function				: DVBSIM_EnableBouquet						 */
/*                                                                   */
/* Description          : Re-enable the Bouquet with default Bouquet */
/*						  value.									 */
/* Returns				: void										 */
/*																	 */
/* Parameters           : void										 */
/*********************************************************************/
void
    DVBSIM_EnableBouquet(void);

/*********************************************************************/
/* Function				: DVBSIM_ClearServices	    				 */
/*                                                                   */
/* Description          : Clears the previous cached Broadcaster     */
/*                        services                                   */
/* Returns				: void										 */
/*																	 */
/* Parameters           : void										 */
/*********************************************************************/
STATUS DVBSIM_ClearServices(void);

/**********************************************************************/
/* Function		: DVBSIM_IsBroadcasterServicesIncludedInStoredServices*/
/*                                                                    */
/* Description          : Method returns TRUE if the all the BAT 	  */
/*						  services are included in stored services    */
/* Returns				: BOOLEAN									  */
/*																	  */
/* Parameters           : void										  */
/**********************************************************************/
BOOLEAN DVBSIM_IsBroadcasterServicesIncludedInStoredServices(void);

/**********************************************************************/
/* Function				: DVBSIM_GetServiceAt					  */
/*                                                                    */
/* Description          : Method returns the Broadcaster service at . */
/*					  index  services are included in stored services */
/* Returns				: OK - if the parameters are valid & able to  */
/*						 find the broadcaster services. ERROR otherwise*/
/*																	  */
/* Parameters           : _in_ USHORT srv_index,					  */
/*						  _out_ DVB_SERVICE_INFO *serv_info			  */
/**********************************************************************/
STATUS
    DVBSIM_GetServiceAt(_in_ USHORT srv_index, _out_ DVB_SERVICE_INFO *serv_info);

/**********************************************************************/
/* Function             : DVBSIM_IsEqualServiceGenreList              */
/*                                                                    */
/* Description          : Checks the equality of the genre list       */
/*                                                                    */
/* Returns              : TRUE if found else FALSE                    */
/*                                                                    */
/* Parameters           : _in_ service_genre_info_1                   */
/*                        _in_ service_genre_info_2                   */
/**********************************************************************/
BOOLEAN
    DVBSIM_IsEqualServiceGenreList(_in_ DVB_SERVICE_GENRE_INFO *service_genre_info_1, _in_ DVB_SERVICE_GENRE_INFO *service_genre_info_2);

/*********************************************************************/
/* Function: DVBSIM_ProcessStartChannelNumber			 			 */
/*                                                                   */
/* Description          : Function to process Start Channel number . */
/*						  filtering in list In Broadcaster List	 	 */
/*                                                                   */
/* Returns				: BOOLEAN									 */
/*						  											 */
/*																	 */
/* Parameters           : _in_ ULONG pseudo_ch				 */
/*				      	  _in_ ULONG start_ch_num			 */
/*                                   */
/*						  		 */
/*********************************************************************/
 BOOLEAN
	DVBSIM_ProcessStartChannelNumber(_in_ ULONG pseudo_ch, _in_ ULONG start_ch_num);

/*********************************************************************/
/* Function: DVBSIM_ProcessEndChannelNumber			 						 */
/*                                                                   */
/* Description          : Function to process End Channel number filtering in list.			 */
/*						  	 							 */
/*                                                                   */
/* Returns				: BOOLEAN									 */
/*						  											 */
/*																	 */
/* Parameters           : _in_ ULONG pseudo_ch				 */
/*				      	  _in_ ULONG end_ch_num			 */
/*                                   								*/
/*						  							 */
/*********************************************************************/
 BOOLEAN
	DVBSIM_ProcessEndChannelNumber(_in_ ULONG pseudo_ch, _in_ ULONG end_ch_num);

/*********************************************************************/
/* Function:	DVBSIM_DisableEitService						     */
/*																	 */
/* Description: Disables the EIT Services			    			 */
/*																	 */
/* Returns: 														 */
/*						:											 */
/*						:											 */
/* Parameters:														 */
/*				_in_ SERVICE_REF *service_ref					     */
/*              _out_ TABLE_TYPE table	 					         */
/*********************************************************************/
void
    DVBSIM_DisableEitService(_in_ SERVICE_REF *service_ref, _in_ TABLE_TYPE table);

/*********************************************************************/
/* Function:	DVBSIM_EnableEitService						     */
/*																	 */
/* Description:Enables the EIT Services					  			 */
/*																	 */
/* Returns: 														 */
/*																	 */
/*						:											 */
/* Parameters:														 */
/*				_in_ SERVICE_REF *service_ref					     */
/*              _out_ TABLE_TYPE table	 					         */
/*********************************************************************/
void
    	DVBSIM_EnableEitService(SERVICE_REF *service_ref, TABLE_TYPE table);

/*********************************************************************/
/* Function:	DVBSIM_GetServiceLocatorFromActualChannelNumber      */
/*																	 */
/* Description:Get the service locator from actual channel number.   */
/*              In enhanced favourite feature, Engine will generate  */
/*              unique number to each favioure and application can   */
/*              do the DCA with this channel number.                 */
/*																	 */
/* Returns: STATUS                                                   */
/*																	 */
/* Parameters:														 */
/*				_in_ SERVICE_CHANNEL_NUM chan_num                    */
/*              _out_ LOCATOR *serv_loc	 					         */
/*********************************************************************/
STATUS DVBSIM_GetServiceLocatorFromActualChannelNumber(_in_ SERVICE_CHANNEL_NUM chan_num,
        _out_ LOCATOR *serv_loc, _in_ BOOLEAN find_nearest_serv);

/*********************************************************************/
/* Function    : ENGAPIDvbSimGetLinkageServices                      */
/* Description : This function looks up the specified linkage        */
/*               type in the NIT or looks up the specified service   */
/*               in the BAT and then parses the linkage descriptors  */
/*               If one is present, and returns the contained        */
/*               service.This method is used as std list creation of */
/*               of engine.                                          */
/* Returns     : OK if success, ERROR otherwise                      */
/* Parameters  : _in_  UBYTE       table_type,                       */
/*               _in_  UBYTE       linkage_type,                     */
/*               _out_ LINKAGE_DESC_INFO*      info,                 */
/*               _out_ srv_list_size*     size,                      */
/*********************************************************************/
STATUS
ENGAPIDvbSimGetLinkageServices(_in_ UBYTE table_type, _in_ UBYTE linkage_type,
                                      _out_ LINKAGE_DESC_INFO** linkage_desc_info,
                                      _out_ USHORT* srv_list_size);

/*********************************************************************/
/* Function    : ENGAPIDvbSimGetLinkageServicesEx                  */
/* Description : This function looks up the specified linkage        */
/*               type in the NIT or BAT or SDT or EIT based on the */
/*               input Table type present in request_info, and then */
/*               parses the linkage descriptors. This function is used*/
/*               when Application provides request info based on the*/
/*               Table Type.If one is present,and returns the contained*/
/*               service.This method is used as std list creation of engine.*/
/* Returns     : OK if success, ERROR otherwise                      */
/* Parameters  :	 _in_  LINKAGE_DESC_REQUEST_INFO*       request_info,  - - */
/*                                   descriptor specifying the linkage descriptor request  */
/*              		 _out_ LINKAGE_DESC_INFO*      		linkage_desc_info,       */
/*               		_out_ srv_list_size*     					size,                         */
/*********************************************************************/
STATUS
ENGAPIDvbSimGetLinkageServicesEx(_in_ LINKAGE_DESC_REQUEST_INFO*request_info,
                                      _out_ LINKAGE_DESC_INFO** linkage_desc_info,
                                      _out_ USHORT* srv_list_size);

/*********************************************************************************/
/* Function   : ENGAPIDvbSimDestroyLinkageServicesCache                          */
/*              This function will free the buffer allocated for linage services.*/
/*                                                                               */
/* Returns    : void                                                             */
/* Parameters : void                                                             */
/*********************************************************************************/
void ENGAPIDvbSimDestroyLinkageServicesCache(void);

/*********************************************************************************/
/* Function     : ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID              */
/*                                                                               */
/*  Description :This function looks up the passed linkage service in linkage    */
/*                service list  and will return the actual service group id from */
/*                barker TS id after shifting logic.                             */
/*                                                                               */
/* Returns      : OK if success, ERROR otherwise                                 */
/* Parameters   : _in_  GROUP_ID_REF       group_id_ref                          */
/*                _out_ srv_group_id*     srv_group_id                           */
/*********************************************************************************/
STATUS
ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(_in_ GROUP_ID_REF  group_id_ref ,
                                                  _out_ ULONG* srv_group_id);

/************************************************************************/
/* Function : ENGAPIDvbSimGetServiceListUpdateStatus                    */
/*                                                                      */
/* Description : Method to get the service list status                  */
/*                                                                      */
/* Parameters  : SERVICE_LIST_UPDATE_INFO srv_list_status               */
/*               ULONG source                                           */
/*                                                                      */
/* Returns     : OK if source is HomeNetwork, otherwise return ERROR    */
/************************************************************************/
STATUS ENGAPIDvbSimGetServiceListUpdateStatus(_out_ SERVICE_LIST_UPDATE_INFO *srv_list_update,
                                                            _in_ ULONG source);

/************************************************************************/
/* Function : ENGAPIDvbSimGetNumberOfServices                           */
/*                                                                      */
/* Description : Method to get the number of services for a             */
/*               given front end type                                   */
/*                                                                      */
/* Parameters  : _in_ FRONTEND_TYPE front_end_type                      */
/*                                                                      */
/* Returns     : USHORT, number of services                             */
/************************************************************************/
USHORT ENGAPIDvbSimGetNumberOfServices(_in_ FRONTEND_TYPE front_end_type);

/************************************************************************/
/* Function : ENGAPIDvbSimGetAlternateServRef                    */
/*                                                                      */
/* Description : Method to get the alternate serce ref              */
/*                                                                      */
/* Parameters  : LOCATOR  serv_loc               */
/*               SERVICE_DELIVERY_TYPE del_type  */
/*               LOCATOR  alternate_serv_loc..........*/
/*                                                                      */
/* Returns     : OK if alternate ref found, otherwise return ERROR    */
STATUS ENGAPIDvbSimGetAlternateServRef(_in_ LOCATOR *serv_loc,
                    _in_ SERVICE_DELIVERY_TYPE del_type, _out_ LOCATOR *alternate_serv_loc);

/********************************************************************** */
/* Function   : ENGAPIDvbSimGetPseudoChannelNumber                      */
/*                                                                      */
/* Description : Function to get pseudo channel number from ser_ref     */
/*                                                                      */
/* Returns  : STATUS                                                    */
/*                                                                      */
/* Parameters :  _in_ LOCATOR *serv_loc                                 */
/*               _out_ SERVICE_CHANNEL_NUM *pseudo_ch                   */
/*                                                                      */
/************************************************************************/
STATUS ENGAPIDvbSimGetPseudoChannelNumber(_in_ LOCATOR *serv_loc,
        _out_ SERVICE_CHANNEL_NUM *pseudo_ch);

/********************************************************************** */
/* Function   : DVBSIM_GetCurrentTableVersion                           */
/*                                                                      */
/* Description:Function to get the NIT/BAT table version.               */
/*                                                                      */
/* Returns  : STATUS                                                    */
/*                                                                      */
/* Parameters:  _in_ TABLE_TYPE tb_type                                 */
/*              _out_ UBYTE *version_number                             */
/*                                                                      */
/************************************************************************/
STATUS DVBSIM_GetCurrentTableVersion(_in_ TABLE_TYPE tbl_type, _out_ UBYTE *version_number);

/********************************************************************** */
/* Function   : DVBSIM_SetPVRModeTimer                                  */
/*                                                                      */
/* Description: Function to start timer                                 */
/*                                                                      */
/* Parameters  : delay                                                  */
/*                                                                      */
/* Returns  : STATUS                                                    */
/*                                                                      */
/************************************************************************/
STATUS DVBSIM_SetPVRModeTimer(ULONG delay);

/********************************************************************** */
/* Function   : DVBSIM_ResetPVRModeTimer                                */
/*                                                                      */
/* Description: Function to clear timer                                  */
/*                                                                      */
/* Returns  : STATUS                                                    */
/*                                                                      */
/************************************************************************/
STATUS DVBSIM_ResetPVRModeTimer(void);

/********************************************************************** */
/* Function   : DVBSIM_EnablePVRModeEntry                               */
/*                                                                      */
/* Description: Function to enter into PVR mode after Manual tune       */
/*                                                                      */
/* Returns  : STATUS                                                    */
/*                                                                      */
/************************************************************************/
XSTATUS DVBSIM_EnablePVRModeEntry(void);

/********************************************************************** */
/* Function   : DVBSIM_HandleSGDCompleted                               */
/*                                                                      */
/* Description: Function to enable the PVR mode after completion of     */
/*              SGD (Service Group Discovery)                           */
/*                                                                      */
/* Returns  : STATUS                                                    */
/*                                                                      */
/************************************************************************/
STATUS DVBSIM_HandleSGDCompleted(void);

/************************************************************************/
/* Function : DVBSIM_GetServiceDeliveryType								*/
/*																		*/
/* Description : Method to get service delivery type based on input		*/
/*				 param delivery tag.									*/
/*																		*/
/* Parameters : _in_ UBYTE delivery_tag 								*/
/*                                                                      */
/* Returns : SERVICE_DELIVERY_TYPE										*/
/************************************************************************/
SERVICE_DELIVERY_TYPE DVBSIM_GetServiceDeliveryType(_in_ UBYTE delivery_tag);

/************************************************************************/
/* Function : DVBSIM_SetSubTableTimeoutNotification						*/
/*                                                                      */
/* Description : Function sets the sub table timeout notification		*/
/*				 status(in global variable f_sub_table_timout_notified) */
/*                                                                      */
/* Parameters  : _in_ BOOLEAN status                                    */
/************************************************************************/
void DVBSIM_SetSubTableTimeoutNotification(_in_ BOOLEAN status);

/************************************************************************/
/* Function : DVBSIM_IsAllBATSucceed									*/
/*                                                                      */
/* Description : Function returns BAT acquisition status. If there is   */
/*				 only one front end then it checks only for the primary */
/*				 BAT acquisition status and if num of front ends are	*/
/*				 more than one (currently two) then it checks for both	*/
/*				 primary and secondary BAT acquisition status and		*/
/*				 returns TRUE if BATs(based on above condition) are		*/
/*				 aquired with status sucess.else FALSE.					*/
/*                                                                      */
/* Returns : BOOLEAN													*/
/************************************************************************/
BOOLEAN DVBSIM_IsAllBATSucceed(void);

/************************************************************************/
/* Function : DVBSIM_GetServiceStatusAtIndex							*/
/*																		*/
/* Description : Method to get the service status of the service		*/
/*				 available at serv_index position in BAT service array. */
/*																		*/
/* Parameters : _in_ USHORT : serv_index 								*/
/*                                                                      */
/* Returns : STATUS OK if successful otherwise else ERROR				*/
/************************************************************************/
UBYTE DVBSIM_GetServiceStatusAtIndex(_in_ USHORT serv_index);

/************************************************************************/
/* Function : DVBSIM_TriggerLastSITableNotification						*/
/*																		*/
/* Description : Trigger last SI Table Event to Application.			*/
/*																		*/
/* Parameters : _in_ ULONG : tableID 								    */
/*                                                                      */
/* Returns : void				                                        */
/************************************************************************/
void DVBSIM_TriggerLastSITableNotification(ULONG tableID);

/************************************************************************/
/* Function : DVBSIM_TriggerLastServiceListNotification					*/
/*																		*/
/* Description : Trigger last ServiceList Event to Application.			*/
/*																		*/
/* Parameters : void												    */
/*                                                                      */
/* Returns : void				                                        */
/************************************************************************/
void DVBSIM_TriggerLastServiceListNotification(void);

/************************************************************************/
/* Function : DVBSIM_HandleBATAndServiceListUpdation					*/
/*																		*/
/* Description : Method to update bat aquried information and also to  	*/
/*				send service list update notification to application	*/
/*																		*/
/* Parameters : _in_ USHORT bouquet_id 									*/
/*				_in_ SERVICE_LIST_STATUS srv_list_status				*/
/*                                                                      */
/* Returns : void														*/
/************************************************************************/
void DVBSIM_HandleBATAndServiceListUpdation(_in_ USHORT bouquet_id,
    _in_ SERVICE_LIST_STATUS srv_list_status);

/************************************************************************/
/* Function : DVBSIM_SetBATFlushInfo									*/
/*																		*/
/* Description : Method to update global variable						*/
/*				 (f_is_bat_info_needs_to_flush - This variable holds	*/
/*				 info that whether BAT service info needs to be flush	*/
/*				 out or not before creating a new  service list.)		*/
/*																		*/
/*																		*/
/* Parameters : _in_ BOOLEAN flush_info										*/
/*																		*/
/* Returns : void														*/
/************************************************************************/
void DVBSIM_SetBATFlushInfo(_in_ BOOLEAN flush_info);

#ifdef EPGE_SGW_SUPPORT_FOR_CMDC
/******************************************************************************
* Function Name : DVBSIM_ProcessSubTableTimeOutOfSACFailure
* Description   : Function to process BAT table acquisition time out because of
* SAC( Secure Authenticated Channel ) failure . Failure indicates registration of secure gateway
* is failed .
*
*
* Parameters    : _in_ USHORT bouquet_id
*
* Returns       : STATUS - OK if success, ERROR otherwise
******************************************************************************/
STATUS DVBSIM_ProcessSubTableTimeOutOfSACFailure( _in_ USHORT bouquet_id );
#endif

/*********************************************************************/
/* Function: DVBSIM_GetServiceRefList                                */
/*                                                                   */
/* Description: Method gets the list of service referenace           */
/*                      :                                            */
/* Parameters: _in_ EPG_SERVICE_LIST_FILTER * epg_serv_filter        */
/*             _out_ SERVICE_REF *srv_ref                            */
/*             _out_ ULONG *num_of_services                          */
/*                                                                   */
/* Returns: STATUS OK : if success else ERROR                        */
/*********************************************************************/
STATUS DVBSIM_GetServiceRefList(_in_ EPG_SERVICE_LIST_FILTER * epg_serv_filter,
    _out_ SERVICE_REF *srv_ref, _in_out_ ULONG *num_of_services);


void DVBSIM_NotifyServiceListUpdateOnONSUpdate(_in_ USHORT status);

/*********************************************************************/
/* Function: ENGAPIDvbSimRegisterPATNotifyCallback                   */
/*                                                                   */
/* Description: Method to register callback for PAT notification     */
/*                                                                   */
/* Parameters: _in_ PAT_NOTIFICATION_CALLBACK clbk                   */
/*                                                                   */
/* Returns: None                                                       */
/*********************************************************************/
void ENGAPIDvbSimRegisterPATNotifyCallback( _in_ PAT_NOTIFICATION_CALLBACK clbk);

/*********************************************************************/
/* Function: DVBSIM_ProcessNewPat                                    */
/*                                                                   */
/* Description: Method to process the notification of new PAT from   */
/*              Core                                                 */
/*                                                                   */
/* Parameters: void* payload                                         */
/*                                                                   */
/* Returns: None                                                     */
/*********************************************************************/
void DVBSIM_ProcessNewPat( void* payload );

/*********************************************************************/
/* Function: IsHomeNetworkService                                   */
/*                                                                   */
/* Description: Method to check if IsHomeNetworkService   */
/*                                                               */
/*                                                                   */
/* Parameters:                                      */
/*                                                                   */
/* Returns: BOOLEAN                                                     */
/*********************************************************************/

BOOLEAN IsHomeNetworkService(SERVICE_REF *service_ref);

#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST

/*******************************************************************************
 *
 * Function Name : ENGAPIDvbSimGetAssociatedDeliveryType
 * Description   : Get delivery type associated with a service reference.
 * This function will be used only for HYBRID services.
 * For ex, for a hybrid service having SAT and IP instances, when a signal loss is notified to APP,
 * APP checks for the delivery type mask, if the service happens to be a hybrid service, then it
 * queries for the delivery type of the current xconnection that is which instance of the hybrid
 * service, based on which NCNA or SCNA pop-up will be shown.
 *
 *  Parameters    : *service_ref : Pointer to the service reference for which the
 *                                 delivery type is required.
 *                  *delivery_type : Pointer to the service delivery type
 *
 ******************************************************************************/

STATUS ENGAPIDvbSimGetAssociatedDeliveryType(SERVICE_REF *service_ref, UBYTE *delivery_type);
#endif

/*********************************************************************/
/* Function: DVBSIM_UpdateSkipChannelRegionBlock                                                     */
/*                                                                                                                        */
/* Description          : Updates Skip Channel Region Block for all                                      */
/*                        services in the Cache as in the Card Personal Area                             */
/*                                                                                                                        */
/* Returns              : STATUS OK if successful otherwise ERROR                                     */
/*                                                                                                                        */
/* Parameters         : region_data_block: input data                                                     */
/*                           is_check_for_updation_required: if TRUE then check if there is any     */
/*                 modification wrto last cached region block and then update if changed          */
/*                   ifFALSE: Directly update the region block cache                                       */
/**********************************************************************/
#ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
STATUS DVBSIM_UpdateSkipChannelRegionBlock(_in_ UBYTE *region_data_block, BOOLEAN is_check_for_updation_required);
#endif

/*********************************************************************/
/* Function: DVBSIM_OWRRCDataChanged                                    */
/*                                                                      */
/* Description          : Notifies EPG with ServiceListUpdate callback  */
/*                                                                      */
/* Returns              : void                                          */
/*                                                                      */
/* Parameters         : void                                            */
/**********************************************************************/
#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
void DVBSIM_OWRRCDataChanged(void);
#endif

/*****************************************************   ****************/
/* Function: DVBSIM_IsDCSSLNBReprogramScanInProgress                    */
/*                                                                      */
/* Description :Returns DCSS LNB reprogramming scan progress status     */
/*                                                                      */
/* Returns : BOOLEAN                                                    */
/*                                                                      */
/* Parameters : void                                                    */
/*********************************************************  *************/
BOOLEAN DVBSIM_IsDCSSLNBReprogramScanInProgress(void);

/*****************************************************   ****************/
/* Function: DVBSIM_TriggerDCSSLNBReprogramScan                         */
/*                                                                      */
/* Description :starts DCSS LNB reprogramming scan progress             */
/*                                                                      */
/* Returns : STATUS                                                     */
/*                                                                      */
/* Parameters : pointer for reprogram type                                                    */
/*********************************************************  *************/
STATUS DVBSIM_TriggerDCSSLNBReprogramScan(DCSS_LNB_REPROGRAM_METHOD method);

/*****************************************************   ****************/
/* Function: DVBSIM_IsDCSSLNBReprogramScanRequired                      */
/*                                                                      */
/* Description :is DCSS LNB reprogramming scan required                 */
/*                                                                      */
/* Returns : BOOLEAN                                                    */
/*                                                                      */
/* Parameters : reprogram type                                                    */
/*********************************************************  *************/
STATUS DVBSIM_IsDCSSLNBReprogramScanRequired(_out_ DCSS_LNB_REPROGRAM_METHOD *method);

/*****************************************************   ****************/
/* Function: DVBSIM_SetDCSSScanStatusCallback                           */
/*                                                                      */
/* Description : DCSS scan status callback registration function        */
/*                                                                      */
/* Returns : void                                                       */
/*                                                                      */
/* Parameters : pointer to DCSSScanStatusCB                             */
/*********************************************************  *************/
void DVBSIM_SetDCSSScanStatusCallback(_in_ DCSSScanStatusCB callback);

/************************************************************************/
/* Function: DVBSIM_GetLocatorByDVBServiceId                            */
/*                                                                      */
/* Description : get service locator based on service id                */
/*                                                                      */
/* Returns : status                                                     */
/*                                                                      */
/* Parameters : in service_id                                           */
/*              out service_locator                                     */
/*********************************************************  *************/
STATUS DVBSIM_GetLocatorByDVBServiceId(_in_ USHORT service_id,
    _out_ LOCATOR *service_locator);

/************************************************************************/
/* Function: DVBSIM_MigrateToReprogrammedDCSSLNBOnSuperLNBSelection     */
/*                                                                      */
/* Description : Method to update dcss lnb info in storage              */
/*                                                                      */
/* Returns : void                                                       */
/*                                                                      */
/* Parameters : void                                                    */
/************************************************************************/
void DVBSIM_MigrateToReprogrammedDCSSLNBOnSuperLNBSelection(void);

#endif /* _DVBSIM_H_ */

