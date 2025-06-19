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
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  com.nds.core.VideoPlane  object implementation
*  File Name           :  VideoPlane .java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   hallc  $$Date:   Sep 30 2004 14:06:28  $
*
******************************************************************************/

package com.nds.core;

import java.awt.Point;
import java.awt.Dimension;
import java.awt.Rectangle;

/**
 * Low level access to the video plane within the STB. 
 */

public
class VideoPlane
{

    /**
     * Native routine to change activation state 
     */
    private static native void changeState( boolean enable );

    /**
     * Native routine to get the current state of the video plane
     */
    private static native boolean natGetVideoPlaneState();
    /**
     * Enable the video plane.
     */
    public static 
    void enable()
    {
        changeState(true);
    }
    
    /**
     * Disable (switch off) the video plane.
     */
    public static
    void disable()
    {
        changeState(false);
    }
    
    /**
     * Return the current active state of the video plane.
     * @return
     *		<code>true</code> if the  video plane is enabled.
     *		<code>false</code> if the  video plane is disabled.
     */
    public static
    boolean isEnabled()
    {
        return natGetVideoPlaneState();
    }
    
	/**
	 * Switch the activate state of the video plane.
	 * 
	 * @param newState
	 *            <code>true</code> to enable the plane, <code>false</code> to
	 *            disable it.
	 */
	public static void enable(boolean newState) {
		if (newState) {
			enable();
		} else {
			disable();
		}
	}

    /**
     * Set the size and position of the Video output Window.
     * 
     * @param   x       horizontal value of top left corner of output window in pixels
     * @param   y       vertical value of top left corner of output window in pixels
     * @param   w       width of output window in pixels
     * @param   h       height of output window in pixels
     *
     * @return  <code>true</code> if the Window position is valid and output is set, <code>false</code> if the window output could not be set.
     */
    public static native
    boolean setVideoOutputWindow( int x, int y, int w, int h );

    /**
     * Set the size and position of the Video output Window.
     *
     * @param   r       output rectangle.
     *
     * @return  <code>true</code> if the Window position is valid and output is set, <code>false</code> if the window output could not be set.
     */
    public static
    boolean setVideoOutputWindow( Rectangle r )
    {
        return setVideoOutputWindow( r.x, r.y, r.width, r.height);
    }

    /**
     * Set the size and position of the Video output Window.
     *
     * @param   p       Top-left corner of output window.
     * @param   d       Size of output window.
     *
     * @return  <code>true</code> if the Window position is valid and output is set, <code>false</code> if the window output could not be set.
     */
    public static
    boolean setVideoOutputWindow( Point p, Dimension d )
    {
        return setVideoOutputWindow( p.x, p.y, d.width, d.height );
    }

    /**
     * Set the size and position of the Video output Window, and move there in steps:
     * if the output video window is enabled, move the window linearly from the current
     * position towards the specified position and size in the specified number of steps
     * and apply scaling as appropriate.  If the output video window is disabled, just
     * set the output window coordinates and size.
     *
     * If width and height are 0, the window will be full-screen.
     * 
     * @param   x       horizontal value of top left corner of output window in pixels
     * @param   y       vertical value of top left corner of output window in pixels
     * @param   w       width of output window in pixels
     * @param   h       height of output window in pixels
     * @param   steps   number of steps taken to move the window
     *
     * @return  <code>true</code> if the Window position is valid and output is set, <code>false</code> if the window output could not be set.
     */
    public static native
    boolean moveVideoOutputWindow( int x, int y, int w, int h, int steps );

    /**
     * Set the size and position of the Video output Window, and move there in steps:
     * if the output video window is enabled, move the window linearly from the current
     * position towards the specified position and size in the specified number of steps
     * and apply scaling as appropriate.  If the output video window is disabled, just
     * set the output window coordinates and size.
     *
     * If width and height are 0, the window will be full-screen.
     *
     * @param   r       output rectangle.
     * @param   steps   number of steps taken to move the window
     *
     * @return  <code>true</code> if the Window position is valid and output is set, <code>false</code> if the window output could not be set.
     */
    public static
    boolean moveVideoOutputWindow( Rectangle r, int steps )
    {
        return moveVideoOutputWindow( r.x, r.y, r.width, r.height, steps);
    }

    /**
     * Set the size and position of the Video output Window, and move there in steps:
     * if the output video window is enabled, move the window linearly from the current
     * position towards the specified position and size in the specified number of steps
     * and apply scaling as appropriate.  If the output video window is disabled, just
     * set the output window coordinates and size.
     *
     * If width and height are 0, the window will be full-screen.
     *
     * @param   p       Top-left corner of output window.
     * @param   d       Size of output window.
     * @param   steps   number of steps taken to move the window
     *
     * @return  <code>true</code> if the Window position is valid and output is set, <code>false</code> if the window output could not be set.
     */
    public static
    boolean moveVideoOutputWindow( Point p, Dimension d, int steps )
    {
        return moveVideoOutputWindow( p.x, p.y, d.width, d.height, steps );
    }

    /**
     * Set the video output window to be full screen.
     * @return  <code>true</code> if the output window is set to full screen, <code>false</code> if the output window could not be set to full screen.
     */
    public static native
    boolean setVideoOutputWindowFullScreen();

    /**
     * Set the video input window.
     *
     * <p>All parameters are input as a percentage of the size of the incoming video,
     * using the range 0 (0%) to 32768 (100%). For Fusion: the range is 0 (0%) to 32767 (100%).</p>
     * <p>As an example, the screen can be divided into 4 equal sections as follows:<p>
     * <pre>
     *  1  |  3
     * ---------
     *  2  |  4
     * area   panX   panY   horiz   vert
     *   1  =    0      0   16384   16384
     *   2  =    0  16384   16384   16384
     *   3  =16384      0   16384   16384
     *   4  =16384  16384   16384   16384
     * </pre>
     * @param   panX    horizontal point in the incoming video which corresponds to the top left hand corner of the area to be displayed.
     * @param   panY    vertical point in the incoming video which corresponds to the top left hand corner of the area to be displayed.
     * @param   horiz   width of area to be displayed 
     * @param   vert    height of area to be displayed
     * @return  <code>true</code> if the window can be set, <code>false</code> if it cannot.
     */
    public static native
    boolean setVideoInputWindow( int panX, int panY, int horiz, int vert );

    /**
     * Set the video input window to use all available video data.
     */
    public static
    void setVideoInputFullSource()
    {
        setVideoInputWindowFullScreen();
    }


    private static native boolean setVideoInputWindowFullScreen();
}

 
 
