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
*  Task/Module Name    :  Network Search Module                               *
*  File Name           :  NetworkSearch.h                                     *
*  Author              :  Ruchid                                       		  *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Network Search               *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   ruchid  $$Date:   Oct 10 2008 18:30:02  $ 	  *
*                                                                             *
******************************************************************************/
#ifndef _NETWORK_SEARCH_H_
#define _NETWORK_SEARCH_H_

/*identify the search network type*/
typedef  enum
	_NETWORK_SEARCH_TYPE
	{	NETWORK_SEARCH_TYPE_NONE	= 0,
		NETWORK_SEARCH_TYPE_HOME	= 1,
		NETWORK_SEARCH_TYPE_OTHER	= 2
	} NETWORK_SEARCH_TYPE;

typedef enum
    _NETWORK_TYPE
    {
        NETWORK_TYPE_SATELLITE 		= 0,
        NETWORK_TYPE_CABLE 			= 1,
        NETWORK_TYPE_PRESET_CABLE    = 2,
        NETWORK_TYPE_TERRESTRIAL      = 3,
        NETWORK_TYPE_ISDB_TERRESTRIAL = 4,
        NETWORK_TYPE_ATSC_TERRESTRIAL = 5
    }  NETWORK_TYPE;

/*identify the search mode*/
typedef enum _NETWORK_SEARCH_STATE
{
    NETWORK_SEARCH_STATE_NONE                       = 0,
    NETWORK_SEARCH_STATE_START                      = 1,
    NETWORK_SEARCH_STATE_PROGRESS                   = 2,
    NETWORK_SEARCH_STATE_TS_FOUND                   = 3,
    NETWORK_SEARCH_STATE_HOME_TS_FOUND              = 4,
    NETWORK_SEARCH_STATE_HOME_TS_NIT_ACQUIRED       = 5,
    NETWORK_SEARCH_STATE_FOUND_SERVICE_TYPE_OTHER   = 6,
    NETWORK_SEARCH_STATE_FOUND_SERVICE_TYPE_HOME    = 7,
    NETWORK_SEARCH_STATE_STOP                       = 8,
    NETWORK_SEARCH_STATE_PRIMARY_SCAN_SKIPPED       = 9,
    NETWORK_SEARCH_STATE_NIT_ACQUIRED               = 10,
    NETWORK_SEARCH_STATE_TS_NOT_FOUND               = 11,
    NETWORK_SEARCH_STATE_NIT_NOT_ACQUIRED           = 12,
    NETWORK_SEARCH_STATE_BAT_NOT_ACQUIRED           = 13,
    NETWORK_SEARCH_STATE_BAT_ACQUIRED               = 14,
    NETWORK_SEARCH_STATE_BAT_FINISHED               = 15,
    NETWORK_SEARCH_STATE_CHANNEL_SCAN_SUCCESS       = 16,
    NETWORK_SEARCH_STATE_CHANNEL_SCAN_FINISH        = 17
} NETWORK_SEARCH_STATE;

/*identify the search mode*/
typedef enum
	_HOMETS_SEARCH_STATE
	{
		HOMETS_SEARCH_STATE_FOUND						= 1,
		HOMETS_SEARCH_STATE_NOT_FOUND					= 2
	} HOMETS_SEARCH_STATE;


/*identify the search type.single scan is used to search only one network and auto scan search the list of transponder*/
typedef  enum
	_NETWORK_SEARCH_SCAN_TYPE
	{
		NETWORK_SEARCH_SCAN_TYPE_AUTO		= 0,
		NETWORK_SEARCH_SCAN_TYPE_SINGLE		= 1
	} NETWORK_SEARCH_SCAN_TYPE;

/* search mask to identify fta channel/scrambled channel/both needs to be searched or not */
typedef  enum
	_NETWORK_SEARCH_SCAN_MODE
	{
		NETWORK_SEARCH_SCAN_MODE_FTA	= 0x01,
		NETWORK_SEARCH_SCAN_MODE_CAS	= 0x02,
        NETWORK_SEARCH_SCAN_MODE_ALL    = 0x04
	} NETWORK_SEARCH_SCAN_MODE;

/* Network Search Source
   NETWORK_SEARCH_SOURCE_APP - used when application initiates scan by
        giving the complete network information to scan
   NETWORK_SEARCH_SOURCE_NIT - used when application initiates scan by
        just giving network type to scan, this will be an internal scan
        which will scan only the TS present in the NIT Actual table and
        commit will happen once completed
*/
typedef enum _NETWORK_SEARCH_SOURCE
{
    NETWORK_SEARCH_SOURCE_APP,
    NETWORK_SEARCH_SOURCE_NIT

} NETWORK_SEARCH_SOURCE;

typedef enum _NETWORK_SEARCH_TS_SOURCE
{
    TS_SOURCE_HOME_TS = 0,
    TS_SOURCE_DEFAULT_ENTRY,
    TS_SOURCE_STORED_SERVICE,
    TS_SOURCE_PRE_DEFINED,
    TS_SOURCE_APPLICATION,
    TS_SOURCE_NIT,
    TS_SOURCE_MAX,
    TS_SOURCE_INVALID = 0xFFFF
} NETWORK_SEARCH_TS_SOURCE;

typedef struct
    _NETWORK_SEARCH_RESULT
    {
        BOOLEAN  		null_cons_wait;
	 	BOOLEAN 		new_ts_found;
        USHORT          transport_stream_id;
        USHORT          original_network_id;
        USHORT          search_progress_count;
        DELIVERY_DESC   delivery_desc;
    } NETWORK_SEARCH_RESULT;

typedef struct
    _SATELLITE_NETWORK_INFO
    {
        NETWORK_CONFIG  network_config      ;
        LNB_CONFIG      lnb_config          ;
        DISEQC_MODE     diseqc_mode         ;
        USHORT          info_index          ;
		USHORT          num_of_ts           ;
    } SATELLITE_NETWORK_INFO;

typedef struct
	_CABLE_NETWORK_INFO_
	{
		ULONG 	sym_rate[EPGE_MAX_NUM_SYM_RATE]		;
		ULONG 	modulation[EPGE_MAX_NUM_MODULATION]	;
		ULONG	start_freq							;
		ULONG	end_freq							;
		ULONG	step_freq							;
		USHORT  sym_rate_len						;
		USHORT  mod_len								;
		UBYTE	FEC_inner							;
		UBYTE	FEC_outer							;
	}CABLE_NETWORK_INFO;

typedef struct
	_PRESET_CABLE_NETWORK_INFO_
	{
		NETWORK_CONFIG  network_config      ;
	}PRESET_CABLE_NETWORK_INFO;

typedef struct
    _TERRESTRIAL_NETWORK_INFO
    {
        ULONG   start_freq;
        ULONG   end_freq;
        ULONG   step_freq;
        USHORT  trans_mode[EPGE_MAX_NUM_TRANS_MODE];
        USHORT  constellation[EPGE_MAX_NUM_CONSTELLATION];
        USHORT  code_rate_high[EPGE_MAX_NUM_CODE_RATE];
        USHORT  guard_interval[EPGE_MAX_NUM_GUARD_INTERVAL];
        USHORT  bandwidth[EPGE_MAX_NUM_TERRESTRIAL_PARAM];
        USHORT  hierarchy[EPGE_MAX_NUM_TERRESTRIAL_PARAM];
        USHORT  code_rate_low[EPGE_MAX_NUM_TERRESTRIAL_PARAM];
        USHORT  other_freq_flag[EPGE_MAX_NUM_TERRESTRIAL_PARAM];

    } TERRESTRIAL_NETWORK_INFO;

typedef struct
    _ISDB_TERRESTRIAL_NETWORK_INFO
    {
        ULONG   start_freq;
        ULONG   end_freq;
        ULONG   step_freq;
        USHORT  trans_mode[EPGE_MAX_NUM_TRANS_MODE];
        USHORT  guard_interval[EPGE_MAX_NUM_GUARD_INTERVAL];
    } ISDB_TERRESTRIAL_NETWORK_INFO;

typedef struct
    _ATSC_TERRESTRIAL_NETWORK_INFO
    {
        ULONG   start_freq;
        ULONG   end_freq;
        ULONG   step_freq;
        UBYTE   modulation;
    } ATSC_TERRESTRIAL_NETWORK_INFO;

typedef struct
    _NETWORK_INFO
    {
    	NETWORK_TYPE 				network_info_type;
    	union _network
    	{
        	SATELLITE_NETWORK_INFO  satellite_network_info    ;
			CABLE_NETWORK_INFO 		cable_network_info 		  ;
            PRESET_CABLE_NETWORK_INFO   preset_cable_network_info    ;
            TERRESTRIAL_NETWORK_INFO    terrestrial_network_info;
            ISDB_TERRESTRIAL_NETWORK_INFO isdb_terrestrial_network_info;
            ATSC_TERRESTRIAL_NETWORK_INFO atsc_terrestrial_network_info;
    	}network;
    } NETWORK_INFO;

typedef enum
    _TERRESTRIAL_SCAN_PREFERENCE
    {
        DVB_T = 0,    /* Scan only DVB T network */
        DVB_T2,        /* Scan only DVB T2 network */
        DVB_T_T2,    /* Scan DVB T network first */
        DVB_T2_T     /* Scan DVB T2 network first */
    } TERRESTRIAL_SCAN_PREFERENCE;

typedef struct _NETWORK_SEARCH_PARAM
{
    NETWORK_SEARCH_TYPE                search_type;       /*the search network type home /other*/
    NETWORK_SEARCH_SCAN_TYPE      scan_type;           /* auto/single */
    NETWORK_SEARCH_SCAN_MODE    scan_mode;          /*fta/cas*/
    NETWORK_TYPE                             network_info_type;
    NETWORK_SEARCH_SOURCE          search_source;      /* Only for Other Nw Search */
    USHORT                                        ts_sources[TS_SOURCE_MAX];
    DELIVERY_DESC                            *delivery_descriptor_list;
    USHORT                                        start_ts_index;
    USHORT                                        delivery_desc_num;    /*num of the delivery desc which search is started */
    USHORT                                        home_network_index; /*index which needs to be stored as the default entry point index
                                                       upon succesful Home TS Scan on terrestrial n/w*/
    NETWORK_INFO                             network_info;
    TERRESTRIAL_SCAN_PREFERENCE  ter_network_preference;
    UBYTE                                           tag_to_scan;
    UBYTE                                           start_index;
    BOOLEAN                                      on_reboot;
    BOOLEAN                                      is_primary;
    USHORT                                        no_of_ter_deliveries_in_nit;
} NETWORK_SEARCH_PARAM;

#if 0
typedef struct _SCAN_RESULT
{
    BOOLEAN notify_app;
    LOCATOR locator;

} SCAN_RESULT;
#endif

/*identify the source from which entry points need to be pupulated to core for home ts scan */
typedef  enum
	_EP_SOURCE
	{	EP_SOURCE_NVRAM	= 0,
		EP_SOURCE_CLIENT	= 1
	} EP_SOURCE;

typedef void (*NetworkSearchClBk) (ULONG search_status,ULONG search_type,
    LOCATOR *loc, USHORT max_ts, USHORT cur_ts);

/******************************************************************************
Function    :   ENGAPINetworkSearchRegisterSearchHandler

Description :   Registers the netowrk search function callback

Parameters  :  _in_ NetworkSearchClBk clbkFunc -callback function for the search listener

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
*****************************************************************************/

void
    ENGAPINetworkSearchRegisterSearchHandler(_in_ NetworkSearchClBk clbkFunc);

/******************************************************************************
Function    :   ENGAPINetworkSearchStartSearch

Description :   Start the search

Parameters  :  _in_ NETWORK_SEARCH_PARAM network search parametar
			_in_ NETWORK_INFO *network_info -network info
			_in_ UBYTE index	- search index in the client netwrok array
			 _in_ BOOLEAN flush - used to flush the ons service list
Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
*****************************************************************************/

STATUS
    ENGAPINetworkSearchStartSearch(_in_ NETWORK_SEARCH_PARAM *search_param,
    							_in_ NETWORK_INFO *network_info, _in_ UBYTE start_index,_in_ BOOLEAN flush );

/******************************************************************************
Function    :   ENGAPINetworkSearchStopSearch

Description :  Stops the search

Parameters  :
Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
*****************************************************************************/
STATUS
	ENGAPINetworkSearchStopSearch(void);

/******************************************************************************
Function    :   ENGAPINetworkSearchIsHometransponderActive

Description :  to find if the home network is active or not

Parameters  :
Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
*****************************************************************************/
BOOLEAN
	ENGAPINetworkSearchIsHometransponderActive(void);

/******************************************************************************
Function    :   ENGAPINetworkSearch_IsNetworkScanInProgress

Description :  to find if any kind of search is active or not

Parameters  :
Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
*****************************************************************************/
STATUS
    ENGAPINetworkSearchIsNetworkScanInProgress(_out_ BOOLEAN *is_scan_in_progress);

/******************************************************************************
Function    :   ENGAPINetworkSearchIsHomeNetworkFound

Description :  Function to retrieve whether the Home TS
		      has been found after scanning

Parameters  : _out_ BOOLEAN *is_home_network_found
Returns     :   returns OK on success, ERROR on failure.
*****************************************************************************/
STATUS
    ENGAPINetworkSearchIsHomeNetworkFound(_out_ BOOLEAN *is_home_network_found);

/******************************************************************************
Function    :   ENGAPINetworkSearchIsServiceFoundInLastScan

Description :  Function to determine if any service was found during the scan
               performed or not.

Returns     :   returns TRUE if atleast one service(new/duplicate) was found during
                scanning. FALSE if no service was found during scanning.
*****************************************************************************/
BOOLEAN ENGAPINetworkSearchIsServiceFoundInLastScan(void);

/******************************************************************************
Function    :   NetworkSearch_IsSearchStarted

Description : return the the search status
Parameters  :

Parameters  :
Returns     :  BOOLEAN TRUE if search is started/progress , Otherwise False value .
*****************************************************************************/
BOOLEAN
	NetworkSearch_IsSearchStarted(void);

/******************************************************************************
Function    :   NetworkSearch_StartSearch

Description : starts the search
Parameters  : _in_ NETWORK_SEARCH_PARAM - search parameter
		       _in_ NETWORK_INFO *network_info -network info
			_in_ UBYTE index	- search index in the client netwrok array
			_in_ BOOLEAN flush - used to flush the ons service list
			_in_ BOOLEAN on_reboot -to decide if search is done at reboot or not

Parameters  :
Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
*****************************************************************************/
STATUS
	NetworkSearch_StartSearch(_in_ NETWORK_SEARCH_PARAM *search_param , _in_ NETWORK_INFO *network_info,
					_in_ UBYTE start_index,_in_ BOOLEAN flush,_in_ BOOLEAN on_reboot);

/******************************************************************************
Function    :   NetworkSearch_Handler

Description : handles the core event for the search and also notify epg the search status.
Parameters  :
Parameters  :
Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
*****************************************************************************/

STATUS
    NetworkSearch_Handler(_in_ ULONG event, _in_ void *paylod);

/******************************************************************************
Function    : NetworkSearch_HandlePVRStateChange
Description : Inform Network Search module that PVR has been disabled/enabled.
              It can perform Network Scan if pending.
Parameters  : _in_ enabled: PVR mode has been enabled/disabled
Returns     : void
*****************************************************************************/
void NetworkSearch_HandlePVRStateChange(_in_ BOOLEAN enabled);

/******************************************************************************
Function    : NetworkSearch_HandleStreamStop
Description : Restart Search.
Parameters  :
Returns     : void
*******************************************************************************/

void NetworkSearch_HandleStreamStop(void);

#endif  /* _NETWORK_SEARCH_H_*/


