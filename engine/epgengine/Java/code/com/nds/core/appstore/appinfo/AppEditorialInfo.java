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
*  Task/Module Name    :  AppStore - Editorial Descriptor Information
*  File Name           :  AppEditorialInfo.java
*  Author              :  Harsha Wardhana / Mazahir Andaleeb
*  Originated          :  Harsha Wardhana / Mazahir Andaleeb
*
******************************************************************************/

package com.nds.core.appstore.appinfo;

import com.nds.core.FeatureNotSupportedException;

/**
 * <p>
 * <code>AppEditorialInfo</code> The class represents the Application editorial fields.
 * The fields for editorial info corresponds to application editorial descriptor in PAIT structure.
 * </p>
 */

public final class AppEditorialInfo{
//[FEATURE_APPSTORE_START]//
	private ApplicationInfo parentRef;

	private native String natGetName(String langCode, int appHandle);
	private native String natGetDescription(String langCode, int appHandle);
	private native int natGetNumIconInfos(int appHandle);
//[FEATURE_APPSTORE_END]//
	public static final boolean featureEnabled = true;

	private AppEditorialInfo()
	{

	}

	AppEditorialInfo(ApplicationInfo parentRef)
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
	 * Method returns UTF8 string for application name in the language specified using
	 * ISO639 language code.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @param langCode ISO639 language code for application name string
	 * @return name of application
	 */
	public String getName(String langCode)
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetName(langCode, parentRef.getAppHandle());
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method returns UTF8 string for application description in the language specified using
	 * ISO639 language code.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @param langCode ISO639 language code for application Description string
	 * @return Description of application
	 */
	public String getDescription(String langCode)
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetDescription(langCode, parentRef.getAppHandle());
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method returns a list of Icon info as specified in PAIT structure.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return a list of App Icon info
	 */
	public AppIconInfo[] getIconInfo()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			AppIconInfo[] appIconInfos = null;
			final int numIconInfos = natGetNumIconInfos(parentRef.getAppHandle());
			if(numIconInfos != 0)
			{
				appIconInfos = new AppIconInfo[numIconInfos];
				for(int i =0; i < numIconInfos; i++)
				{
					appIconInfos[i] = new AppIconInfo(parentRef, i);
				}
			}
			return appIconInfos;
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}
}


