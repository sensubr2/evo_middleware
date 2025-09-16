/*****************************************************************************\
   Copyright (c) Cisco Limited 2016
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   Cisco Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with Cisco Limited.
   Use of this material without an express licence from Cisco Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.

  ===========================================================================
  \Implementation details:  MediaStreamer transcoding Timing Handler registration

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "item.hpp"
#include "ms_mor.hpp"
using namespace MSCPP;
extern "C"
{

MS_STATUS MS_RegisterTranscodeOutputTimingHandler(
    XCONNECTION xconn,
    MS_TIMING_NOTIFY_FUNC pfn_transcode_timing)
{
    MS_STATUS status = MS_STATUS_OK;
#ifdef ENABLE_TRANSCODING
    return MS_MOR::RegisterTranscodeOutputTimingHandler(xconn, pfn_transcode_timing);
#else
    return MS_STATUS_OK; 
#endif
}

MS_STATUS MS_UnregisterTranscodeOutputTimingHandler(XCONNECTION xconn)
{
    MS_STATUS status = MS_STATUS_OK;
    
#ifdef ENABLE_TRANSCODING
    return MS_MOR::UnregisterTranscodeOutputTimingHandler(xconn);
#else
    return MS_STATUS_OK ;
#endif
}

    
}/*extern "C"*/

