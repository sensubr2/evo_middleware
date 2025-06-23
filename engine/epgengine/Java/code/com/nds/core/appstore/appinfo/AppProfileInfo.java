/*****************************************************************************
*  Copyright (c) 2010  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Java Platform
*  Task/Module Name    :  AppStore - Profile Descriptor Info
*  File Name           :  AppProfileInfo.java
*  Author              :  Harsha Wardhana / Mazahir Andaleeb
*  Originated          :  Harsha Wardhana / Mazahir Andaleeb
*
******************************************************************************/

package com.nds.core.appstore.appinfo;

import com.nds.core.FeatureNotSupportedException;

/**
* <p>
* <code>AppProfileInfo</code> The class represents the Application profile fields.
* It indicates the infrastructure required from STB for application to run.
* The fields for profile info corresponds to application profile descriptor in PAIT structure.
* </p>
*/
public final class AppProfileInfo{
//[FEATURE_APPSTORE_START]//
	private ApplicationInfo parentRef;

	private native boolean natIsVODEnabled(int appHandle);
	private native boolean natIsReturnPathCapable(int appHandle);
	private native boolean natIsHDEnabled(int appHandle);
	private native int natGetColorDepth(int appHandle);
//[FEATURE_APPSTORE_END]//
	public static final boolean featureEnabled = true;

	AppProfileInfo(ApplicationInfo parentRef)
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			this.parentRef = parentRef;
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}
	/**
	 * Method returns if VOD is enabled in STB
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return Flag indicating if VOD is enabled in STB
	 */
	public boolean isVODEnabled()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natIsVODEnabled(parentRef.getAppHandle());
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method returns if return path is enabled in STB
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return Flag indicating if return path is enabled in STB
	 */
	public boolean isReturnPathCapable()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natIsReturnPathCapable(parentRef.getAppHandle());
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method returns if HD graphics is enabled in STB
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return Flag indicating if HD graphics is enabled in STB
	 */
	public boolean isHDEnabled()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natIsHDEnabled(parentRef.getAppHandle());
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method returns color depth supoprted by STB
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return Flag indicating color depth supoprted by STB
	 */

	public int getColorDepth()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetColorDepth(parentRef.getAppHandle());
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}
}

