/* ****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.system.profile
 *  File Name           :  ProfileManagerImpl.java
 *  Author              :  Neema John
 *  Originated          :
 *  Description         : Allow users to get objects for profiling
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/
package com.nds.core.epg.system.profile;

import com.nds.epg.system.profile.Profile;
import com.nds.epg.system.profile.ProfileManager;

/**
 * Implementation of ProfileManager abstract class
 */

public class ProfileManagerImpl extends ProfileManager {
	private int[] supportedProfiles;

	public ProfileManagerImpl() {
		supportedProfiles = new int[Profile.MAX_PROFILES_SUPPORTED - 1];
	}

	/**
	 * Get int array of profiling components which are enabled.
	 * 
	 * @return An array of integer whose profiling is enabled.
	 * 
	 */
	public int[] getSupportedProfiles() {
		supportedProfiles = natGetSupportedProfiles();
		return supportedProfiles;
	}

	/**
	 * Get reference to an object of the specific implementation of
	 * <code>Profile</code> interface(like GraphicsProfile if profileID is
	 * Profile.GRAPHICS_PROFILE or Profile.VM_OBJECT_PROFILE).
	 * 
	 * The specific implementation of <code>Profile</code> is used to call the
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

	public Profile getProfile(final int profileID) throws IllegalArgumentException {

		Profile newProfile = null;

		switch (profileID) {
		case Profile.GRAPHICS_PROFILE:
			newProfile = new GraphicsProfileImpl();
			break;
		case Profile.VM_OBJECT_PROFILE:
			newProfile = VMObjectProfileImpl.getInstance();
			break;
		default:
			throw new IllegalArgumentException("Invalid Profile ID");
		}

		return newProfile;
	}

	/**
	 * This method can be used to determine if a particular component is
	 * supporting profiling or not.
	 * 
	 * @param profileID
	 *            like Profile.GRAPHICS_PROFILE,
	 *                 Profile.VM_OBJECT_PROFILE
	 * @return true if component supports profiling, false otherwise
	 */

	public boolean isProfilingSupported(final int profileID) {
		boolean isprofileSupported = false;
		final int[] supportedProfiles = ProfileManager.getInstance()
				.getSupportedProfiles();
		for (int profileIndex = 0; profileIndex < (Profile.MAX_PROFILES_SUPPORTED - 1); profileIndex++) {
			if (profileID == supportedProfiles[profileIndex]) {
				isprofileSupported = true;
				break;
			}
		}
		return isprofileSupported;
	}

	/*
	 * **************** Native functions ****************
	 */

	private static native int[] natGetSupportedProfiles();

}