/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup bdl bdl
 * @{
 */
/**
 * 
 * @file   bdl.hpp
 * @author 
 * @date   
 * 
 * @brief  bdl filter 
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/bdl.mdl"> Link to FSM diagram </a> \endhtmlonly
 */

#ifndef BDL_H
#define BDL_H

#ifdef __cplusplus
extern "C" {
#endif
/* project include files */
#include "meta_def.h"
#include "chunk_stat.h"
#include "ms_port_ce_info.h"
#include "ms_utils.hpp" 
#ifdef __cplusplus
}
#endif
 
#include "filter.hpp"
#include "srcpush.hpp"
#include "destpush.hpp"
/*****************************************************************************\
\Definitions
\*****************************************************************************/

#define CNP_SIZE 188

#ifdef __cplusplus
namespace MSCPP{
/* bdl filter object */
class BDL_FILTER: public MS_FILTER, public MS_SRC_PUSH , public MS_DEST_PUSH
{
public:
    /* Ctor*/
    BDL_FILTER(_in_ ITEM  *p_item);
    /* Dtor*/
    virtual ~BDL_FILTER();


    /* MS FILTER inherited methods*/
    virtual void AttachFilter(_in_ ITEM                 *p_item,
                              _in_ ATTACH_FILTER_TYPE    type,
                              _in_ void                 *p_other);
    virtual void DetachFilter(_in_ ITEM                 *p_item,
                              _in_ ATTACH_FILTER_TYPE    type);

    virtual MS_FILTER *GetSource(_in_ ITEM       *p_item);

    virtual MS_FILTER *GetDest(_in_ ITEM         *p_item);

    virtual void Command(_in_ CMD          *p_cmd);

    /*SRCPUSH inherited methods. */
    virtual void AttachDest(_in_ ITEM         *p_item,
			    _in_ MS_DEST_PUSH *p_dest);

    virtual void DetachDest(_in_ ITEM        *p_item);

    virtual MS_FILTER *SrcPushCast2Filter();

    virtual void Command(_in_ MS_DEST_PUSH *p_caller,
			 _in_ const SRC_CMD      *p_command);

    virtual void QueryProp(_in_ MS_DEST_PUSH       *p_caller,
			   _in_out_  SRC_PUSH_QUERY     *p_query);

    virtual void SetThreshold(_in_ MS_DEST_PUSH *p_caller,
			      _in_ XULONG       num_bytes);
    
    virtual void DataWasRead(
	_in_ MS_DEST_PUSH                	*p_caller,
	_in_ MS_STATUS                  	 ms_status,
	_in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info);

    /*DESTPUSH inherited methods */
    virtual void AttachSource(
	_in_ ITEM         *p_item,
	_in_ MSCPP::MS_SRC_PUSH  *p_src);

    virtual void DetachSource(
	_in_ ITEM         *p_item);

    virtual MS_FILTER *DestPushCast2Filter();

    virtual void Command(
	_in_ MS_SRC_PUSH  *p_caller,
	_in_ const DEST_CMD     *p_command);

    virtual void QueryProp(
	_in_ MS_SRC_PUSH       *p_caller,
	_in_ DEST_QUERY        *p_query);

    virtual void ReadNeeded(
	_in_ MS_SRC_PUSH                *p_caller,
	_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);

    virtual void EmptyBuffers(
	_in_ MS_SRC_PUSH   *p_caller);

    virtual void CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller);

    /*class methods. */
    
    static MS_STATUS    Init(void);

    static void         Term(void);

    static MS_STATUS    DeclareMemory(int num_instances);

protected:
    /* bdl fsm states */
    enum BDL_FSM_STATE
    {
	E_BDL_FSM_STATE_INVALID = 0,
	E_BDL_FSM_STATE_NOT_RECORDING,
	E_BDL_FSM_STATE_WAITING_READ_NEEDED_FOR_CNP,
	E_BDL_FSM_STATE_WAITING_FILE_READY,
	E_BDL_FSM_STATE_WAITING_CHUNK_STAT_OPEN,
	E_BDL_FSM_STATE_WAITING_REMUX_RESET,
	E_BDL_FSM_STATE_WAITING_READ_NEEDED,
	E_BDL_FSM_STATE_WAITING_DISK_DEST_WRITE,
	E_BDL_FSM_STATE_WAITING_DISK_DEST_WRITE_PENDING_CNP,
	E_BDL_FSM_STATE_WAITING_EOC_DISK_DEST_WRITE,
	E_BDL_FSM_STATE_WAITING_FILE_CLOSED,
	E_BDL_FSM_STATE_WAITING_CHUNK_STAT_CLOSED,
	E_BDL_FSM_STATE_ERROR,
	E_BDL_FSM_STATE_LAST
    } ;

    /* parsed CNP data */
    struct CNP
    {
	XI64    packet_number;
	XUSHORT chunk_id;
	XUCHAR  version_number; /* cureently unused in MS */
	XULONG  content_id;
	XULONG  session_id; 	/* cureently unused in MS */
	XULONG  chunk_size; 	/* in bytes. not including CNP size */
	XI64    chunk_offset; 	/* cnp offset in bytes */
	XUSHORT total_num_chunks;
	XULONG  crc32;
    } ;

    struct BDL_DESTINATION
    {
	XULONG 	content_id;
	char    file_name[MS_MAX_FILE_NAME];
    } ;
    

    ITEM                *m_p_item;
    MS_SRC_PUSH         *m_p_attached_src;
    MS_DEST_PUSH        *m_p_attached_dest;


    CNP                  m_prev_cnp;	/* previous parsed CNP packet */
    CNP					 m_cur_cnp;	/* current parsed CNP packet */
    XI64                 m_cur_cnp_packet_num;	/* current CNP packet number,as received from RASP */
    BDL_DESTINATION     *m_p_destinations;	/* list of cid to be recorded + path to record file */
    BDL_FSM_STATE        m_fsm_state;
    XI64				 m_last_packet_arrived;	/* last packet number arrived from the remux */
    unsigned char		 m_last_packet_payload[CNP_SIZE];	/* last packet payload arrived from the remux */
    XULONG				 m_cur_content_id;  /* curently recording content id,
					                           only one CE will be broadcast at a time*/
    XBOOL				 m_was_destinations_updated; /* indicate whether there were any updates 
							                            to cid list, since the last time we check */	      
    XUSHORT				 m_cur_dest_index;	/* currently recording cid index in destinations list */
    CHUNKSTAT_HANDLE	 m_chunk_stat_handle;	/* handle to chunkStat */
    MS_PORT_CE_INFO_HANDLE	 m_ms_port_ce_info_handle;	/* handle to MS_PORT, that enalbe to report CE status */
    XULONG				 m_bytes_written_for_cur_chunk;	/* bytes written on the disk for currently recording chunk */
    XBOOL				 m_close_recording_files;	/* is there was request to close recording files */
    char                 m_record_directory[MS_MAX_FILE_NAME];	/* recording directory of current recording */
    XBOOL				 m_is_closing_bdl_files_job;	/* set to true only if CLOSE_BDL_FILES_JOB has been called */
    XBOOL				 m_is_closing_ms_port_bdl_con;	/* set to true only if MS_PORT_CE_INFO_CloseSession has been called */
    XULONG				 m_hit_me_reg_handle;
    XBOOL				 m_is_remux_reset_called;	/* set to true before calling to remux reset */  
    XBOOL				 m_is_doing_resume_job;	/* set to true only if MS_JOB_ID_RESUME_BDL has been called */
    XBOOL				 m_is_stream_file_open;	/* set to true when stream recording file is open */
    CNPMON_HANDLE		 m_cnp_handle; /* cnpmon handle for this connection */


private:
/* Bdl fsm event */
    enum FSM_EVENT_TAG
    {
	E_FSM_EVENT_INVALID,
	E_FSM_EVENT_CNP_ARRIVED,
	E_FSM_EVENT_READ_NEEDED,
	E_FSM_EVENT_FILE_READY, /* file opened/closed */
	E_FSM_EVENT_CHUNK_STAT_OPEN, 
	E_FSM_EVENT_CHUNK_STAT_CLOSE,
	E_FSM_EVENT_DATA_WAS_READ,
	E_FSM_EVENT_REMUX_RESET,
	E_FSM_EVENT_CLOSE_RECORDING_FILES, 
	E_FSM_EVENT_LAST
    } ;

/* FSM event */
    struct FSM_EVENT
    {
	FSM_EVENT_TAG       tag;
	MS_STATUS     ms_status;
	union
	{
	    const DEST_PUSH_READ_NEEDED_INFO     *p_read_needed_info;
	    const SRC_PUSH_DATA_WAS_READ_INFO    *p_data_was_read_info;
	} data;
    } ;   

    struct MS_PORT_CE_INFO_SESSION_NFY_INFO
    {
	MS_PORT_CE_INFO_HANDLE    	handle;
	XBOOL              	        is_opened;
	MS_PORT_CE_INFO_STATUS    	status;
    } ;
    
    struct CE_UPDATE_INFO 
    {
	MS_PORT_CE_INFO_UPDATE_CE	update_operation;
	XULONG			cid;
	XI64			file_size;
	char			*p_file_name;	
    } ;

    static XLONG MaxCEsPerTE;

/* Bdl FSM functions */
    void SetFsmState(_in_ BDL_FSM_STATE  new_state);
    
    void Fsm(_in_ FSM_EVENT *event);
    
    void FsmNotRecordingState(_in_ FSM_EVENT    *p_event);
    
    void FsmWaitReadNeededForCnpState(_in_ FSM_EVENT    *p_event);
    
    void FsmWaitFileReadyState(_in_ FSM_EVENT *p_event);
    
    void FsmWaitChunkStatOpenState(_in_ FSM_EVENT *p_event);

    void FsmWaitReadNeededState(_in_ FSM_EVENT 	*p_event);

    void FsmWaitDiskDestWriteState(_in_ FSM_EVENT *p_event);

    void FsmWaitDiskDestWritePendingCnpState(_in_ FSM_EVENT *p_event);

    void FsmWaitRemuxResetState(_in_ FSM_EVENT *p_event);

    void FsmWaitEocDiskDestWriteState(_in_ FSM_EVENT *p_event);

    void FsmWaitFileClosedState(_in_ FSM_EVENT *p_event);
    
    void FsmWaitChunkStatClosedState(_in_ FSM_EVENT *p_event);

    void FsmErrorState(_in_ FSM_EVENT *p_event);


/* Job handlers */
    static void HandleRegisterForCeInformation(
	uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data);

	static void HandleOpenBdlFilesIfResumingJob(
	uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data);

    
    static void HandleOpenCNPMonitorJob(
	uint32_t        job_id, 
	JOB_OPERATION   operation,
	void           *p_user_data);
    
    void CloseBdlFilesJob();
    
    void DoOpenCNPMonitorJob();
    
    void UndoOpenCNPMonitorJob();

    void DoOpenBdlFilesIfResumingJob();

	void UndoOpenBdlFilesIfResumingJob();

	void DoRegisterForCeInformationJob();

	void UndoRegisterForCeInformationJob();

    
/* callback functions */
    static void OpenCNPMonitorCB(_in_ void *                   p_user_data,
				 _in_ const MDI_SERVER_INFO    *p_info);
    
    static void StopCNPMonitorCB(_in_ void *                   p_user_data,
				 _in_ const MDI_SERVER_INFO    *p_info);
    
    static void CNPMonStartNfy(_in_ CNPMON_HANDLE context_handle, _in_ XCONNECTION xcon);
    
    static void CNPMonArrivedNfy(_in_ XCONNECTION xcon, XI64 packet_num);
    
    static void MsPortBdlSessionNfyFunc (MS_PORT_CE_INFO_HANDLE    handle,
					 XBOOL              is_opened,
					 void*              p_user_data,
					 MS_PORT_CE_INFO_STATUS   status);
    
    static void HandleMsPortBdlSessionNtfy(EVENTMGR_NFY_DATA nfy_data);
    
    static void HandleCeUpdate(EVENTMGR_NFY_DATA nfy_data);
    
    static void CeUpdateFunc(MS_PORT_CE_INFO_HANDLE     handle,
			     XULONG              cid,
			     void*               p_user_data,
			     MS_PORT_CE_INFO_UPDATE_CE  update_operation,
			     XI64                *p_file_size,
			     XUCHAR              *p_file_name);
    
    static MS_STATUS ParseCNP(_in_ XUCHAR * packet, _out_ CNP * cnp);
    
    static  void ChunkStatOpenCbFunction(
    _in_   void *		   user_data,
    _in_   const MDI_SERVER_INFO   *p_info);
    
    static void ChunkStatCloseCbFunction(
	_in_   void *		   user_data,
	_in_   const MDI_SERVER_INFO   *p_info);
    
    static void sendHitMe(_in_ EVENTMGR_NFY_DATA data);    

/* other private functions */
    void StoreLastPacket(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);
    
    void HandleCNP(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info);
    
    XBOOL IsInterestedCID(_in_ XULONG content_id,
			  _out_ XUSHORT *p_dest_index);
    
    void SendDummyDataWasRead(
	_in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info,
	_in_ XBOOL processing_done);

    void SendAlignedDataWasRead(
	_in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info);


    void SendReadNeeded(
	_in_ const DEST_PUSH_READ_NEEDED_INFO *p_read_needed_info);

    MS_STATUS setExpectedChunkSize();

    XI64 GetChunkOffset(_in_ XI64 cnp_offset);
    
    void SendSeekCommand(_in_ XI64 write_offset);

    void ReportErrorAndGoToErrorState(_in_ MS_STATUS        error_stat);

    XBOOL IsNextChunkWanted();
	XBOOL IsCnpPacketAligned();

	void lookForCnp(_in_ const DEST_PUSH_READ_NEEDED_INFO     *p_read_needed_info);
    
    void CloseRecordingFiles();

    void OpenChunkStat();

    MS_STATUS RemoveContentId(_in_ XULONG content_id);

    MS_STATUS AddContentId(_in_ XULONG content_id,
			   _in_ char * p_file_name);

/* Printing functions */
/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    static const char *BdlFsmEventToString(_in_ FSM_EVENT_TAG fsm_event_tag);

    static const char *BdlFsmStateToString(_in_ BDL_FSM_STATE bdl_fsm_state);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
    
};      /*end of class */

};       /* namespace */

/** @} end addtogroup bdl_filter
 */
#endif /* else __cplusplus*/
#endif /* BDL_H */
