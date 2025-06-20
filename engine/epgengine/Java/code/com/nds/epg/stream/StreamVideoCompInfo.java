/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.stream									*
 *  File Name           :  StreamVideoCompInfo.java    									*
 *  Author              :  Ramanan M	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various Stream module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.stream;

/**
 * <p>
 * StreamVideoCompInfo interface is used to retrive the information about of the
 * currently running (decoded) video.
 * </p>
 * <p>
 * Aspect ratio, frame rate, horz/vert resolution can be retrived from this interface.
 *
 * Before calling this api, we should make sure that the video component is running, i.e decoding has started.
 * </p>
 * <p>
 * All the values are defaultly initialised to -1.
 * </p>
 *
 */
public interface StreamVideoCompInfo {

	/**
	 * Curent running video aspect ratio value
	 */
	public static final int AR_16_9 = 0;

	/**
	 * Curent running video aspect ratio value
	 */
	public static final int AR_4_3 = 1;

	/**
	 * Curent running video Frame Rate value
	 */
	public static final int FR_25HZ = 0;

	/**
	 * Curent running video Frame Rate value
	 */
	public static final int FR_50HZ = 1;

	/**
	 * Curent running video Frame Rate value
	 */
	public static final int FR_30HZ = 2;

	/**
	 * Curent running video Frame Rate value
	 */
	public static final int FR_60HZ = 3;

	/**
	 * Curent running video Frame Rate value
	 */
	public static final int FR_29_97HZ = 4;

	/**
	 * Curent running video Frame Rate value
	 */
	public static final int FR_59_94HZ = 5;

	/**
	 * This method returns the aspect ratio of the current running video.
	 * This value is retrieved from the driver through core.
	 * Once the video start to decode by the driver, the AR value can be retrieved.
	 *
	 * @return An integer representing the aspect ratio.
	 */
	public abstract int getVideoAspectRatio();

	/**
	 * This method returns the horizontal resolution of the current running video.
	 * This value is retrieved from the driver through core.
	 * Once the video start to decode by the driver, this value can be retrieved.
	 *
	 * @return An integer representing the horizantal resolution.
	 */
	public abstract int getVideoHorizResolution ();

	/**
	 * This method returns the vertical resolution of the current running video.
	 * This value is retrieved from the driver through core.
	 * Once the video start to decode by the driver, this value can be retrieved.
	 *
	 * @return An integer representing the vertical resolution.
	 */
	public abstract int getVideoVertResolution ();

	/**
	 * This method returns the frame rate frequency of the current running video.
	 * This value is retrieved from the driver through core.
	 * Once the video start to deceode by the driver, this value can be retrieved.
	 *
	 * @return An integer representing the frame rate frequency.
	 */
	public abstract int getVideoFrameRate ();

	/**
	 * This method returns whether the video line standard of the incoming bit stream is allowed or not.
	 * This value is retrieved from the driver through core.
	 * Once the video start to decode by the driver, this value can be retrieved.
	 *
	 * @return True if line standard is allowed, else returns False.
	 */
	public abstract boolean isLineStandardAllowed ();
}
