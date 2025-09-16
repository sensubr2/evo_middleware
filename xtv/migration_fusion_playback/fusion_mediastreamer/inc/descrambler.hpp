/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Descrambler filter header file

  ===========================================================================
  VSS file:    $Workfile: srcdisk.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef DESCRAMBLER_H
#define DESCRAMBLER_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */

#include "buffer_mgr.hpp"
#include "item.hpp"
#include "outputbuffer.hpp"


#ifdef __cplusplus
extern "C" {
#endif

#include "ms_port.h" /* for NDS_MAX_DEV_LENGTH */
#include "ms_utils.hpp"
#include "ms_types.h"
#ifdef __cplusplus
}
#endif

#include "hfifo.hpp"
#include "destpush.hpp"
#include "srcpush.hpp"
#include "event_mgr.hpp"
#include "cdi_server.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/**
 * @brief The amount of data in the history should be enough to remember all
 * the bytes in the chunk input buffer. 
 * Currently we push chunks of 2048 packets a time, 2048*188= ~380K
 * The chunk input buffer can be about 3MB, so history is at least 
 * 8 chunks long (8*380KB = ~3MB)
 *
 * Going to use 16 to allow for reduced packets sizes, also this 
 * is a typical value used for max queue size
 */
#define MAX_DESCRAMBLER_HISTORY   (16)

/* This define enables tracking of data added to the chuk input, and data
 * released from the demux output. It also enables an error message if 
 * data in != data out.
 */
#define DESCRAMBLER_TRACK_DATA      

/* the states of the main state machine of the display with chunk */
enum DESCRAMBLER_STATE
{
    E_DESCRAMBLER_ST_INVALID,
    E_DESCRAMBLER_ST_WAIT_READ_Q_EMPTY,
    E_DESCRAMBLER_ST_WAIT_READ_CHUNKS_IN_Q,
    E_DESCRAMBLER_ST_Q_FULL,
    E_DESCRAMBLER_ST_EMPTYING_Q,
    E_DESCRAMBLER_ST_ERROR,
    E_DESCRAMBLER_ST_LAST
};

struct DESCRAMBLER_RELEASE_INFO
{
    XULONG  size;                       /* Size of chunk added to CI                        */
    XULONG  garbage_bytes;              /* Garbage bytes not added with chunk but in header */
    XULONG  padding_bytes;              /* Padding bytes added to keep output aligned with dest */
    XULONG  chunk_id;                   /* Id of the chunk released                         */
};

namespace MSCPP
{

/* Descrambler object */
class DESCRAMBLER_FILTER : public OUTPUTBUFF_FILTER, public MS_DEST_PUSH
{
public:

    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_FILTER >>>>>>>>>>>>>>>>>*/
    virtual void AttachFilter(_in_ ITEM                 *p_item,
			      _in_ ATTACH_FILTER_TYPE   type,
			      _in_ void                 *p_other);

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

    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from outputbuffer >>>>>>>>>>>>>>>>>*/
    virtual void GracefulHalt(_in_ void                   *p_user_data,
			      _in_ GRACEFUL_HALT_CALLBACK callback);

    /*<<<<<<<<<<<<<<<<<<<<<<<< public data types methods >>>>>>>>>>*/

    /*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>>>>>>*/
    static MS_STATUS Init(void);
    static void Term(void);
    static MS_STATUS DeclareMemory(int num_instances);
    DESCRAMBLER_FILTER(_in_ ITEM            *p_item);
    ~DESCRAMBLER_FILTER();

protected:

    typedef struct _READ_NEEDED_INFO
    {
        DEST_PUSH_READ_NEEDED_INFO read_needed_info;
        XULONG last_chunk_id;
    } READ_NEEDED_INFO;

    /*<<<<<<<<<<<<<<<<<<<<<<<< private members: >>>>>>>>>>>>>>>>>*/
    DESCRAMBLER_STATE           m_state;

    uint32_t                    m_delayed_data_was_read_bytes ;
    uint32_t                    m_num_chunks_in_q;
    uint32_t                    m_max_chunks;
    XULONG                      m_chunk_input_required_alignment;
    int 			m_chunk_input_fd;
    uint32_t                    m_reserved_chunks_bitmask;
    int                         m_reserved_chunk_size;
    int                         m_reserved_dest_chunk_size;

    DESCRAMBLER_RELEASE_INFO    m_release_history[MAX_DESCRAMBLER_HISTORY];
    int                     	m_next_release_index;
    char			*m_p_buffer;
    uint32_t                    m_chunk_input_buffer_size;
    XULONG                      m_chunks_counter;
    char                    	m_demux_chunk_input_dev_name[NDS_MAX_DEV_LENGTH];
    XBOOL                       m_is_get_device_instance_supported;
    XULONG                      m_last_completed_chunk_id;
    XULONG                      m_completed_chunk_data;

#ifdef DESCRAMBLER_TRACK_DATA
    XI64                        m_chunk_input_total_bytes_64;
    XI64                        m_demux_ouput_total_bytes_64;
    uint32_t                    m_demux_chunk_add_time;
#endif

    /* flag to mark whether we shall re-register to chunk input events.
       it is XFALSE after we called Unregister. Same for decoder events. */
    XBOOL                       m_register_demux_input_events;

    XULONG                      m_demux_chunk_event_reg_handle;

    /* number of bytes being released from demux output */
    XULONG                      m_bytes_releasing;

    HFIFO                       m_header_fifo;

private:

    /* Events of the display when working demux chunk */
    typedef enum _DISPLAY_READ_EVENT_TYPE
    {
        E_DESCRAMBLER_READ_EV_INVALID,
        E_DESCRAMBLER_READ_EV_READ,
        E_DESCRAMBLER_READ_EV_ADD_CHUNK_FAILED,
        E_DESCRAMBLER_READ_EV_COMPLETED,
        E_DESCRAMBLER_READ_EV_RELEASED,
        E_DESCRAMBLER_READ_EV_CANCEL_READ,
        E_DESCRAMBLER_READ_EV_Q_EMPTY,
        E_DESCRAMBLER_READ_EV_EMPTY_BUFFERS_COMMAND,
        E_DESCRAMBLER_READ_EV_LAST
    } DISPLAY_READ_EVENT_TYPE;

    typedef struct _DISPLAY_READ_EVENT
    {
        DISPLAY_READ_EVENT_TYPE 	type;
        MS_STATUS               	status;
        union
        {
            const DEST_PUSH_READ_NEEDED_INFO 	*p_read_needed_info;
            XULONG                           	last_completed_chunk_id;
            XULONG                           	released_data;
            const DEST_CMD_SET_SPEED_DATA    	*p_set_speed_command;
        } u;
    } DISPLAY_READ_EVENT;

    typedef struct _CHUNK_RELEASE_INFO
    {
        char              *start_address;
        XULONG            num_bytes;
        XULONG            garbage_bytes;
        XULONG            padding_bytes;
    } CHUNK_RELEASE_INFO;
    

/*****************************************************************************\
  \Private methods
\*****************************************************************************/
    /* state machine of the descrambler filter */
    void ReadFsm(_in_ DISPLAY_READ_EVENT    event);

    void ReadFsm_SetState(_in_ DESCRAMBLER_STATE          new_state);

    void ReadFsm_HandleReadNeededEvent(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);

    void ReadFsm_HandleAddChunkFailedEvent(_in_ MS_STATUS 	 cdi_stat);

    void ReadFsm_HandleChunkCompletedEvent(_in_ const XULONG   last_completed_chunk_id);

    void ReadFsm_HandleDataReleasedEvent(_in_ const XULONG   released_data);

    void ReadFsm_HandleCancelReadNeededEvent();

    void ReadFsm_HandleQueueEmptyEvent(_in_ MS_STATUS 	 cdi_status,
				       _in_ const XULONG   last_completed_chunk_id);

    void ReadFsm_HandleEmptyBuffersCommand();

    /* other private functions */
    static MS_STATUS LoadConfiguration(void);
    
    /* callback functions  */
    
    /* jobs */
    virtual XBOOL HandleJobInternal(
        uint32_t        job_id,
        JOB_OPERATION   operation);

    virtual void HandleResolveOutputDevicesJob(
        uint32_t        job_id,
        JOB_OPERATION   operation);

    virtual void HandleSetThresholdSubscribeEventsJob(
        uint32_t        job_id, 
        JOB_OPERATION   operation);

    void HandleDetermineBufSizeForPlaybackJob(
        uint32_t        job_id,
        JOB_OPERATION   operation);

    void HandleResolveChunkInputJob(
        uint32_t        job_id,
        JOB_OPERATION   operation);

    void HandleOpenAndConfigureChunkInputJob(
        uint32_t        job_id,
        JOB_OPERATION   operation);

    void HandleRegisterForChunkInputEventsJob(
        uint32_t        job_id,
        JOB_OPERATION   operation);

    void HandlePrepareChunkInputForInjectionJob(
	uint32_t        job_id,
	JOB_OPERATION   operation);

    
    virtual XULONG CalculateBufferSize(void);

    virtual XBOOL IsDataDiscardedEvent(int events);
    virtual XBOOL IsHighThresholdCrossedEvent(int events);
    virtual XBOOL IsCdiOutputBufferStatus(CDISERVER_NFY_TYPE type);
    virtual XBOOL IsCdiOutputBufferChunkReleased(CDISERVER_NFY_TYPE type);
    virtual void HandleDevicesResolved(RESOLVE_DEVICE_RESULT *p_results,
				       int                    num_results);
    virtual XBOOL IsMetadataMonitorOverflow(int events);
    virtual XBOOL IsMetadataMonitorThresholdReached(int events);

    virtual void CheckEnoughDataAndIssueReadNeeded(
	_in_ const NEXT_CHUNK_DATA_EX     *p_next_chunk,
	_in_ XULONG                    data_atomic_unit);
    

    void ProcessReadNeeded(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);

    void AddChunksToChunkInput(_in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);

    void ResolveChunksAlignments(
        _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info,
        _in_ CHUNK_RELEASE_INFO               *chunks);

    uint32_t AddReleaseToHistory(
        _in_ XULONG          size,
        _in_ XULONG          garbage_bytes,
        _in_ XULONG          padding_bytes);

    XBOOL IsHFIFOFull();

    XBOOL IsChunkInputQFull();

    void RequestMoreDataFromSource();

    void SendDataWasRead(
        _in_ XBOOL           discard_uncompleted_chunks,
        _in_ XBOOL           consider_all_data_completed,
        _in_ XBOOL           modify_fsm_state);

    void ClearReleaseHistory();

    XLONG CalcBufSizeWithReserved();

    virtual void OutputBuffReleaseChunk(XULONG bytes_to_release);
    virtual void GetOutputBufferStatus(void);
    virtual void StopOutputDevicesCallbackHandler(CDISERVER_NFY_DATA *p_data);    
    virtual void NotifyOutputBufferEventsJobUndone(void);

    virtual void ReleaseChunk(
	_in_ const SRC_PUSH_DATA_WAS_READ_INFO    *p_data_was_read_info);

    virtual void ChunkReleased(
        _in_ const NEXT_CHUNK_DATA_EX    *p_next_chunk);

    virtual void IssueReadNeeded(
	_in_ const NEXT_CHUNK_DATA_EX    *p_next_chunk_data);
    
    virtual void IssueReadNeeded(
        _in_ const NEXT_CHUNK_DATA_EX *p_next_chunk_data,
        _in_ DEST_CONTENT_HEADER *p_header);

    static void AddChunkToChunkInputCallback(CDISERVER_NFY_DATA *p_data);
    static void PrepareChunkInputCallback(CDISERVER_NFY_DATA *p_data);
    static void TerminateChunkInputCallback(CDISERVER_NFY_DATA *p_data);
    static void GetChunkInputEventsCallback(CDISERVER_NFY_DATA *p_data);
    static void MmapChunkInputCallback(CDISERVER_NFY_DATA *p_data);
    static void UnmapChunkInputCallback(CDISERVER_NFY_DATA *p_data);
    static void DemuxEventHandler (EVENTMGR_NFY_DATA data);
    static void ResolveChunkInputCallback(void                  *p_user_data,
    				       XCONNECTION            xconn,
    				       RESOLVE_DEVICE_RESULT *p_results,
    				       int                    num_results);

        
    static void StartRemuxCallback(CDISERVER_NFY_DATA *p_data);
    static void CDIServerCallback(CDISERVER_NFY_DATA *p_data);
    static void OutputSetThresholdSubscribeEventsCallback(CDISERVER_NFY_DATA *p_data);

    static XBOOL MSFeatureCdiIssue8Support;
    static XLONG DemuxInputBufferMaxQueueSize;
    static XLONG LocalDemuxInputBufferSize188;
    static XLONG DescramblerAlignmentBufferSize;

/* Printing functions */
/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    static void PrintReservedBitmask(_in_ uint32_t chunks_bitmask, _in_ uint32_t bitmask_size);

    static const char *DisplayReadEventTypeToString(_in_ DISPLAY_READ_EVENT_TYPE display_read_event_type);

    static const char *DisplayStateToString(_in_ DESCRAMBLER_STATE display_state);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

};
};
#endif /* DESCRAMBLER_H */
