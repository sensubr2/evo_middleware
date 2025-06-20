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
*  Project Name        :  VMEngine
*  Task/Module Name    :  com.nds.core.ixtv.iXTVEventListener interface
*  File Name           :  PVRPlaybackListener.java
*  Author              :  Alan Mardell
*  Originated          :  Alan Mardell
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   mardella  $$Date:   Mar 18 2005 15:52:38  $
*
******************************************************************************/

package com.nds.core.iXTV;

//[FEATURE_IXTV_START]//
/**
 * Listener interface for handling iXTV events
 */
public interface iXTVEventListener
{
    /**
     * Invoked when the start of the current video clip has been reached
     * during playback.
     * @return  <CODE>true</CODE> if this listener handled the event
     *           or <CODE>false</CODE> otherwise
     */
    public boolean beginOfFile();

    /**
     * Invoked when the end of the current video clip has been reached during
     * playback.
     * @return  <CODE>true</CODE> if this listener handled the event
     *           or <CODE>false</CODE> otherwise
     */
    public boolean endOfFile();

    /**
     * Invoked when there is a change in speed of the video playback.
     * @return  <CODE>true</CODE> if this listener handled the event
     *           or <CODE>false</CODE> otherwise
     */
    public boolean speedUpdate(int speed);

    /**
     * Invoked to update the application of the current position in the
     * playback
     * @return  <CODE>true</CODE> if this listener handled the event
     *           or <CODE>false</CODE> otherwise
     */
    public boolean positionUpdate(int position);
}

//[FEATURE_IXTV_END]//
