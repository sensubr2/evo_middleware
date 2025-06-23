/* ******************************************************************************
 *           Copyright (c) 2012       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name      :  Profile                                            	*
 *  Task/Module Name  :  com.nds.epg.system.profile							    *
 *  File Name         :  ProfileManager.java                   				    *
 *  Author            :  Neema John                                          	*
 *  Originated        :									                  	    *
 *                                                                             	*
 *  Description       :  Allow users to get objects for profiling               *
 *                                                                              *
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:     $$Date:    	                                *
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system.profile;

import com.nds.core.epg.system.profile.ProfileManagerImpl;

/**
 * The <code>ProfileManager</code> is a Singleton class that is the central
 * point for controlling the profiling for various components. It provides with
 * an interface to get the Objects for profiling
 */
public abstract class ProfileManager {

	/**
	 * Instance of ProfileManagerImpl class
	 */
	private static ProfileManager _instance = null;

	protected ProfileManager() {
		/* Default constructor */
	}

	/**
	 * This method creates an instance of the ProfileManager and executes any
	 * internal initialization.
	 * 
	 * @return An Instance of the ProfileManager - subsequent calls to this
	 *         method will return the same instance
	 */
	public static ProfileManager getInstance() {
		if (_instance == null) {
			_instance = new ProfileManagerImpl();
		}
		return _instance;
	}

	/**
	 * Get int array of components which can support profiling.
	 * 
	 * @return An array of integer whose profiling is supported.
	 * 
	 */
	public abstract int[] getSupportedProfiles();

	/**
	 * Get reference to an object of the specific implementation of
	 * {@link Profile} interface(like {@link GraphicsProfile} if 
	 * profileID is {@link Profile#GRAPHICS_PROFILE} or 
	 * {@link VMObjectProfile} if profileID is 
	 * {@link Profile#VM_OBJECT_PROFILE}
	 * 
	 * The specific implementation of {@link Profile} is used to call the
	 * profiling API's essential to profile that component.
	 * 
	 * @param int - profileID
	 * 
	 * @return An implementation of the interface
	 * 
	 * @throws IllegalArgumentException
	 *             If invalid profileID is passed.
	 * 
	 */
	public abstract Profile getProfile(int profileID);

	/**
	 * This method can be used to determine if a particular component is
	 * supporting profiling or not.
	 * 
	 * @param profileID
	 *            like {@link Profile#GRAPHICS_PROFILE}, 
	 *                 {@link Profile#VM_OBJECT_PROFILE}
	 * @return true if component supports profiling, false otherwise
	 */
	public abstract boolean isProfilingSupported(int profileID);

}