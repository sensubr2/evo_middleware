/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  PiP                                                  *
 *  Task/Module Name    :  com.nds.core.epg.playercontext                       *
 *  File Name           :  PlayerContextVideoControlImpl.java                   *
 *  Author              :  Ashwin N                                             *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to control video of the context            *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.core.epg.playercontext;

import java.awt.Dimension;
import java.awt.Point;
import java.awt.Rectangle;

import com.nds.core.util.OperationNotSupportedException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.playercontext.PlayerContextControlType;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.PlayerContextVideoControl;

public class PlayerContextVideoControlImpl implements PlayerContextVideoControl {

    private int contextID;

    protected PlayerContextVideoControlImpl() {
        super();
        contextID = PlayerContextManagerImpl.CONTEXT_ID_INVALID;
    }

    protected PlayerContextVideoControlImpl(final int contextID) {
        this.contextID = contextID;
    }

    public int getType() {
        return PlayerContextControlType.VIDEO;
    }

    public void disableVideoPlane() throws PlayerContextException {
        if (JNI.OK != natEnableVideoPlane(contextID, false)) {
            throw new PlayerContextException(PlayerContextException.SET_FAILED);
        }
    }

    public void enableVideoPlane() throws PlayerContextException {
        if (JNI.OK != natEnableVideoPlane(contextID, true)) {
            throw new PlayerContextException(PlayerContextException.SET_FAILED);
        }
    }

    public boolean isVideoPlaneEnabled() {
        return natIsVideoPlaneEnabled(contextID);
    }

    public void setVideoOutputWindow(final Rectangle rectangle)
            throws PlayerContextException {
        if (rectangle == null) {
            throw new IllegalArgumentException();
        }
        if (JNI.OK != natSetVideoOutputWindow(contextID, rectangle)) {
            throw new PlayerContextException(PlayerContextException.SET_FAILED);
        }
    }

    public void setVideoOutputWindow(final Point topLeft,
            final Dimension outputWindowSize) throws PlayerContextException {
        if ((topLeft == null) || (outputWindowSize == null)) {
            throw new IllegalArgumentException();
        }
        final Rectangle rectangle = new Rectangle(topLeft.x, topLeft.y,
                outputWindowSize.width, outputWindowSize.height);
        this.setVideoOutputWindow(rectangle);
    }

    public void setVideoStopMode(final int videoStopMode)
            throws PlayerContextException {
        throw new OperationNotSupportedException(
                OperationNotSupportedException.VIDEO_CONTROL_OPERATION_NOT_SUPPORTED);

    }

    public void moveVideoOutputWindow(final Rectangle rectangle, final int steps)
            throws PlayerContextException {
        throw new OperationNotSupportedException(
                OperationNotSupportedException.VIDEO_CONTROL_OPERATION_NOT_SUPPORTED);
    }

    public void moveVideoOutputWindow(final Point topLeft,
            final Dimension outputWindowSize, final int steps)
            throws PlayerContextException {
        throw new OperationNotSupportedException(
                OperationNotSupportedException.VIDEO_CONTROL_OPERATION_NOT_SUPPORTED);
    }

    private native int natEnableVideoPlane(int contextID, boolean enable);

    private native boolean natIsVideoPlaneEnabled(int contextID);

    private native int natSetVideoOutputWindow(int contextID,
            Rectangle rectangle);
}
