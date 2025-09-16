/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: DRM license MGR filter header file
  \Description: 

  ===========================================================================
  file:    $Workfile: drm_license_mgr.hpp $    $Revision: 1 $
  last change:    $Author: eturjema $    $Date: 02/14/12 11:00a $    $Modtime: 02/14/12 11:00a $

\*****************************************************************************/
#ifndef DRM_LICENSE_MGR_FILTER_HPP
#define DRM_LICENSE_MGR_FILTER_HPP


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */

#include "mdi_server.h"
#ifdef __cplusplus
}
#endif /* __cplusplus */

/* project include files */
#include "filter.hpp"
#include "srcpull.hpp"
#include "destpull.hpp"
#include "item.hpp"

/* DRM license mgr filter object */
#ifdef __cplusplus

namespace MSCPP
{

class DRM_LICENSE_MGR_FILTER : public MS_FILTER, public MS_SRC_PULL, public MS_DEST_PULL
{
public:
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_FILTER >>>>>>>>>>>>>>>>>*/
    virtual void AttachFilter(_in_ ITEM                 *p_item,
			      _in_ ATTACH_FILTER_TYPE   type,
			      _in_ void                 *p_other);
    virtual void DetachFilter(_in_ ITEM                 *p_item,
			      _in_ ATTACH_FILTER_TYPE   type);
    virtual MS_FILTER *GetSource(_in_ ITEM       *p_item);
    virtual MS_FILTER *GetDest(_in_ ITEM         *p_item);
    virtual void Command(_in_ CMD          *p_cmd);
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PULL >>>>>>>>>>>>>>>>>*/
    virtual void AttachDest(_in_ ITEM         *p_item,
                                            _in_ MS_DEST_PULL *p_dest);

    virtual void DetachDest(_in_ ITEM        *p_item);

    virtual void Command(_in_ MS_DEST_PULL   *p_caller,
                                         _in_ const SRC_CMD        *p_command);

    virtual void QueryProp(
        _in_     MS_DEST_PULL       *p_caller,
        _in_out_ SRC_PULL_QUERY     *p_query);

    virtual void Read(_in_ MS_DEST_PULL             *p_caller,
		      _in_ const SRC_PULL_READ_INFO *p_info);

    virtual void CancelRead(
        _in_ MS_DEST_PULL *p_caller);

    virtual MS_FILTER *SrcPullCast2Filter();
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PULL >>>>>>>>>>>>>>>>>*/
    virtual void AttachSource(
        _in_ ITEM           *p_item,
        _in_ MS_SRC_PULL    *p_src);

    virtual void DetachSource(
        _in_ ITEM           *p_item);

    virtual void Command(
        _in_ MS_SRC_PULL    *p_caller,
        _in_ const DEST_CMD *p_command);

    virtual void ReadDone (
        _in_ MS_SRC_PULL                    *p_caller,
        _in_ MS_STATUS                       ms_status,
        _in_ const DEST_PULL_READ_DONE_INFO *p_info);

    virtual void QueryProp(   _in_ MS_SRC_PULL              *p_caller,
                                       _in_out_   DEST_QUERY        *p_query);

    virtual MS_FILTER *DestPullCast2Filter(); 
    /*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
    static MS_STATUS Init(void);
    static void Term(void);
    static MS_STATUS DeclareMemory(int num_instances);

    void SetPassThroughMode();
    
    DRM_LICENSE_MGR_FILTER(_in_ ITEM          *p_item);
    virtual ~DRM_LICENSE_MGR_FILTER();
    
protected:

    /* READ/READ_DONE state machine states */
    enum FSM_RRD_STATE
    {
 	E_FSM_RRD_STATE_INVALID = 0,
	E_FSM_RRD_STATE_UNCONFIGURED,
	E_FSM_RRD_STATE_WAITING_READ,
	E_FSM_RRD_STATE_WAITING_RANGE,
	E_FSM_RRD_STATE_WAITING_READ_DONE,
	E_FSM_RRD_STATE_PASS_THROUGH,
	E_FSM_RRD_STATE_LAST
    };
    
    /* FSM_READ_READ_DONE_EVENT_TYPE */
    enum FSM_RRD_EVENT_TYPE
    {
	E_FSM_RRD_EVENT_INVALID = 0,
	E_FSM_RRD_EVENT_MDI_HANDLER_OPENED,
	E_FSM_RRD_EVENT_MDI_HANDLER_CLOSED,
	E_FSM_RRD_EVENT_READ,
	E_FSM_RRD_EVENT_READ_DONE,
	E_FSM_RRD_EVENT_CANCEL_READ,
	E_FSM_RRD_EVENT_QUERY_DONE,
	E_FSM_RRD_EVENT_SET_PASS_THROUGH_MODE,
	E_FSM_RRD_EVENT_LAST
    };

    /* LICENSE QUERY state machine functions */
    enum FSM_LQ_STATE
    {
	E_FSM_LQ_STATE_INVALID = 0,
	E_FSM_LQ_STATE_IDLE,
	E_FSM_LQ_STATE_WAITING_QUERY,
	E_FSM_LQ_STATE_WAITING_QUERY_NEED_UPDATE,
	E_FSM_LQ_STATE_UNREGISTERING,
	E_FSM_LQ_STATE_UNREGISTERING_WAITING_QUERY,
        E_FSM_LQ_STATE_LAST
    };

    /* FSM_LICENSE_QUERY_EVENT_TYPE */
    enum FSM_LQ_EVENT_TYPE
    {
	E_FSM_LQ_EVENT_INVALID = 0,
	E_FSM_LQ_EVENT_QUERY_DONE,
	E_FSM_LQ_EVENT_UPDATE_ARRAY,
	E_FSM_LQ_EVENT_MDI_INDEXER_NEW_SUBLICENSE,
	E_FSM_LQ_EVENT_SET_POS_OR_INVERT_SPEED,
	E_FSM_LQ_EVENT_READ_DONE,
	E_FSM_LQ_EVENT_NEED_RANGE,
	E_FSM_LQ_EVENT_UNREGISTER,
	E_FSM_LQ_EVENT_UNREGISTER_DONE,
        E_FSM_LQ_EVENT_LAST
    };

    enum E_LICENSE_STATE
    {
	E_LICENSE_INVALID = 0, /*!< @brief at the beginning and after releasing  - MUST by 0 */  
	E_LICENSE_VALID ,      /*!< @brief valid license                        */
	E_LICENSE_REQUESTED,   /*!< @brief invalid license in query state       */
	E_LICENSE_LAST
    };
    
    
    struct READ_DATA
    {
	const SRC_PULL_READ_INFO  *p_read_info;
    };

    struct READ_DONE_DATA
    {
        MS_STATUS                            ms_status;
        DEST_PULL_READ_DONE_INFO      *p_read_done_info;
    };

    struct FSM_RRD_EVENT
    {
	FSM_RRD_EVENT_TYPE type;
	union {
	    READ_DATA 			read_data;
	    READ_DONE_DATA 		read_done_data;
	}data;
    } ;

    struct FSM_LQ_EVENT
    {
        FSM_LQ_EVENT_TYPE type;
        union {
            READ_DONE_DATA           read_done_data;
        }data;
    } ;

    /* holds the license and license status */
    struct LICENSE_MGR_DATA
    {
	E_LICENSE_STATE license_state;
	uint32_t        data_length;	/*!< @brief The length of the data(sublicense) in bytes */
        XI64            first_packet;	/*!< @brief first packet that this sublicense is valid */
	XI64            last_packet;	/*!< @brief last packet that this sublicense is valid */
	uint8_t         sublicense_buffer[DRM_CLIENT_SUBLICENSE_INDEX_LEN];	/*!< @brief the sublicense buffer */
    };

    /* READ/READ_DONE state machine functions */
    void Fsm_RRD(_in_ FSM_RRD_EVENT *p_event);
    void SetFsmState_RRD(_in_ FSM_RRD_STATE state);
    /* LICENSE QUERY state machine functions */
    void Fsm_LQ(_in_ FSM_LQ_EVENT *p_event);
    void SetFsmState_LQ(_in_ FSM_LQ_STATE state);

    /* READ/READ_DONE state machine handlers */
    void HandleReadEvent(_in_ const SRC_PULL_READ_INFO  *p_read_info);
    void HandleRRDReadDoneEvent(_in_ READ_DONE_DATA *p_read_done_data);
    void HandleCancelReadEvent();
    void HandleRRDQueryDoneEvent();
    void HandleSetPassThroughModeEvent();
    void HandleMDIHandlerOpened();
    void HandleMDIHandlerClosed();

    /* LICENSE QUERY state machine handlers */
    void HandleLQQueryDoneEvent();
    void HandleUpdateArrayEvent();
    void HandleMDIIndexerNewSublicenseEvent();
    void HandleSetPosOrInvertSpeedEvent();
    void HandleLQReadDoneEvent(_in_ READ_DONE_DATA *p_read_done_data);
    void HandleUnregisterEvent();
    void HandleUnregisterDoneEvent();
    void HandleNeedRangeEvent();
    
    void HandleSetPositionCommand(_in_ const SRC_CMD       *p_command);
    void HandleSetSpeedCommand(_in_ XLONG new_speed);

    
    void HandleOpenDrmLicenseIndexJob(
	_in_ uint32_t        job_id,
	_in_ JOB_OPERATION   operation);

    void HandleGetDRMLicensePacketSizeJob(
	_in_ uint32_t        job_id,
	_in_ JOB_OPERATION   operation);

    void HandleRegisterDRMLicenseListenerJob(
	_in_ uint32_t        job_id,
	_in_ JOB_OPERATION   operation);

    void HandleMdiGetNextAndPrevDRMIndex(     
        _in_ const MDI_SERVER_INFO  *p_info);

    void HandleMdiGetNextAssignmentsCallback(     
        _in_ const MDI_SERVER_INFO  *p_info);
    
    void HandleConfigureForTransferJob(
	_in_ uint32_t        job_id,
	_in_ JOB_OPERATION   operation);

    /* static function */
    static void HandleOpenDrmLicenseIndexJob(
	_in_ uint32_t        job_id,
	_in_ JOB_OPERATION   operation,
	_in_ void           *p_user_data);

    static void HandleGetDRMLicensePacketSizeJob(
        _in_ uint32_t        job_id,
        _in_ JOB_OPERATION   operation,
        _in_ void           *p_user_data);
    
    static void HandleRegisterDRMLicenseListenerJob(
        _in_ uint32_t        job_id,
        _in_ JOB_OPERATION   operation,
        _in_ void           *p_user_data);

    static void HandleConfigureForTransferJob(
        _in_ uint32_t        job_id,
        _in_ JOB_OPERATION   operation,
        _in_ void           *p_user_data);

    static void MdiOpenDRMIndexCallback(
	_in_ void *                 user_data,
	_in_ const MDI_SERVER_INFO  *p_info);

    static void MdiCloseDRMIndexCallback(
	_in_ void *                 user_data,
	_in_ const MDI_SERVER_INFO  *p_info);
    
    static void MdiGetNextAndPrevDRMIndexCallback(
	_in_ void *                 user_data,
	_in_ const MDI_SERVER_INFO  *p_info);

    static void MdiGetNextAssignmentsCallback(
	_in_ void *                 user_data,
	_in_ const MDI_SERVER_INFO  *p_info);

    static void MdiRegisterDRMLicenseListenerCallback(
	_in_ void *                 user_data,
	_in_ const MDI_SERVER_INFO  *p_info);

    static void MdiUnRegisterDRMLicenseListenerCallback(
	_in_ void *                 user_data,
	_in_ const MDI_SERVER_INFO  *p_info);
	
    static void MdiDRMLicenseListener(
	MSM_INDEXER_HANDLE             index_handle,
	MSM_INDEXER_ASSIGNMENT         assignment,
	MSM_INDEXER_USER_COOKIE        cookie);
    
    static void MdiDRMLicenseListener_EVENT_MGR(
	_in_ EVENTMGR_NFY_DATA nfy_data);
    

    /*****************************************************************************\
      \Internal private functions prototypes
    \*****************************************************************************/
    
    /** 
     * @brief this functionwill return true if we have a valid license for the given read range.
     *        This function will also trimm the read request size (if needed) to the end of the sublicense range.
     * 
     * @param p_read_info      the given read info
     * @param p_out_read_info  the output read info after the trimm.
     * 
     * @return bool
     * 
     * @temporal synchronous, immediate 
     */
    bool IsRangeInArrayTrimmIfNeeded(_in_ const SRC_PULL_READ_INFO  *p_read_info,
				     _out_ SRC_PULL_READ_INFO  *p_out_read_info);

    /** 
     * @brief this function will inspect the read done data and if a new sublicense is starting in the same packet 
     *        that the read done is starting then it will update the DCH with the new sublicense
     * 
     * @param p_read_done_info the given read done info
     * 
     * @temporal synchronous, immediate
     */
    void UpdateDCHIfNeeded(_in_ DEST_PULL_READ_DONE_INFO      *p_read_done_info);    
    
    /** 
     * @brief this function will go over the array valid cells and will update their validity
     *        based on the current position and speed direction.
     * 
     * @temporal synchronous, immediate
     */
    void UpdateArrayValidity();

    /** 
     * @brief will memset m_license_mgr_data to 0.
     *        set all the needed indexes and flags to initial state.
     * 
     * 
     * @temporal synchronous, immediate 
     */
    void ZeroTheLicenseArray();

    /** 
     * @brief will return true if the m_license_mgr_data has at least
     *        NUM_LICENSES_BEFORE_CURR_POS valid cells before current position cell and
     *        at least MIN_LICENSES_AFTER_CURR_POS valid cells after current position cell.
     * 
     * @return bool
     * 
     * @temporal synchronous, immediate     
     */
    bool HasEnoughRanges();

    /** 
     * @brief this function will call mdi_server to query the neede sublicenses, 
     *        next and prev to current position.     
     * 
     * 
     * @temporal synchronous, immediate 
     */
    void QueryLicense();

    /** 
     * @brief this function will add the given value to m_curr_offset64, and will mark 
     *        m_is_new_sublicense if needed
     * 
     * @param num_bytes the given value to add to m_curr_offset64
     * 
     * @temporal synchronous, immediate
     */
    void AddToCurrPos(_in_ XULONG num_bytes);

    /** 
     * @brief this function will set the array direction from the speed direction
     * 
     * 
     * @temporal synchronous, immediate
     */
    void SetArrayDirection();

    /** 
     * @brief this function will go over all the array in the right direction and will set the 
     *        last_packet var to the correct value.
     * 
     * 
     * @temporal synchronous, immediate 
     */
    void SetLastPackets();

    /** 
     * @brief this function will go over all valid array cells and will check if the given packet num is in this cell range.
     * 
     * @param p_packet64 the given packet num
     * 
     * @return the cell index or INVALID_INDEX if no cell found.
     * 
     * @temporal synchronous, immediate
     */
    int GetCellForPacket(_in_ XI64 *p_packet64);


    /** 
     * @brief this function will wrap around the given index to the cyclic array size LICENSE_MGR_DATA_ARRAY_SIZE
     * 
     * @param index the given index
     * 
     * @return the given index % LICENSE_MGR_DATA_ARRAY_SIZE
     * 
     * @temporal synchronous, immediate
     */
    uint8_t GetIndexInRange(uint8_t index);

    /** 
     * @brief will do the actual call to mdi_server to unregister the MDI license listener
     * 
     * 
     * @temporal synchronous, immediate
     */
    void DoUnregisterDRMListener();


    void printCurrentStatus();

    bool IsReadInOneRange(XULONG num_read_bytes);

    void getCurrOffsetInPackets(XI64 *out_packet);

    /* ToString functions */
    /* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    const char* DrmRRDStateToString(_in_ FSM_RRD_STATE state);
    const char* DrmRRDEventToString(_in_ FSM_RRD_EVENT_TYPE type);
    const char* DrmLQStateToString(_in_ FSM_LQ_STATE state);
    const char* DrmLQEventToString(_in_ FSM_LQ_EVENT_TYPE type);
    const char* LicenseStateToString(_in_ E_LICENSE_STATE type);
    
    /* This function uses a static buffer for the reply. */
    /* Therefor this function cannot be called more then 1 time in the same */
    /* XDEBUG call. */
    const char* SublicenseToString(uint8_t *sublicense_buffer,uint32_t        data_length);
    
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

/* Object Defines */
#define DRM_L_MGR_INVALID_INDEX 			-1

#define DRM_L_MGR_SPEED_DIRECTION_FORWARD 	1
#define DRM_L_MGR_SPEED_DIRECTION_BACKWARD 	-1
#define DRM_L_MGR_SPEED_DIRECTION_PAUSE 		0

#define NUM_LICENSES_BEFORE_CURR_POS 	2
#define MIN_LICENSES_AFTER_CURR_POS  	2	

#define LICENSE_MGR_DATA_ARRAY_SIZE 	32
/* the MDI index name lies in the systemcommon configuration file */
#define DRM_SYSTEMCOMMON_CONFIG_FILE               "systemcommon.cfg"
#define SYSTEMCOMMON_CONFIG_FILE_DRM_INDEX_SECTION "MSM_LICENSE_ID"
#define SYSTEMCOMMON_CONFIG_FILE_DRM_INDEX_NAME    "msm_license_id"


    /* Pointers to item, source and destination */
    ITEM                        *m_p_item;
    MS_SRC_PULL                 *m_p_attached_src;
    MS_DEST_PULL                *m_p_attached_dest;

    FSM_RRD_STATE           	 m_RRD_state;
    FSM_LQ_STATE                 m_LQ_state;
    SRC_PULL_READ_INFO 	         m_cached_read;
    DEST_PULL_READ_DONE_INFO     m_cached_read_done;
    
    /* will be passed to MSM indexer to query sublicenses */
    MSM_INDEXER_ASSIGNMENT       m_assignment_array_after[LICENSE_MGR_DATA_ARRAY_SIZE - 
							  NUM_LICENSES_BEFORE_CURR_POS];
    /* will be passed to MSM indexer to query sublicenses before current pos*/
    MSM_INDEXER_ASSIGNMENT       m_assignment_array_before[NUM_LICENSES_BEFORE_CURR_POS];
    
    /* will hold the sublicense buffer, info and state */
    LICENSE_MGR_DATA             m_license_mgr_data[LICENSE_MGR_DATA_ARRAY_SIZE];

  /* should be under ifdef /malloc only for the sake of not increasing memory consumption (size of the array is 40 bytes * 32..... */
/* #ifdef ENABLE_TRANSFER_TO_NET */
    MDI_SERVER_DATA_ASSIGNMENT   m_transfer_assignments[LICENSE_MGR_DATA_ARRAY_SIZE];
  
    /* The number of assignments returned from MDI in a query  */
    XULONG                       m_num_returned_transfer_assignments;
    
    /* Start pointer to the array which was queried from MDI in one call */
	/* searchforthis check if this is needed to be a class variable.... This can as well be a local to querylicense. */
    MDI_SERVER_DATA_ASSIGNMENT*  m_p_transfer_assignment;
/* #endif  */


    /* cyclic array pinters */
    uint8_t m_data_curr_idx;
    uint8_t m_data_start_idx;
    uint8_t m_data_end_idx;
    
    XI64                    m_curr_offset64;
    int                     m_speed_direction;
    int                     m_array_direction;

    XLONG m_packet_size;
    XI64  m_packet_size64;

    XULONG      m_source_quantum_size;

    /* this flag marks new current sublicense(i.e need to update DCH) */
    bool        m_is_new_sublicense;
    /* this flag indicates if we read all the available sublicenses from MDI indexer */
    bool        m_already_read_all_sublicenses;

    /* this flag indicates if we're in transfer of transcoded content */
    bool        m_is_transferring_transcoded_content;

    /* indexer info */
    MDI_INDEXER_HANDLE  m_mdi_index_handle;
    static uint8_t 	s_index_name[MDI_SERVER_INDEXER_MAX_NAME_SIZE];
    static size_t  	s_index_name_length;

   


private:

};
};
#endif /* __cplusplus */
#endif /* DRM_LICENSE_MGR_FILTER_HPP */
