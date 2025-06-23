/*****************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name     : Krakatoa 2
 *  Task/Module Name : com.nds.core.GraphicObject object
 *  File Name        : GraphicObject.java
 *  Author           : Will Gibson
 *  Originated       : Will Gibson
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $$Author:   amitavam  $$Date:   Aug 25 2006 02:27:36  $
 *
 ******************************************************************************/

package com.nds.core;

import java.awt.Rectangle;

import com.nds.core.daVinci.Canvas;
import com.nds.core.daVinci.Font;

/**
 * <P>
 * The <CODE>GraphicObject</CODE> class allows an application to handle the
 * display of subtitle and fingerprint bitmaps.
 * </P>
 * 
 * <P>
 * Subtitles are disabled by default. Fingerprints are enabled by default.
 * </P>
 */
public final class GraphicObject {
	private static GraphicObjectListener eventListener = null;
	private static EventHandler handler = null;

	/**
	 * Subtitle graphic object type
	 */
	public static final int GO_TYPE_SUBTITLE = 0;

	/**
	 * Fingerprint graphic object type
	 */
	public static final int GO_TYPE_FINGERPRINT = 1;

	/* Native methods */
	private static native void setCallback(EventHandler e);

	private static native int setGOBitmap(Canvas data, int goType);

	private static native int enableGOType(int goType, boolean bEnable);

	private static native void releaseCurrentGO();

	private static native int natSetSubtitleFont(Font subtitleFont);

	private static native boolean natgetFingerprintData(Object obj);

	private static native void natGraphicObjectFinalizer(EventHandler e);

	private static native Canvas natgetActiveGraphicObject();
	/******************************************/
	/**** Start of event handler mechanism ****/
	/******************************************/
	static class EventHandler {
		/*
		 * The goEvent() method must be the first method in this class to enable
		 * the event handling mechanism to work.
		 */
		void goEvent(int eventType, int goType, int x, int y, int width,
				int height, Canvas removeData) {
			/* Use the event listener that has been installed */
			if (eventListener != null) {
				/* Display event */
				if (eventType == 0) {
					try {
						/* Create a new memory Canvas for the bitmap data */
						final Canvas displayData = new Canvas("DYNAMIC_MEMORY",
								0, 0, width, height);

						/* Load the bitmap data into the Canvas */
						final int status = setGOBitmap(displayData, goType);

						if (status == 0) {
                            /* Prevent the Canvas from being garbage collected */
                            com.nds.lang.Persistent.setPersistent(displayData);

							/* Signal the display event */
							eventListener.displayGraphicObject(goType,
									displayData, x, y);
						}
					} catch (OutOfMemoryError e) {
						/*
						 * Need to signal to the native layer that CMM memory
						 * for the current graphic object should be released as
						 * we are unable to display it
						 */
						releaseCurrentGO();
					}
				}
				/* Remove event */
				else if (eventType == 1) {
					/* Signal the remove event */
					eventListener.removeGraphicObject(removeData, x, y);
					/* Allow the Canvas to be garbage collected */
                    com.nds.lang.Persistent.clearPersistent(removeData);

				}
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
			natGraphicObjectFinalizer(this);
		}
	}

	private static void displayPendingFingerprint() {
		final Rectangle rect = new Rectangle();
		final int displayEvent = 0; /* Display event */
		if (natgetFingerprintData(rect)) {
			handler.goEvent(displayEvent, GO_TYPE_FINGERPRINT, rect.x, rect.y,
					rect.width, rect.height, null);
		}
	}

	/**
	 * Register a listener to handle graphic object event notifications.
	 * 
	 * @param l
	 *            Event listener to register
	 * 
	 * @return <CODE>true</CODE> if this listener replaces a previously
	 *         installed listener.
	 */
	public static boolean installGraphicObjectListener(GraphicObjectListener l) {
		final boolean rc = (eventListener != null) ? true : false;
        Canvas graphicObject = null;
		eventListener = l;

		if (l == null) {

			while((graphicObject = natgetActiveGraphicObject())!= null )
			{
			    /* Allow the Canvas to be garbage collected */
                com.nds.lang.Persistent.clearPersistent(graphicObject);
			}
				
			/* Remove the Handler from Native */
			setCallback(null);
			handler = null;
		} else {
			/* Register the Handler in Native */
			if (handler == null) {
				handler = new EventHandler();
				setCallback(handler);
			}
			displayPendingFingerprint();
		}

		return rc;
	}

	/**
	 * Enable/disable event notifications for a given type of graphic object.
	 * 
	 * @param goType
	 *            Type of graphic object. The following types are supported:
	 * 
	 *            {@link #GO_TYPE_SUBTITLE}, {@link #GO_TYPE_FINGERPRINT}
	 * 
	 * @param enable
	 *            A boolean flag that indicates whether to enable event
	 *            notifications for this type of graphic object. This should be
	 *            set to <CODE>true</CODE> to enable notifications.
	 * 
	 * @throws GraphicObjectException
	 *             if an error occurs.
	 */
	public static void enableGraphicObject(int goType, boolean enable) {
		final int status = enableGOType(goType, enable);

		if (status != 0) {
			throw new GraphicObjectException();
		}
	}

	/**
	 * Set the subtitle font at run time
	 * 
	 * @deprecated This is client configured in Engine.
	 * 
	 * @param subtitle
	 *            font object
	 * 
	 * @throws GraphicObjectException
	 *             if an error occurs or if the font type is not Bit map font.
	 *             Note: Only bitmap font could be used for displaying
	 *             subtitles. Please contact the broadcaster or NDS to find the
	 *             list of bitmap fonts supported on your box.
	 */
	public static void setSubtitleFont(Font subtitleFont) {
		final int status = natSetSubtitleFont(subtitleFont);

		if (status != 0) {
			throw new GraphicObjectException(
					"Font type is not supported for subtitles.");
		}
	}

}
