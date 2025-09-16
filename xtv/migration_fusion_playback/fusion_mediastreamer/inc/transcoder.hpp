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

/** @addtogroup transcoder transcoder
 * @{
 */
/**
 * 
 * @file   transcoder.hpp
 * @author Arosov Ilya
 * @date   Tue Apr  9 21:23:41 2013
 * 
 * @brief  
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/transcoder.mdl"> Link to FSM diagram </a> \endhtmlonly
 */



#ifndef _TRANSCODER_HPP_
#define _TRANSCODER_HPP_


/***************************************************************************** \
 \Include files								    
 \*****************************************************************************/
#include "item.hpp"
#include "outputbuffer.hpp"
#include "buffer_mgr.hpp"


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
#include "event_mgr.hpp"
#include "cdi_server.h"



/***************************************************************************** \
\Definitions								    
\*****************************************************************************/

/* #define TRANSCODER_PRINTOUTS */

namespace MSCPP
{

/* Transcoder object */
class TRANSCODER_FILTER : public OUTPUTBUFF_FILTER
{
public:
    static MS_STATUS Init(void);
    static void Term(void);
    static MS_STATUS DeclareMemory(int num_instances);
    TRANSCODER_FILTER(_in_ ITEM            *p_item);
    ~TRANSCODER_FILTER();
    
protected:
    char                m_video_encoder_dev_name[NDS_MAX_DEV_LENGTH];
    char                m_audio_encoder_dev_name[NDS_MAX_DEV_LENGTH];
    int                 m_audio_encoder_fd;
    int                 m_video_encoder_fd;

    /* 
       for transcoding keeping subtitles sync'ed, we have to report each RAI's PTS and its 
       current position in the encoded content. in order to calculate the current position, 
       we keep the first PTS received after start transcoding devices (which implies for seek operation).
       in addition, the current position will be set in DEST_CONTENT_HEADER for further use by dest filter.
    */
    XI64 m_first_pts_after_start_transcoding;
    XI64 m_current_pos_by_time;
    XI64 m_current_tx_pts;
private:
/***************************************************************************** \
  \Private methods
\*****************************************************************************/
    static XLONG  MaxTranscoderOutputBufferSize;
    static XLONG WriteThresholdPercentage;
    /* other private functions */
    static MS_STATUS LoadConfiguration(void);
    static void RegisterDevicesCallback(CDISERVER_NFY_DATA *);
    static void PrepareTranscodingDevicesCallback(CDISERVER_NFY_DATA *p_data);
    static void TerminateTranscodingDevicesCallback(CDISERVER_NFY_DATA *p_data);
    static void StartTranscodingCallback(CDISERVER_NFY_DATA *p_data);
    static void StopTranscodingCallback(CDISERVER_NFY_DATA *p_data);    
    static void FlushOutputDevicesCallbackHandler(CDISERVER_NFY_DATA *p_data);

	static void MuxerEventsCallback(int    fd,
									void  *p_user_data,
									int    events,
									int    monitor_handle);
    static void CDIServerCallback(CDISERVER_NFY_DATA *p_data);	
    virtual void StopOutputDevicesCallbackHandler(CDISERVER_NFY_DATA *p_data);
    static void OutputSetThresholdSubscribeEventsCallback(
		CDISERVER_NFY_DATA *p_data);

    virtual void HandleSetThresholdSubscribeEventsJob(uint32_t job_id, JOB_OPERATION operation);
    
    virtual void HandleResolveTranscoderDevicesJob(uint32_t        job_id, JOB_OPERATION   operation);
	
    virtual void GetOutputBufferStatus(void);
    virtual void OutputBuffReleaseChunk(XULONG bytes_to_release);
    virtual XULONG CalculateBufferSize(void);
    virtual XBOOL HandleJobInternal(uint32_t        job_id,
				    JOB_OPERATION   operation);    
    virtual XBOOL IsDataDiscardedEvent(int events);
    virtual XBOOL IsHighThresholdCrossedEvent(int events);
    virtual XBOOL IsMetadataMonitorOverflow(int events);
    virtual XBOOL IsMetadataMonitorThresholdReached(int events);
    virtual XBOOL IsCdiOutputBufferStatus(CDISERVER_NFY_TYPE type);
    virtual XBOOL IsCdiOutputBufferChunkReleased(CDISERVER_NFY_TYPE type);
    virtual void  HandleDevicesResolved(RESOLVE_DEVICE_RESULT *p_results,
				       int                    num_results);
    virtual void NotifyOutputBufferEventsJobUndone(void);
    
    void HandlePrepareTranscodingDevicesJob(
        uint32_t        job_id,
        JOB_OPERATION   operation);
    void HandleStartTranscodingDevicesJob(
        uint32_t        job_id,
        JOB_OPERATION   operation);

    void HandleTranscodingMetadata(
	_in_  CDISERVER_TRANSCODER_METADATA *p_tx_metadata,
	_out_ XI64                          *p_current_tx_pts,
	_out_ XI64                          *p_current_pos_by_time);

    void ResetPosAndPts();
};
    
};
#endif /* TRANSCODER_H */
