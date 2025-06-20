/* ***************************************************************************
 *  Copyright (c) 2003  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VMEngine
 *  Task/Module Name    :  com.nds.core.daVinci.XtreamPlay object implementation
 *  File Name           :  XtreamPlay.java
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
 * This class provides interfaces for triggering video frame tick events;
 * installing a video frame tick listener and acquiring PCR data.
 */
public final class XtreamPlay {
	/*
	 * IMPORTANT: DO NOT CHANGE THE ORDER OF THESE STATIC CLASS FIELDS AS THE
	 * NATIVE CODE RELIES ON THIS TO ACCESS THE FIELDS NAMED RETURN*. STATIC
	 * CLASS OBJECT FIELDS WILL ALWAYS APPEAR BEFORE ANY OTHER STATIC CLASS
	 * FIELD TYPES IN THE ACCESS STRUCTURE USED BY NATIVE CODE REGARDLESS OF THE
	 * ORDERING OF FIELDS HERE. HOWEVER THE ORDERING HERE REFLECTS THE ACTUAL
	 * LAYOUT IN THE NATIVE STRUCTURE.
	 */
	private static VideoFrameTickListener eventListener = null;
	private static EventHandler handler = null;

	private static int nativeInt;

	private static native void setCallback(EventHandler e);

	private static native void natVideoFrameTickListener(EventHandler e);

	private static native boolean enableFrameTick(boolean flag);

	private static native int frameTickReceived();

	/***********************************************/
	/**** Start of video tick handler mechanism ****/
	/***********************************************/
	static class EventHandler {
		/*
		 * This method must be the first method in this class to enable the
		 * event handling mechanism to work.
		 */
		void videoFrameTick(int timecode) {
			if (eventListener != null) {
				eventListener.tick(timecode);
			}
		}

		/*
		 * Empty constructor just to keep the magic event handling mechanism
		 * working - otherwise we cannot invoke the method above from native
		 */
		EventHandler() {
			/* Default Constructor */
		}

		protected void finalize() {
			natVideoFrameTickListener(this);
		}
	}

	/**
	 * Install a listener to handle video frame tick events
	 * 
	 * @param listener
	 *            Listener to install
	 * 
	 * @return <CODE>true</CODE> if this listener replaces a previously
	 *         installed listener or <CODE>false</CODE> otherwise
	 */
	public static boolean installVideoTickHandler(
			VideoFrameTickListener listener) {
		boolean rc = false;

		if (eventListener != null) {
			rc = true;
		}

		if (listener == null) {
			/* Remove the Handler from Native */
			setCallback(null);
			handler = null;
		} else {
			/* Register the Handler in Native */
			if (handler == null) {
				handler = new EventHandler();
				setCallback(handler);
			}
		}

		eventListener = listener;

		return rc;
	}

	/*********************************************/
	/**** End of video tick handler mechanism ****/
	/*********************************************/

	/**
	 * Enable/disable video frame tick events. The iApp need to guarantee that
	 * if these are enabled, that when closing down, that these are disabled
	 * otherwise this will cause EPG problems.
	 * 
	 * @param flag
	 *            Boolean flag indicating whether to enable video frame tick
	 *            events. Set to <code>true</code> to enable or
	 *            <code>false</code> otherwise.
	 * 
	 * @return <code>true</code> if successful or <code>false</code> otherwise.
	 */
	public static boolean enableVideoFrameTicks(boolean flag) {
		return enableFrameTick(flag);
	}

	/**
	 * Called by the iApp to confirm receipt of the frame tick event. calling
	 * this will return the latest time code.
	 * 
	 * @param timecode
	 *            Video frame tick time code
	 * 
	 * @return returns the current timecode.
	 */
	public static int frameTickEventReceived() {
		return frameTickReceived();
	}
}
