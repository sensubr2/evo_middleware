/*
  Copyright (C) 2020  : Synamedia Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in Synamedia Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: See CPP file for details.
  ===========================================================================

\*****************************************************************************/

#ifndef DEMUXED_PES_SRC_IF_HPP
#define DEMUXED_PES_SRC_IF_HPP

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */

#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */
#include "ms_types.h"
#ifdef __cplusplus
}
#endif /* __cplusplus */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#ifdef __cplusplus
namespace MSCPP
{

    /* Event Notifications sent to attached PES destinations */
    typedef enum _DEMUXER_EVENT_TYPE
    {
        E_DEMUXER_EVENT_TYPE_DATA_WRITTEN_TO_BUFFER,   /* Some data is written to destination buffer */
        E_DEMUXER_EVENT_TYPE_SRC_REACHED_EDGE_OF_FILE, /* All source data demuxed and written to destination buffer */
        E_DEMUXER_EVENT_TYPE_LAST
    } DEMUXER_EVENT_TYPE;

    /* Callback definition for registered handler */
    typedef void (*DEMUXER_EVENT_NFY_FUNC)(DEMUXER_EVENT_TYPE event_type,
                                       void *p_user_data);

    /* Abstract Interface for modules which can act as PES source to VIDEO_ESP / AUDIO_ESP */
    class DEMUXED_PES_SRC_IF
    {
        public:
        /*===========================================================================*/
            virtual void SetPtsDtsRestampOffset(_in_ uint64_t restamp_offset_pts_units) = 0;
        /*!<
          \Description: Set the offset by which PTS and DTS should be restamped
                        before DEMUXING. Note that this is always a positive
                        value. If the updated PTS range we need is less than
                        actual, this offset will be a large value which results
                        in 33bit wrap to reach needed PTS range.
          \Parameters:
          \ - restamp_offset_pts_units, restamping offset in PTS units (90khz)
          \Returns:
        \*===========================================================================*/

        /*===========================================================================*/
            virtual MS_STATUS AttachPesDest(MS_COMPONENT_TYPE component_type,
                                           THREADSAFE_BUFFER_MGR *p_buff_mgr,
                                           DEMUXER_EVENT_NFY_FUNC p_notify_func,
                                           void *p_user_data) = 0;
        /*!<
          \Description: called by client (such as VIDEO_ESP / AUDIO_ESP) to attach
                        receive PES data.
          \Parameters:
          \ - component_type, component_type of PES which this destination is interested in
          \ - p_buff_mgr    , buffer into which PES data should be filled
          \ - p_notify_func , callback to notify events of interest
          \ - p_user_data   , user_data for p_notify_func
          \Returns: MS_STATUS_OK if successfully attached else MS_STATUS_ERROR
        \*===========================================================================*/
    };

};

#endif /* __cplusplus */

#endif /* DEMUXED_PES_SRC_IF_HPP */

