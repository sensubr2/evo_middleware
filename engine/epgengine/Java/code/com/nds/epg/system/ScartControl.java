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
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  ScartControlImpl.java                   				*
 *  Author              :  Raghu G                                          	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Allows user to enquire/modify info related to the 	*
 *  						SCART connector.                                 	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * <code> ScartControl </code>Interface to control the SCART connectors.
 * <p>
 * This interface provides APIs to change or retreive the screen format and the
 * video output formats of the SCART connector.
 * </p>
 * <p>
 * NOTE: The application need not perform a set of the ScartControl Object after
 * this operation, as the set is performed directly with the core through this
 * API.
 * </p>
 * 
 */
public interface ScartControl {

	/**
	 * Scart connector screen format disabled
	 */
	public static final int SCREEN_FORMAT_DISABLED = 0;

	/**
	 * Scart connector screen format is of aspect ratio 4:3
	 */
	public static final int SCREEN_FORMAT_4_3 = 1;

	/**
	 * Scart connector screen format is of aspect ratio 16:9
	 */
	public static final int SCREEN_FORMAT_16_9 = 2;

	/**
	 * Device type for the scart connection to the VCR
	 */
	public static final int DEVICE_TYPE_VCR = 0;

	/**
	 * Device type for the scart connection to a TV or Monitor
	 */
	public static final int DEVICE_TYPE_TV = 1;

	/**
	 * Scart connector video output format is composite plus RGB
	 */
	public static final int VIDEO_FORMAT_COMPOSITE_AND_RGB = 0;

	/**
	 * Scart connector video output format is only composite
	 */
	public static final int VIDEO_FORMAT_COMPOSITE_ONLY = 1;

	/**
	 * Scart connector video output format is composite compatible SVHS
	 */
	public static final int VIDEO_FORMAT_COMPOSITE_AND_Y_C = 2;

	/**
	 * Scart connector video output format is SVHS
	 */
	public static final int VIDEO_FORMAT_Y_C = 3;

	/**
	 * Scart control object commit mode immediate.
	 * For each set call, scart control object will be updated in NVRAM
	 * No need to make commit call on the object
	 */
	public static final int COMMIT_MODE_IMMEDIATE = 0;

	/**
	 * Scart control object commit mode deferred.
	 * To update scart control objecct in NVRAM, 
	 * explicit commit call on the object is required
	 */
	public static final int COMMIT_MODE_DEFERRED = 1;


	/**
	 * Gets the current screen format for the SCART connector for the given
	 * device type.
	 * 
	 * @param deviceType
	 *            the scart connector device being queried (DEVICE_TYPE_TV or
	 *            DEVICE_TYPE_VCR)
	 * @return the screen format, either SCREEN_FORMAT_DISABLED,
	 *         SCREEN_FORMAT_4_3 or SCREEN_FORMAT_16_9
	 * @throws InvalidParameterException
	 * 			Invalid device type
	 * @throws ControlException
	 *             If the get operation failed
	 */
	public int getScreenFormat(int deviceType)
			throws InvalidParameterException, ControlException;

	/**
	 * Sets the screen format of the SCART connector for the given device type.
	 * NOTE: The application need not perform a set(commit) of the ScartControl
	 * Object after this operation, as the set is performed directly with the
	 * core through this API.
	 * 
	 * @param deviceType
	 *            the scart connector device that is being modified
	 *            (DEVICE_TYPE_TV or DEVICE_TYPE_VCR)
	 * @param screenFormat
	 *            SCREEN_FORMAT_DISABLED, or SCREEN_FORMAT_4_3 or
	 *            SCREEN_FORMAT_16_9
	 * @throws InvalidParameterException
	 *             If the screenFormat or Device type is invalid
	 * @throws ControlException
	 *             If the set operation failed
	 */
	public void setScreenFormat(int deviceType, int screenFormat)
			throws InvalidParameterException, ControlException;

	/**
	 * Gets the video output format of the scart connector for the given device
	 * type
	 * 
	 * @param deviceType
	 *            the scart connector device being queried (DEVICE_TYPE_TV or
	 *            DEVICE_TYPE_VCR)
	 * @return one of the several possible video formats :
	 *         VIDEO_FORMAT_COMPOSITE_AND_RGB , VIDEO_FORMAT_COMPOSITE_ONLY ,
	 *         VIDEO_FORMAT_COMPOSITE_AND_Y_C or VIDEO_FORMAT_Y_C
	 * @throws InvalidParameterException
	 *             If Device type is invalid
	 * @throws ControlException
	 *             If the get operation failed
	 */
	public int getVideoFormat(int deviceType) throws InvalidParameterException,
			ControlException;

	/**
	 * Sets the video output format of the scart connector to the given video
	 * output format. NOTE: The application need not perform a set(commit) of
	 * the ScartControl Object after this operation, as the set is performed
	 * directly with the core through this API.
	 * 
	 * @param deviceType
	 *            the scart connector device that is being modified
	 *            (DEVICE_TYPE_TV or DEVICE_TYPE_VCR)
	 * @param videoFormat -
	 *            one of the possible video formats :
	 *            VIDEO_FORMAT_COMPOSITE_AND_RGB , VIDEO_FORMAT_COMPOSITE_ONLY ,
	 *            VIDEO_FORMAT_COMPOSITE_AND_Y_C or VIDEO_FORMAT_Y_C
	 * @throws InvalidParameterException
	 * 			Invalid device type
	 * @throws ControlException
	 *             If the set operation failed.
	 */
	public void setVideoFormat(int deviceType, int videoFormat)
			throws InvalidParameterException, ControlException;

	/**
	 * If application wants to store the video/screen formats in the NVRAM 
	 * which has been to ScartControl,they have to call this API. Otherwise 
	 * Engine will not remember the last settings after the Box restarted
	 * @throws PersistentStoreException when storing the data in the 
	 *         NVRAM has failed
	 */
	public void commit() throws PersistentStoreException;
}

