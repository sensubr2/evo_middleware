/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Disk destination filter header file

  ===========================================================================
  VSS file:    $Workfile: diskdest.h $    $Revision:
  VSS last change:    $Author: Ymirsky $     $Date:     $Modtime:

\*****************************************************************************/

#ifndef DISKDEST_H
#define DISKDEST_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

/* system include files */

/* project include files */
#include "fs_server.h"
#include "graphs.h"
#include "ms_utils.hpp"
#ifdef __cplusplus
}
#endif
#include "item.hpp"
#ifdef __cplusplus
extern "C" {
#endif
#include "xtvtypes.h"
#ifdef ENABLE_PVR /* diskdest can work w/o PVR. In this case MDI not needed */
#include "mdi_server.h"
#endif /* ENABLE_PVR */

#ifdef __cplusplus
}
#endif

#include "filter.hpp"
#include "destpush.hpp"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* diskdest FSM states */
typedef enum _DISKDEST_FSM_STATE
{
/*     DiskDestStateStrings, 0,  */
    E_DISKDEST_FSM_STATE_INVALID = 0,
    E_DISKDEST_FSM_STATE_NOT_RUNNING,
    E_DISKDEST_FSM_STATE_WAITING_FILE_READY,
    E_DISKDEST_FSM_STATE_WAITING_FIRST_READ_NEEDED,
    E_DISKDEST_FSM_STATE_WAITING_READ_NEEDED,
    E_DISKDEST_FSM_STATE_WAITING_DISK_WRITE_COMPLETE,
    E_DISKDEST_FSM_STATE_WAITING_FILE_READY_2SET_INFO_JOB,
    E_DISKDEST_FSM_STATE_LAST
} DISKDEST_FSM_STATE;

/**
 * @brief Dummy declaration of class for C callers
 */
/* void typedefed to DISKDEST_FILTER in ms_types.h */

/* diskdest object */
namespace MSCPP
{
class DISKDEST_FILTER : public MS_FILTER, MS_DEST_PUSH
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

    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PUSH >>>>>>>>>>>>>>>>>*/
    virtual void AttachSource(
        _in_ ITEM         *p_item,
        _in_ MS_SRC_PUSH  *p_src);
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

    /*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
    static MS_STATUS Init(void);
    static void Term(void);
    static MS_STATUS DeclareMemory(int num_instances);
    DISKDEST_FILTER(_in_ ITEM               *p_item);
    ~DISKDEST_FILTER();

#ifdef ENABLE_PVR /* MDI Server only if PVR enabled */
    void SavePrivateData(_in_ XULONG           size,
                         _in_ const void       *p_data);
#endif /* ENABLE_PVR */

    /*<<<<<<<<<<<<<<<<<<<<<<<< private members: >>>>>>>>>>>>>>>>>*/
protected:
    MS_SRC_PUSH            *m_p_attached_src;
    ITEM                   *m_p_item;
    DISKDEST_FSM_STATE     m_fsm_state;

    FSSERVER_FILE_INFO     m_fs_info;

    unsigned int           m_packet_size;

    /* file system DMA memory alignment requirement */
    unsigned int           m_disk_required_alignment;

    /*
       file system can write multiples
       of write_quantum_size (due to required alignment on memory address)
    */
    unsigned int           m_write_quantum_size;

    /* opened disk sector size in bytes.
       seeks are possible to sector starts only, and file size
       should be kept whole sectors too  */
    XULONG                 m_disk_sector_size;

    /* opened file size in bytes (used for appended recording) */
    XI64                   m_opened_file_size64;

    /* number of bytes written to disk in current record connection */
    XI64                   m_bytes_written;

    /* write offset in the file, sector aligned */
    XI64                   m_seek_file_offset64;    
    
    /*write offset origion*/
    MS_SEEK_MODE          m_seek_origin;

    /*
       data that needs to be saved
       for the recording
    */
    XUCHAR                 m_p_private_data[MAX_PMT_SIZE];

    /*
       size, in bytes, of pending data to be saved;
       used only if save_pmt_data was called before
       filter is running
    */
    XULONG                 m_pending_private_data_size;

    /* packet number of previous pmt saved by metadata */
    XI64                   m_previous_pmt_packet;

    /*
       flag that we are saving pmt data;
       needed for sanity check that we
       don't try to save pmt while saving
       a pmt (this is already prevented
       by the semaphore in
       MS_StoreRecordingPrivateData())
    */
    XBOOL                  m_saving_pmt;

    /* TODO: remove this flag when PMT mess has been sorted out.
       flag that client is expecting a callback. This is not true if pmt was saved
       before MetaStartRecord was called, since then client receives callback immediately
       and does not expect another one */
    XBOOL                  m_client_expects_pmt_callback;

    /* intermediate buffer for:
       1. free record - write last bytes that are not aligned to quantum and
       pad with null packets
       2. prepare of appended record - read the last record quantum to buffer,
       add null packets and write it back to disk

       p_quantum_buffer - the buffer aligned to quantum size, to be used
       by filter for padding, a pointer to p_allocated memory.
       p_allocated_memory - the pointer to allocated address by mem mgr.
    */
    char                    *m_p_quantum_buffer;
    char                    *m_p_allocated_memory;

    /* number of bytes added to pad curent buffer to quantum size */
    XULONG                   m_num_bytes_padding;
    /* are we in the middle of writing the last quantum to disk */
    XBOOL                    m_is_writing_last_quantum;

    /* end byte and end time of file, after sync stream file and MDI */
    XI64                     m_end_byte;
    XI64                     m_end_time_milli;

    /* offset to last quantum  (Note: must be in filter because fs_server
     does not copy pointer arguments) */
    XI64                     m_last_quantum_offset;

    /* Are we currently processing a job? */
    XBOOL                    m_doing_job;
    /* And if so, which job */
    uint32_t                 m_job_id;
    JOB_OPERATION            m_job_operation;

private:
    typedef struct _SAVE_PMT_FSM_DATA
    {
        XULONG           size;
        const void       *p_data;
    } SAVE_PMT_FSM_DATA;

    typedef struct _UPDATE_FILE_FSM_DATA
    {
	const char       *p_file_name;
	XBOOL            append_to_file;
    } UPDATE_FILE_FSM_DATA;
    
    typedef union _FSM_DATA
    {
        FSSERVER_CLIENT_RESPONSE               *p_fs_response;
        const DEST_PUSH_READ_NEEDED_INFO       *p_read_needed_info;
        SAVE_PMT_FSM_DATA                      save_pmt_data;
	UPDATE_FILE_FSM_DATA                   update_file_data;
    } FSM_DATA;

    /* events in the fsm */
    typedef enum _FSM_EVENT
    {
        E_FSM_EVENT_INVALID = E_DISKDEST_FSM_STATE_LAST + 1,
        E_FSM_EVENT_READ_NEEDED,
        E_FSM_EVENT_DISK_WRITE_COMPLETE,
        E_FSM_EVENT_SAVE_PMT_DATA,
	E_FSM_EVENT_OPEN_FILE,
	E_FSM_EVENT_CLOSE_FILE,
	E_FSM_EVENT_FILE_OPENED,
	E_FSM_EVENT_FILE_CLOSED,
	E_FSM_EVENT_POSTPONE_DEST_REQ_INFO_JOB,
        E_FSM_EVENT_LAST
    } FSM_EVENT;

    static XLONG MaxLocalRecordings; /* max num of intermediate buffers in MS */
    static XLONG MaxFileTransfers;   /* max num of intermediate buffers in MS */

    static XULONG 	FileSystemAlignment;
    static XLONG  	MaxDiskDestBufferSize;
    static XULONG 	DiskSectorSize;
    static XLONG 	DemuxOutputTimeoutForRecord;

    /* printing functions */
    /* printing functions are not compiled in non_debug version */
//#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    static const char *DiskDestFsmEventToString(_in_ FSM_EVENT disk_dest_fsm_event);
    static const char *DiskDestFsmStateToString(_in_ DISKDEST_FSM_STATE disk_dest_fsm_state);
//#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

    /* diskdest FSM functions */
    void SetFsmState(_in_ DISKDEST_FSM_STATE    new_state);

    void Fsm(_in_ FSM_EVENT          event,
	     _in_ FSM_DATA           *p_data);

    void FsmNotRunningState(_in_ FSM_EVENT          event,
			    _in_ const FSM_DATA           *p_data);
    
	void FsmWaitingFirstReadNeededState(_in_ FSM_EVENT          event,
				            _in_ const FSM_DATA    *p_data);
	
    void FsmWaitingReadNeededState(_in_ FSM_EVENT          event,
				   _in_ const FSM_DATA    *p_data);
    
    void FsmWaitingFileReadyState(_in_ FSM_EVENT          event,
				  _in_ FSM_DATA           *p_data);
    
    void FsmWaitingFile4SetInfoJobState(_in_ FSM_EVENT          event,
					_in_ FSM_DATA           *p_data);
    
    void FsmWaitingDiskWriteCompleteState(
        _in_ FSM_EVENT          event,
        _in_ FSM_DATA           *p_data);

    /* other private functions */
    static MS_STATUS LoadConfiguration(void);

    /* init intermediate disk dest buffers for record */
    static MS_STATUS InitDiskDestBuffers(void);

    MS_STATUS AllocateIntermediateBuffer();

    MS_STATUS FreeIntermediateBuffer();

    void SendDataWasRead(
        _in_ MS_STATUS                           ms_status,
        _in_ const SRC_PUSH_DATA_WAS_READ_INFO  *p_data_was_read_info);

    void HandleNoBytesToWrite(
        _in_ const DEST_PUSH_READ_NEEDED_INFO    *p_read_needed_info);

    void PrepareWriteParams(
        _in_ const DEST_PUSH_READ_NEEDED_INFO    *p_read_needed_info,
        _out_ XULONG                             *p_write_bytes,
        _out_ XULONG                             *p_write_bytes_aux,
        _out_ XULONG                             *p_write_bytes_not_in_quantum,
        _out_ char                               **p_write_bytes_not_in_quantum_offset);

    void HandleFileOpened(_in_ FSSERVER_CLIENT_RESPONSE    *p_fs_response);
    
    void HandleFileClosed(_in_ FSSERVER_CLIENT_RESPONSE    *p_fs_response);

    void HandleWrite(
        _in_ const DEST_PUSH_READ_NEEDED_INFO    *p_read_needed_info);

    void HandleWriteDone(_in_ FSSERVER_CLIENT_RESPONSE    *p_fs_response);

    #ifdef ENABLE_PVR /* MDI Server only if PVR enabled */
    void SavePmtDataInternal(_in_ XULONG             size,
                                     _in_ const void         *p_data,
                                     _in_ XBOOL              is_first_packet,
                                     _in_ MDI_SERVER_OperationComplete mdi_callback_func);
    #endif /* ENABLE_PVR */

    void SavePmtData(_in_ const FSM_DATA *p_data);

    /* callback functions */
    static void FileWriteCallback(_in_ FSSERVER_CLIENT_RESPONSE    *p_response);

    #ifdef ENABLE_PVR /* MDI Server only if PVR enabled */
    static void SavePrivateDataCallback(_in_ void                     *user_data,
                                         _in_ const MDI_SERVER_INFO    *p_info);
    static void SavePrivateDataJobCallback(_in_ void                     *user_data,
                                            _in_ const MDI_SERVER_INFO    *p_info);
    #endif /* ENABLE_PVR */

    /* jobs */

    static void HandleOpenRecordingFileJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    void HandleOpen(_in_ const char         *p_file_name,
		    _in_ XBOOL              append_to_file);


    static void FileOpenCallback(_in_ FSSERVER_CLIENT_RESPONSE    *p_response);

    void HandleClose();

    static void FileCloseCallback(_in_ FSSERVER_CLIENT_RESPONSE    *p_response);

    static void HandleAllocateLastQuantumBufferJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    static void HandleFileReadLastRecordedQuantumJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    static void FileReadLastRecordedQuantumCallback(
        _in_ FSSERVER_CLIENT_RESPONSE    *p_response);

    static void HandleAlignWriteLastQuantumToFileJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);
    
    static void HandleSetDestRequirementInfoJob(
	uint32_t        job_id,
	JOB_OPERATION   operation,
	void           *p_user_data);
	
    void CompleteSetDestRequirementInfoJob();

	static void HandleVfsReportSegmentedDownloadState(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data);

	static void ReportVfsSegmentedDownloadStartedCallback(
    _in_ FSSERVER_CLIENT_RESPONSE    *p_response);

	static void ReportVfsSegmentedDownloadEndedCallback(
    _in_ FSSERVER_CLIENT_RESPONSE    *p_response);
	
    void AlignAndWriteLastQuantumBuffer(
        _in_ FSSRequestDoneNfyFunc  write_callback,
        _in_ XBOOL                  is_force_write);

    void AlignAndWriteLastQuantumBufferTail(
        _in_ FSSRequestDoneNfyFunc  write_callback,
        _in_ XBOOL                  is_force_write);

    void CalcLastQuantumFileOffset(
        _out_ XI64            *p_last_quantum_offset64);

    static void DoFileWriteLastQuantumToFileCallback(
        _in_ FSSERVER_CLIENT_RESPONSE    *p_response);

    static void UndoFileWriteLastQuantumToFileCallback(
        _in_ FSSERVER_CLIENT_RESPONSE    *p_response);

    static void HandleMdiReportAddedNullPacketsJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    #ifdef ENABLE_PVR /* MDI Server only if PVR enabled */
    static void SetNumberOfAddedBytesJobCallback(
        _in_ void                     *user_data,
        _in_ const MDI_SERVER_INFO    *p_info);
    #endif /* ENABLE_PVR */

    static void HandleMdiTruncateJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    #ifdef ENABLE_PVR
    static void MdiTruncateCallback(
        _in_ void                     *user_data,
        _in_ const MDI_SERVER_INFO    *p_info);
    #endif /* ENABLE_PVR */

    static void HandleVfsReportEndRecordedByteJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    static void HandleVfsReportEndRecordedByteSegmentedDownloadJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    static void FileReportEndRecordCallback(
        _in_ FSSERVER_CLIENT_RESPONSE    *p_response);

    static void FileReportEndRecordSegmentedDownloadCallback(
        _in_ FSSERVER_CLIENT_RESPONSE    *p_response);

    static void HandleSavePrivateDataJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    static void HandleGetPacketSizeJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data);

    static void HandleDetermineQuantumSizeJob(
	uint32_t        job_id, 
	JOB_OPERATION   operation,
	void           *p_user_data);

     /* monitors */
#ifndef DISABLE_MONITOR

    static MS_STATUS HandleBytesProgressMonitorRequest(
        _in_ XULONG                          monitor_id,
        _in_ enum MONITOR_OPERATION         operation,
        _in_ const ITEM_MONITOR_REQUEST     *monitor_start_request,
        _in_ void                           *p_user_data);

#endif  /* DISABLE_MONITOR */

};

};
#endif  /* DISKDEST_H */
