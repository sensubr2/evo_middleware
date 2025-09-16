/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Positioner filter header file
  \Description:

  ===========================================================================
  file:    $Workfile: positioner.h $    $Revision: 1 $
  last change:    $Author: gmoshitc $    $Date: 10/13/04 5:00p $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/
#ifndef POSITIONER_HPP
#define POSITIONER_HPP


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "ms_utils.hpp"
#include "filter.hpp"
#include "srcpull.hpp"
#include "destpull.hpp"
#include "timer.hpp"

#ifdef __cplusplus
extern "C" {
#endif

#include "meta_def.h"
#include "mdi_server.h"
#include "graphs.h"

#ifdef __cplusplus
}
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* TODO: Move this variable to the config manager */
#define MAX_ENTRIES_ARRAY_LENGTH 10

/*
   When looking for the next trick position the are 3 options:
   1. Next position is known
   2. Next position is not yet known
   3. No next position - we reached edge of file
   4. Error when searching next trick info (i.e. request entries returned error
*/
enum TRICK_STATUS
{
    E_TRICK_STATUS_INVALID,
    E_TRICK_STATUS_OK,
    E_TRICK_STATUS_NOT_READY,
    E_TRICK_STATUS_EDGE_OF_FILE,
    E_TRICK_STATUS_ERROR,
    E_TRICK_STATUS_LAST
};


/* Positioner reading fsm states */
enum POSITIONER_READING_FSM_STATE
{
    E_POS_READING_ST_INVALID= 100,
    E_POS_READING_ST_IDLE,
    E_POS_READING_ST_WAIT_TRICK_INFO,
    E_POS_READING_ST_WAIT_TIMESTAMP,
    E_POS_READING_ST_WAIT_READ_DONE,
    E_POS_READING_ST_ERROR,
    E_POS_READING_ST_LAST
};

/* Positioner trick info fsm states */
enum POSITIONER_TRICK_FSM_STATE
{
    E_POS_TRICK_ST_INVALID= 200,
    E_POS_TRICK_ST_IDLE,
    E_POS_TRICK_ST_WAITING_ENTRIES,
    E_POS_TRICK_ST_UPDATE_REQUIRED,
    E_POS_TRICK_ST_ABORTING,
    E_POS_TRICK_ST_ERROR,
    E_POS_TRICK_ST_LAST
};

/*
    Defines how the positioner will process the stream in I-frames
    only playback mode
*/
struct POSITIONER_I_FRAMES_CONFIG_PARAMS
{
    XBOOL    skip_if_frame_processed;
    XUSHORT  time_between_skips;
};


/*
    Defines how the positioner will process the stream in DSFF playback mode
*/
struct POSITIONER_DSFF_CONFIG_PARAMS
{
    XUSHORT  time_between_skips;
    XUSHORT  time_length_of_chunk;
};

/*
    Defines how the positioner will process the stream in Reverse Blocks
    playback mode (Smooth Rewind)
*/
struct POSITIONER_REVERSE_BLOCKS_PARAMS
{
    unsigned int             max_injection;
    unsigned int             overlap_in_milli;
};


/*
    Defines how the positioner will work.
    It defines the initial position and, in case of trick modes playback,
    how the positioner will change positions in the stream.
*/
struct POSITIONER_CONFIG_PARAMS
{
    PLAYBACK_MODE mode;
    XI64          start_packet_num64;
    XI64          start_time64;

    union
    {
	POSITIONER_I_FRAMES_CONFIG_PARAMS i_frames_config_params;
	POSITIONER_DSFF_CONFIG_PARAMS     dsff_config_params;
	POSITIONER_REVERSE_BLOCKS_PARAMS  reverse_blocks_config_params;
    } params;
};


struct POSITIONER_TRICK_ENTRY_BY_TIME_DATA
{
    META_TIME                   time_array[2];
    META_PACKET_NUM             new_packet_array[2];
    META_TIME                   new_time_array[2];
    unsigned int                num_filled_entries;
};

/* a block entry is used in smooth rewind. It is used to store
   time and packet number of start and end of a block
*/
struct BLOCK_ENTRY
{
    /* determines whether this block entry has valid info */
    XBOOL                       is_valid;
    /* determines to which skip does block match */
    XULONG                      skip_num;
    /* time and packet number of start and end of block */
    META_TIME                   start_time;
    META_PACKET_NUM             start_packet_num;
    META_TIME                   end_time; /* block entry is get/set by end_time */
    META_PACKET_NUM             end_packet_num;
};

/*
    Information that the positioner keeps in order to get the paramters
    of the next position - used only in trick modes.
*/
struct POSITIONER_TRICK_INFO
{
    /* no I-Frame indexing is available */
    XBOOL                 is_i_frame_indexing;

    /* True if the entries array was initialized or not */
    XBOOL                 is_valid;

    /* entries in the current play direction */
    META_ENTRY            entries_array[MAX_ENTRIES_ARRAY_LENGTH];

    /* num entries filled by MDI */
    unsigned int          num_entries;

    /*
       one entry in the other direction
       In case the entry we look for is before the first entry
       in the array, then that we should use this entry
       See GetIFrameByTime for more info
     */
    META_ENTRY            entry_in_other_direction;

    /* num entries filled in other direction - should be 1 or 0 */
    unsigned int          num_entries_in_other_direction;

    /*
       Flag the specifies wheather the array was filled using
       GetNextEntries or with GetPreviousEntries
    */
    XBOOL                 are_next_entries;

    /*
       one entry for the next trick mode jump, either next or prev.
       this entry is created according to time definitions,
       e.g. I-Frame should be found in a two-seconds block,
       so these are the block boundaries. DVB I-frames..
     */
    META_ENTRY            entry_by_time;

    /*
       Flag that marks whether we have useful data in entry_by_time;
     */
    XBOOL                 is_entry_by_time;

    /* like a META_ENTRY, just that includes also end time of block.
       used in smooth rewind, because start of block is unknown until MDI callback.
       Therefore, the only solid info we have is the block end time.
     */
    BLOCK_ENTRY           block_entry;
    /*
      Data necessary to convert two times to packet nums in one MDI server call.
     */
    POSITIONER_TRICK_ENTRY_BY_TIME_DATA  entries_by_time_conevrsion_data;

    /*
       num position changes done since last POSITIONER_Configure -
       used for calculating the time of the next position
    */
    XULONG                num_skips;

    /*
      is_last_skip will be true in case we've reached EOF/BOF.
      in such case , we'll correct the request against metadata
    */
    XBOOL                 is_last_skip ;
    /*
      made_last_skip implies whether we've already corrected the
      request against metadata.
     */
    XBOOL                 made_last_skip;
    /*
       last_skip_time will be used in case we've corrected metadata's
       response. in case we didnt' correct it , the last_skip_time
       is reduandant.
    */
    XI64                  last_skip_time64;

    /*
       Last I-Frame ID we used.
       This a unique identifier of an I-Frame.
     */
    XULONG                last_i_frame_id;

    /*
      indicates the status of the next trick position.
      The trick position fsm is called to prepare
      the next position when a POSITION_CHANGED event arrives
    */
    TRICK_STATUS         next_pos_trick_status;

    /* next trick position packet number. */
    XI64                 next_pos_packet_num64;

    /* next chunk length. */
    int                  next_pos_length;

    /* next trick position time. */
    XI64                 next_pos_time64;
};

typedef enum _POSITIONER_VIRTUAL_BOUNDARY_STATE
{
    POSITIONER_VIRTUAL_BOUNDARY_STATE_INVALID = 0,
    POSITIONER_VIRTUAL_BOUNDARY_STATE_NONE,
    POSITIONER_VIRTUAL_BOUNDARY_STATE_BEFORE_BEGIN,
    POSITIONER_VIRTUAL_BOUNDARY_STATE_AFTER_END,
    POSITIONER_VIRTUAL_BOUNDARY_STATE_LAST,
} POSITIONER_VIRTUAL_BOUNDARY_STATE; 

typedef struct _POSITIONER_BOUNDARY
{
    XBOOL is_set; 
    XI64  time_pos; 
    XI64  packet_pos; 
} POSITIONER_BOUNDARY; 

/* Positioner object */
#ifdef __cplusplus

namespace MSCPP
{

class POSITIONER_FILTER : public MS_FILTER, public MS_SRC_PULL, public MS_DEST_PULL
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
    POSITIONER_FILTER(_in_ ITEM                     *p_item);
    ~POSITIONER_FILTER();
    MS_STATUS Configure(_in_ POSITIONER_CONFIG_PARAMS *p_config_params);
    MS_STATUS UnConfigure();
    void QueryMaxSpeed(
        _in_  XBOOL                  is_smooth,
        _in_  XBOOL                  is_forward,
        _out_ int32_t               *p_max_speed);

    void UnsetBoundries(); 
    XBOOL SetUpperVirtualBoundary(XI64 time_pos,
                     XI64 packet_pos);

    void GetLowerVirtualBoundary(XI64 *p_time_pos,
                     XI64 *p_packet_pos);

    void GetUpperVirtualBoundary(XI64 *p_time_pos,
                     XI64 *p_packet_pos);

    XBOOL SetLowerVirtualBoundary(XI64 time_pos,
                     XI64 packet_pos);

    void TimeAndPacketVirtualBoundaryCheck(_in_ const XI64* p_time_to_check,
                       _in_ const XI64* p_packet_to_check,
                       _out_ XI64* p_new_time,
                       _out_ XI64* p_new_packet,
                       _out_ POSITIONER_VIRTUAL_BOUNDARY_STATE* p_pvb_state);



    enum BITRATE_MONITOR_TIMER_FSM_STATE
    {
	E_BITRATE_MONITOR_IDLE,
	E_BITRATE_MONITOR_WAITING_TICK,
	E_BITRATE_MONITOR_WAITING_MDI_CLBK,
	E_BITRATE_MONITOR_WAITING_MDI_CLBK_AND_UNDO_JOB
    };
    
protected:
    /* Pointers to item, source and destination */
    ITEM                                *m_p_item;
    MS_SRC_PULL                         *m_p_attached_src;
    MS_DEST_PULL                        *m_p_attached_dest;

    /* fsms states */
    POSITIONER_READING_FSM_STATE        m_reading_fsm_state;
    POSITIONER_TRICK_FSM_STATE          m_trick_fsm_state;

    /* store read request until we decide where to skip to */
    SRC_PULL_READ_INFO                  m_pending_read_info;

    /*
       number of bytes before the next skip -
       when this number drops to zero, the positioner will change
       position.
    */
    XULONG                              m_bytes_till_trick_skip;

    /*
       Following a read request -
       true is the positioner was changed, false otherwise
       This flag is used for updating the dest content header
       when read done is recieved.
    */
    XBOOL                               m_has_skipped;

    /* current packet number, offset into first packet and time */
    XI64                                m_current_packet_num64;
    XI64                                m_current_time64;
    XULONG                              m_offset_into_first_packet;

    /*
       packet number and time of the last packet in the current
       read chunk
    */
    XI64                                m_end_of_chunk_packet_num64;
    XI64                                m_end_of_chunk_time64;


    /*
       True if the MDI reached EOF/BOF when converting packet number
       to time. When one of these flag is true, the read request
       will be truncated to the last packet MDI reported and EOF/BOF
       will be marked when read done is received.
    */
    XBOOL                               m_mdi_reached_eof;
    XBOOL                               m_mdi_reached_bof;

    /*
       These flags may be set when converting time to packet num
       for non-indexed i-frames.
    */
    XBOOL                               m_mdi_time_based_i_frames_bof;
    XBOOL                               m_mdi_time_based_i_frames_eof;


    /*
       Information which is used to get next trick positions.
    */
    POSITIONER_TRICK_INFO               m_trick_info;

    /*
       current configuration for the positioner
       see struct for more info
    */
    POSITIONER_CONFIG_PARAMS             m_config_params;

    /*
       required alignment of the destination - the positioner will
       use this paramters to set position to a location that the
       destination can read from
    */
    XULONG      			m_dest_required_alignment;

    /* timer object to refresh stream definition check*/
    TIMER       			m_bitrate_monitor_timer ;
    int                                 m_stream_bitrate_query_timeout;
    BITRATE_MONITOR_TIMER_FSM_STATE 	m_bitrate_monitor_state;

    /* the virtual boundaries for injecting the files content  */
    POSITIONER_BOUNDARY                 m_upper_boundary; 
    POSITIONER_BOUNDARY                 m_lower_boundary; 

private:
    /* Positioner reading fsm event */
    typedef enum _POSITIONER_READING_FSM_EVENT_TYPE
    {
        E_POS_READING_EV_INVALID = 150,
        E_POS_READING_EV_CONFIGURE,
        E_POS_READING_EV_UNCONFIGURE,
        E_POS_READING_EV_READ,
        E_POS_READING_EV_DONE_RETRIEVING_INFO,
        E_POS_READING_EV_READ_DONE,
        E_POS_READING_EV_TIME_STAMP_READY,
        E_POS_READING_EV_CANCEL_READ,
        E_POS_READING_EV_LAST
    } POSITIONER_READING_FSM_EVENT_TYPE;

    /* data of the time stamp ready event */
    typedef struct _POSITIONER_READING_FSM_TIME_STAMP_DATA
    {
        const XI64                      *p_time_stamp64;
        const XI64                      *p_packet_num64;
    }POSITIONER_READING_FSM_TIME_STAMP_DATA;

    /* data of the configure event */
    typedef struct _POSITIONER_READING_FSM_CONFIGURE_DATA
    {
        POSITIONER_CONFIG_PARAMS   *p_params;
        MS_STATUS                   result;
    }POSITIONER_READING_FSM_CONFIGURE_DATA;

    /* data of the time stamp ready event */
    typedef struct _POSITIONER_READING_FSM_SET_BOUNDARY_DATA
    {
	XBOOL                           unset_all; 
	XBOOL                           is_upper_boundary; 
        const XI64                     *p_time_stamp64;
        const XI64                     *p_packet_num64;
    }POSITIONER_READING_FSM_SET_BOUNDARY_DATA;
    
    /* READING FSM event */
    typedef struct _POSITIONER_READING_FSM_EVENT
    {
        POSITIONER_READING_FSM_EVENT_TYPE     type;
        MS_STATUS                             ms_status;
        union
        {
            POSITIONER_READING_FSM_TIME_STAMP_DATA   time_stamp_info;
            POSITIONER_READING_FSM_CONFIGURE_DATA    configure_request;
            const SRC_PULL_READ_INFO                *p_read_info;
            const DEST_PULL_READ_DONE_INFO          *p_read_done_info;
	    POSITIONER_READING_FSM_SET_BOUNDARY_DATA set_boundary_data_info; 
        }data;
    }POSITIONER_READING_FSM_EVENT;

    /* POSITIONING INFO FSM event */
    typedef enum _POSITIONER_TRICK_FSM_EVENT_TYPE
    {
        E_POS_TRICK_EV_INVALID = 250,
        E_POS_TRICK_EV_POS_REQUIRED,
        E_POS_TRICK_EV_REQ_ENTRIES_DONE,
        E_POS_TRICK_EV_ABORT_ENTRIES_REQ,
        E_POS_TRICK_EV_LAST
    } POSITIONER_TRICK_FSM_EVENT_TYPE;

    /* Event for the I-frames FSM */
    typedef struct _POSITIONER_TRICK_FSM_EVENT
    {
        POSITIONER_TRICK_FSM_EVENT_TYPE type;
        union
        {
            MS_META_STATUS       entries_complete_result;

        } data;
    }POSITIONER_TRICK_FSM_EVENT;

    /*****************************************************************************\
      \Globals loaded from config manager
    \*****************************************************************************/

    /* num entries requested from MDI each time */
    static XULONG NumMDIEntriesToRequest;

    /*
       When frame length is unknown, this variable will define the max length
       that the positioner will use (as a huristic)
    */
    static XLONG MaxEstimationOfIFrame;

    /* maximum gap between MDI and DiskSrc in mili */
    static XULONG MaxDiffBetweenFileSizeAndMdiInfo ;

    /* GOP size in milliseconds. typically 500ms, but varies according to broadcaster */
    static XLONG Mpeg2GopSizeInMilli;
    /*
      When running in I-frame modes when I-frame indexing is NOT available,
      we have to estimate the size of the chunk that we want to read. The
      size of the chunk is calculated to be big enough to surely include at least
      1 I-frame. The GlockSize in milliseconds, therefore represents the length
      of the chunk in milliseconds that we want to read for each I-frame.
     */
    static XLONG GlockSizeInMillis;

    /* verify the stream bitrate every 5 sec*/
    static XLONG StreamBitRateRefreshTimeout;

    /* maximum time to inject in smooth rewind between 2 reverse discontinuities */
    static XLONG SmoothRewindMaxGopsInjection;

    /*****************************************************************************\
      \Internal private functions prototypes
    \*****************************************************************************/
    void ReadingFsm(
        POSITIONER_READING_FSM_EVENT  *p_event);

    void ReadingFsmSetState(
        POSITIONER_READING_FSM_STATE  new_state);

    void HandleSetBoundaryEvent(
	POSITIONER_READING_FSM_SET_BOUNDARY_DATA *p_set_boundary_data); 

    void HandleConfigureEvent(
        POSITIONER_READING_FSM_CONFIGURE_DATA *p_configure_request);

    void HandleUnConfigureEvent(
        MS_STATUS                             *p_ms_status);
    
    void HandleReadEvent(
        const SRC_PULL_READ_INFO  *p_read_info);

    void HandleDoneRetrievingInfoEvent();

    void ProcessTrickModeRequest();

    void HandleReadDoneEvent(
        MS_STATUS                            ms_status,
        const DEST_PULL_READ_DONE_INFO      *p_read_done_info);

    void HandleTimeStampReadyEvent(
        const XI64          *p_time_stamp,
        const XI64          *p_packet_num);

    void HandleCancelReadEvent();

    /* Bitrate FSM */
    void BitrateFsmSetState(
        BITRATE_MONITOR_TIMER_FSM_STATE      new_state);

    /*
       I-frames fsm and its handler for each event
    */
    void TrickFsm(
        POSITIONER_TRICK_FSM_EVENT  *p_event);

    void TrickFsmSetState(
        POSITIONER_TRICK_FSM_STATE   new_state);

    void HandleTrickPosRequiredEvent();

    void HandleRequestEntriesCompleteEvent(
        MS_META_STATUS    ms_meta_status);

    void HandleAbortEntriesRequestEvent();

    void ResetTrickInfo() ;

    XBOOL WasLastIFrameReached();

    XBOOL SetSkipToLastIFrame();

    void  SetSkipToLastTimeBasedIFrame() ;

    XBOOL  SetSkipToLastIndexedIFrame();

    static void AdvanceToNextSkip(POSITIONER_TRICK_INFO *p_param)  ;

    static XBOOL IsLastSkip(const POSITIONER_TRICK_INFO * const p_param) ;

    void SetLastSkipTime(const XI64 *const p_new_time);

    static XBOOL WasLastSkipMade(const POSITIONER_TRICK_INFO * const p_param);

    /* Auxiliary functions */
    static MS_STATUS LoadConfiguration(void);

    XBOOL ValidateConfigureParams(
        POSITIONER_CONFIG_PARAMS *p_params);

    XBOOL IsInTrickMode();

    XBOOL IsInForwardTrickMode();

    XBOOL IsInReverseTrickMode();

    XBOOL IsTrickSkipRequired();

    void PrepareTrickPosition(
        _in_ XI64              *p_start_packet_number,
        _in_ int               number_of_packets,
        _in_ XI64              *p_start_packet_time);

    MS_STATUS GetNextTrickPosParams(
        _out_ TRICK_STATUS      *p_result,
        _out_ XI64              *p_start_packet_number,
        _out_ int               *p_length,
        _out_ XI64              *p_start_packet_time);

    void GetNextDisplayedIFrameParams(
        _out_ TRICK_STATUS      *p_result,
        _out_ XI64              *p_start_packet_number,
        _out_ int               *p_length,
        _out_ XI64              *p_start_packet_time);

    XBOOL CalculateNextSkipTime(
        _out_ XI64               *p_next_skip_time);

    void CalculateNextEndOfBlockTime(
        _out_ XI64               *p_block_end_time);

    XBOOL IsNextSkipValid();

    void GetIFrameParams(
        _in_  META_ENTRY        *p_meta_entry,
        _out_ XI64              *p_start_packet_number,
        _out_ int               *p_number_of_packets,
        _out_ XI64              *p_start_packet_time);

    void GetNextSmoothRewindBlockParams(
        _out_ TRICK_STATUS      *p_result,
        _out_ XI64              *p_start_packet_number,
        _out_ int               *p_length,
        _out_ XI64              *p_start_packet_time);

    void GetNextDSFFChunkParams(
        _out_ TRICK_STATUS      *p_result,
        _out_ XI64              *p_start_packet_number,
        _out_ int               *p_number_of_packets,
        _out_ XI64              *p_start_packet_time);

    void GetChunkParams(
        _in_  META_ENTRY        *p_meta_entry_begin,
        _in_  META_ENTRY        *p_meta_entry_end,
        _out_ XI64              *p_start_packet_number,
        _out_ int               *p_number_of_packets,
        _out_ XI64              *p_start_packet_time);

    META_ENTRY* GetIFrameByTime(
        _in_  XI64              *p_time);

    static META_ENTRY* ChooseCloserEntry(
        _in_     const XI64           *p_time,
        _in_     META_ENTRY           *p_first_entry,
        _in_     META_ENTRY           *p_second_entry);

    void RequestTimingInfo();

    void TruncateRequestToMdiEdgeOfFile();

    void ProcessReadDone(
        _in_ MS_STATUS                       ms_status,
        _in_ const DEST_PULL_READ_DONE_INFO *p_read_done_info);

    void UpdateEdgeOfFileInfo(
        _in_out_ DEST_PULL_READ_DONE_INFO   *p_read_done_info);

    void SendReadDoneEdgeOfFile();

    void UpdateDestHeader(
        _in_out_ DEST_PULL_READ_DONE_INFO   *p_read_done_info);

    void UpdateIFrameFieldsOfDestHeader(
        _in_out_ DEST_PULL_READ_DONE_INFO   *p_read_done_info);

    void UpdateSmoothRewindFieldsOfDestHeader(
        _in_out_ DEST_PULL_READ_DONE_INFO   *p_read_done_info);


    void RequestTrickInfo();

    void RequestIFrameTrickInfo();

    void RequestIndexedIFrameEntry(
        _in_     const XI64                 *offset64);

    void RequestTimedIFrameEntry(
        _in_     const XI64                 *offset64);

    void RequestSmoothRewindTrickInfo();

    void RequestTimedBlockEntry(
        _in_     const XI64                 *p_end_time);

    static void ConvertBlockByEndTimeCallback(
        _in_ void *                 user_data,
        _in_ const MDI_SERVER_INFO  *p_info);

    static void ConvertPacketToTimeCallback(
        _in_ void *                 user_data,
        _in_ const MDI_SERVER_INFO  *p_info);

    static void BoundaryTimeToPacketCB(
        _in_ void *                 user_data,
        _in_ const MDI_SERVER_INFO  *p_info);

    static void ConvertStartEndTimeToPacketsCallback(
        _in_ void *                 user_data,
        _in_ const MDI_SERVER_INFO  *p_info);

    static void RequestEntriesOperationComplete(
        _in_ void *                 user_data,
        _in_ const MDI_SERVER_INFO  *p_info);

    void PrepareForNewConfiguration(
        _in_  const POSITIONER_CONFIG_PARAMS *p_config_params);

    void PrepareForContinousProcessing();

    void PrepareForTrickModeProcessing();

    void SendNewPacketOffsetCommand(
        _in_ XI64               offset,
        _in_ XULONG             num_packets,
        _in_ XI64               packet_time);

    void HandlePersistentConnectionConfigPositionCommand( _in_ const XI64 *start_time,
							  _in_ const XI64 *start_packet);
    
    /* jobs */
    static void HandleDetermineStreamBitrateJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_user_data) ;

    static void FirstGetStreamBitRateClbk (
        _in_ void *                 user_data,
        _in_ const MDI_SERVER_INFO  *p_info);

    static void SetStreamBitRateClbk (
        _in_ void *                 user_data,
        _in_ const MDI_SERVER_INFO  *p_info);

    static void BitrateMonitorTimerTickEvent (
        _in_ TIMER_EVENT event,
        _in_ void *p_timer_owner);

    /* ToString functions */
    /* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

    static const char *PositionerReadingFsmEventToString(
        _in_ POSITIONER_READING_FSM_EVENT_TYPE positioner_reading_fsm_event_type);

    static const char *PositionerTrickFsmEventToString(
        _in_ POSITIONER_TRICK_FSM_EVENT_TYPE positioner_trick_fsm_event_type);

    static const char *PositionerReadingFsmStateToString(
        _in_ POSITIONER_READING_FSM_STATE positioner_reading_fsm_state);

    static const char *PositionerTrickFsmStateToString(
        _in_ POSITIONER_TRICK_FSM_STATE positioner_trick_fsm_state);

    static const char *BitRateTimerFsmStateToString(
        _in_ BITRATE_MONITOR_TIMER_FSM_STATE stream_bitrate_fsm_state);

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

};
};
#endif
#endif /* _POSITIONER_HPP */

