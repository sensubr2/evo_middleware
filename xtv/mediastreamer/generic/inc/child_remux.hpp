/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Remux filter header file

  ===========================================================================
  VSS file:    $Workfile: srcdisk.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef REMUX_H
#define REMUX_H

/* #define REMUX_PRINTOUTS */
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

namespace MSCPP
{

/* Remux object */
class REMUX_FILTER : public OUTPUTBUFF_FILTER
{
public:
    static MS_STATUS Init(void);
    static void Term(void);
    static MS_STATUS DeclareMemory(int num_instances);
    REMUX_FILTER(_in_ ITEM            *p_item);
    ~REMUX_FILTER();

protected:


private:

/*****************************************************************************\
  \Private methods
\*****************************************************************************/
    static XLONG  MaxDemuxOutputBufferSize130;
    static XLONG  MaxDemuxOutputBufferSize188;

    /* other private functions */
    static MS_STATUS LoadConfiguration(void);
    static void PrepareRecordDevicesCallback(CDISERVER_NFY_DATA *p_data);
    static void TerminateRecordDevicesCallback(CDISERVER_NFY_DATA *p_data);
    static void StartRemuxCallback(CDISERVER_NFY_DATA *p_data);
    virtual void StopOutputDevicesCallbackHandler(CDISERVER_NFY_DATA *p_data);    
    static void CDIServerCallback(CDISERVER_NFY_DATA *p_data);
    static void OutputSetThresholdSubscribeEventsCallback(
	CDISERVER_NFY_DATA *p_data);
	virtual void HandleSetThresholdSubscribeEventsJob(uint32_t job_id, JOB_OPERATION operation);
    virtual void GetOutputBufferStatus(void);
    virtual void OutputBuffReleaseChunk(XULONG bytes_to_release);
    virtual XULONG CalculateBufferSize(void);
    virtual XBOOL HandleJobInternal(uint32_t        job_id,
				    JOB_OPERATION   operation);    
    virtual void HandleResolveOutputDevicesJob(uint32_t        job_id,
					       JOB_OPERATION   operation);
/*     virtual void RegisterErrorNfyCb(_in_ void           *p_user_data, */
/* 				    _in_ ERROR_NFY_CB 	 error_cb); */
/*     virtual void SetItemRunningJobs(_in_ ITEM *p_item); */
/*     virtual void GetDeviceParams(_out_ char 	 **p_demux_output_name, */
/* 			 _out_ char      **p_p_address,  */
/* 			 _out_ uint32_t   *p_size, */
/* 			 _out_ DeviceInstance *p_device_instance); */

    virtual XBOOL IsDataDiscardedEvent(int events);
    virtual XBOOL IsHighThresholdCrossedEvent(int events);
	virtual XBOOL IsMetadataMonitorThresholdReached(int events);
	virtual XBOOL IsMetadataMonitorOverflow(int events);
    virtual XBOOL IsCdiOutputBufferStatus(CDISERVER_NFY_TYPE type);
    virtual XBOOL IsCdiOutputBufferChunkReleased(CDISERVER_NFY_TYPE type);
    virtual void HandleDevicesResolved(RESOLVE_DEVICE_RESULT *p_results,
					    int                    num_results);
    virtual void NotifyOutputBufferEventsJobUndone(void);
	static XLONG WriteThresholdPercentage;
};
};
#endif /* REMUX_H */
