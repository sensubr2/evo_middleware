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
 *  Task/Module Name    :  com.nds.epg.playercontext                            *
 *  File Name           :  PlayerContextVideoControl.java                       *
 *  Author              :  Ramanan M                                            *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to control video of the context            *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.playercontext;

import java.awt.Dimension;
import java.awt.Point;
import java.awt.Rectangle;

/**
 * <p>
 * The <code>PlayerContextVideoControl</code> provides an interface to control
 * video related functionalities based on the context
 * </p>
 */
public interface PlayerContextVideoControl extends PlayerContextControl {

    /**
     * This field is used to specify the stop mode of video decoding in which
     * the last decoded frame will remain on screen.
     */
    public static final int VIDEO_STOP_MODE_FREEZE = 0;

    /**
     * This field is used to specify the stop mode of video decoding in which
     * the screen will be blanked out.
     */
    public static final int VIDEO_STOP_MODE_BLACK = 1;

    /**
     * This field is used to specify the default stop mode of video decoding,
     * which is dependent on the STB specification.
     */
    public static final int VIDEO_STOP_MODE_DEFAULT = 2;

    /**
     * Enables the video plane of this context.
     * 
     * @throws PlayerContextException
     *             If unable to enable the Video Plane
     */
    public void enableVideoPlane() throws PlayerContextException;

    /**
     * Disable (switch off) the video plane of this context.
     * 
     * @throws PlayerContextException
     *             If unable to disable the Video Plane
     */
    public void disableVideoPlane() throws PlayerContextException;

    /**
     * Return the current activation state of the video plane.
     * 
     * @return <code>true</code> if plane is enabled , <code>false</code>
     *         otherwise.
     */
    public boolean isVideoPlaneEnabled();

    /**
     * Set the size and position of the Video output Window.
     * 
     * @param rectangle
     *            output rectangle.
     * @throws PlayerContextException
     *             if output window was not set
     * @throws NullPointerException
     *             If null object passed
     */
    public void setVideoOutputWindow(Rectangle rectangle)
            throws PlayerContextException;

    /**
     * Set the size and position of the Video output Window.Stores only in local
     * cache.
     * 
     * @param topLeft
     *            Top-left corner of output window.
     * @param outputWindowSize
     *            Size of output window.
     * @throws PlayerContextException
     *             if the window output could not be set.
     * @throws NullPointerException
     *             if any of the parameters are null
     */
    public void setVideoOutputWindow(Point topLeft, Dimension outputWindowSize)
            throws PlayerContextException;

    /**
     * Set the size and position of the Video output Window, and move there in
     * steps: if the output video window is enabled, move the window linearly
     * from the current position towards the specified position and size in the
     * specified number of steps and apply scaling as appropriate. If the output
     * video window is disabled, just set the output window coordinates and
     * size. Stores only in local cache.
     * 
     * @param rectangle
     *            output rectangle.
     * @param steps
     *            number of steps taken to move the window
     * @throws PlayerContextException
     *             if the window output could not be set.
     * @throws NullPointerException
     *             if any of the parameters are null
     * @throws IllegalArgumentException
     *             if the steps is invalid
     */
    public void moveVideoOutputWindow(Rectangle rectangle, int steps)
            throws PlayerContextException;

    /**
     * Set the size and position of the Video output Window, and move there in
     * steps: if the output video window is enabled, move the window linearly
     * from the current position towards the specified position and size in the
     * specified number of steps and apply scaling as appropriate. If the output
     * video window is disabled, just set the output window coordinates and
     * size. Stores only in local cache.
     * 
     * @param topLeft
     *            Top-left corner of output window.
     * @param outputWindowSize
     *            Size of output window.
     * @param steps
     *            number of steps taken to move the window
     * @throws PlayerContextException
     *             if the window output could not be set
     * @throws NullPointerException
     *             if any of the parameters are null
     * @throws IllegalArgumentException
     *             if the steps is invalid
     */
    public void moveVideoOutputWindow(Point topLeft,
            Dimension outputWindowSize, int steps)
            throws PlayerContextException;

    /**
     * This interface sets the video stop mode for the current decoder stream.
     * Video mode will be applied only when the next stream transition is
     * initiated by the application. The video mode is set when the current
     * decoding stream is stopped for the new transition.The next transition
     * request can be for stopping the stream , starting new live or play back.
     * This interface does not support the video mode to be set on disabling PVR
     * functionality request.
     * 
     * @param videoStopMode
     *            video stop mode, either {@link #VIDEO_STOP_MODE_FREEZE},
     *            {@link #VIDEO_STOP_MODE_BLACK} or
     *            {@link #VIDEO_STOP_MODE_DEFAULT}
     * 
     * @throws PlayerContextException
     *             if the video stop mode could not be set
     * @throws IllegalArgumentException
     *             if the videoStopMode is invalid
     */
    public void setVideoStopMode(int videoStopMode)
            throws PlayerContextException;
}
