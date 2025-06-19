/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  VM Engine
*  Task/Module Name    :  com.nds.core.daVinci.VideoFrameTickListener interface
*  File Name           :  VideoFrameTickListener.java
*  Author              :  Alan Mardell
*  Originated          :  Alan Mardell
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   mardella  $$Date:   Mar 18 2005 15:54:36  $
*
******************************************************************************/

package com.nds.core.daVinci;

/**
 * Listener interface for handling video frame tick events
 */
public interface VideoFrameTickListener
{
    /**
     * Invoked when a video frame tick event is received
     *
     * @param   timecode    An integer that is the time code for the current
     *                      video frame that has been extracted from the
     *                      previous gop_header. The 25 least significant bits
     *                      represent the time_code field as defined in
     *                      ISO/IEC 13818-2. The value of this parameter will
     *                      be set to 0xFFFFFFFF if no time code information
     *                      is available.
     */
    public void tick(int timecode);
}
