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
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.cam										*
 *  File Name           :  CAMManager.java      								*
 *  Author              :  Latish Gianchandani									*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with CA module	          			*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   barathirajab  $$Date:   Apr 30 2007 18:36:32  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard.cam;

//[FEATURE_CAM_START]//
import com.nds.core.epg.videoguard.cam.CAMManagerImpl;
//[FEATURE_CAM_END]//
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.core.FeatureNotSupportedException;

/**
 * The CAM Manager <code>CAMManager</code> is responsible for managing the
 * Conditional Access Module(CAM) related features.
 */

public abstract class CAMManager {

	/**
	 * The private class instance based on singleton class design pattern.
	 */
	private static CAMManager instance = null;
	
	public static final boolean featureEnabled = true;

	/**
	 * Method to get the CAMManager instance.
	 * 
	 * @return CAMManager Instance
	 * 
	 */
	public static CAMManager getInstance() {
		//[FEATURE_CAM_START]//
		if (featureEnabled) {
			if (instance == null) {
				instance = new CAMManagerImpl();
			}
			return instance;
		} else
		//[FEATURE_CAM_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_CAM);
		}
	}

	/**
	 * Get the list of CAMs available in the system.
	 * 
	 * @return CAMList
	 * @throws CAMException
	 */
	public abstract CAMList getCAMList() throws CAMException;

	/**
	 * Register to listen for CAM status. CAM status can change when the CAM is
	 * inserted, removed or when the CAM is enabled.
	 * 
	 * @param listener
	 *            <code>CAMStatusListener</code>
	 * @throws InvalidParameterException
	 * @see CAMInfo
	 */
	public abstract void registerCAMStatusListener(CAMStatusListener listener)
			throws InvalidParameterException;

	/**
	 * Deregister the listener for CAM status. CAM status can change when the
	 * CAM is inserted, removed or when the CAM is enabled.
	 * 
	 * @param listener
	 *            <code>CAMStatusListener</code>
	 * @throws InvalidParameterException
	 * @see CAMInfo
	 */
	public abstract void deRegisterCAMStatusListener(CAMStatusListener listener)
			throws InvalidParameterException;

	/**
	 * Register to listen for CAM related Messages. CAM Messages can be of type
	 * Menu, Enquiry or Remove messages.
	 * 
	 * @param listener
	 *            <code>CAMMsgListener</code>
	 * @throws InvalidParameterException
	 * @see CAMMsg
	 */
	public abstract void registerCAMMsgListener(CAMMsgListener listener)
			throws InvalidParameterException;

	/**
	 * Deregister the listener for CAM related messages. CAM Messages can be of
	 * type Menu, Enquiry or Remove messages.
	 * 
	 * @param listener
	 *            <code>CAMMsgListener</code>
	 * @throws InvalidParameterException
	 * @see CAMMsg	 
	 */
	public abstract void deRegisterCAMMsgListener(CAMMsgListener listener)
			throws InvalidParameterException;

	/**
	 * Request the CAM Message for the CAM identified by the specified CAM ID.
	 * This call will result in invoking the method of
	 * <code>CAMMsgListener</code>.
	 * 
	 * @param CAMId
	 *			Could be referred to com.nds.epg.videoguard.cam.CAMInfo#getID()
	 * @throws InvalidParameterException
	 * @throws CAMException
	 */
	public abstract void requestCAMMsg(int CAMId)
			throws InvalidParameterException, CAMException;

	/**
	 * Destroy the CAM Message. This API should be called each time the
	 * application is moving out of a CAM Message Screen.
	 * 
	 * @param message
	 *            <code>CAMMsg</code>
	 * @throws InvalidParameterException
	 * @throws CAMException
	 */
	public abstract void destroyCAMMsg(CAMMsg message)
			throws InvalidParameterException, CAMException;

}
