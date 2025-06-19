/********************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  GirgitManager                                       	*
 *  Task/Module Name    :  com.nds.core.epg.girgitmanager						*
 *  File Name           :  HouseKeepingActivity.java           					*
 *  Author              :  Venkata G                                          	*
 *  Originated          :									                  	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     	$$Author:     	$$Date:    								$ 	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.core.epg.girgitmanager;

import com.nds.core.epg.resourcepool.ResourcePool;

/**
 *HouseKeepingActivity
 *
 */

public class HouseKeepingActivity {

	/*Girgit Activity list*/
	/**
	 * Resolution change status is notified with this activity ID.
	 */
	public static final int ACTIVITY_RESOLUTION_CHANGE		= 0;

	/**
	 * Language change status is notified with this activity ID.
	 */
	public static final int ACTIVITY_LANGUAGE_CHANGE		= 1;

	/**
	 * Status of handling Pending Updates is notified with this activity ID.
	 */
	public static final int ACTIVITY_HANDLE_PENDING_UPDATES	= 2;

	public static final boolean featureEnabled = true;

	/**
	 * new language
	 */
	private String language;

	/**
	 * housekeeping activity
	 */
	private int activity;

	/**
	 * new resolution
	 */
	private int resolution;
	
	/**
	 * image mirror type
	 */
	private int imageMirrorType;


	/**
	 * Constructs a new HouseKeepingActivity object with the given parameters
	 *
	 * @param activity
	 * @param resolution
	 *
	 *  @throws GirgitException
	 * 				OPERATION_NOT_SUPPORTED -- throws if the activity is not supported by this constructor
	 */
	public HouseKeepingActivity(final int activity, final int resolution) throws GirgitException {

		if(activity != ACTIVITY_RESOLUTION_CHANGE) {
			throw new GirgitException(GirgitException.OPERATION_NOT_SUPPORTED);
		}
		this.activity = activity;
		this.resolution = resolution;
	}

	/**
	 * Constructs a new HouseKeepingActivity object with the given parameters
	 *
	 * @param activity
	 * @param language
	 *
	 *  @throws GirgitException
	 * 				OPERATION_NOT_SUPPORTED -- throws if the activity is not supported by this constructor
	 */
	public HouseKeepingActivity(final int activity, final String language) throws GirgitException {

		if(activity != ACTIVITY_LANGUAGE_CHANGE) {
			throw new GirgitException(GirgitException.OPERATION_NOT_SUPPORTED);
		}
		this.activity = activity;
		this.language = language;
		this.imageMirrorType = ResourcePool.IMAGE_MIRROR_TYPE_NO_MIRROR;		
	}

	/**
	 * Constructs a new HouseKeepingActivity object with the given parameters
	 *
	 * @param activity
	 * @param language
	 *
	 *  @throws GirgitException
	 * 				OPERATION_NOT_SUPPORTED -- throws if the activity is not supported by this constructor
	 */
	public HouseKeepingActivity(final int activity, final String language, final int image_mirror_type) throws GirgitException {

		if(activity != ACTIVITY_LANGUAGE_CHANGE) {
			throw new GirgitException(GirgitException.OPERATION_NOT_SUPPORTED);
		}
		this.activity = activity;
		this.language = language;
		this.imageMirrorType = image_mirror_type;				
	}


	/**
	 * Constructs a new HouseKeepingActivity object with the given parameters
	 *
	 * @param activity
	 * @param language
	 *
	 *  @throws GirgitException
	 * 				OPERATION_NOT_SUPPORTED -- throws if the activity is not supported by this constructor
	 */
	public HouseKeepingActivity(final int activity) throws GirgitException {

		if(activity != ACTIVITY_HANDLE_PENDING_UPDATES) {
			throw new GirgitException(GirgitException.OPERATION_NOT_SUPPORTED);
		}
		this.activity = activity;
	}

	/**
	 * Gets the girgit activity
	 *
	 * @return activity
	 */
	public int getActivity() {
		return this.activity;
	}

	/**
	 * Gets the new resolution
	 *
	 * @return resolution
	 */
	public int getResolution() {
		return this.resolution;
	}

	/**
	 * Gets the new language
	 *
	 * @return language
	 */
	public String getLanguage() {
		return this.language;
	}
}

