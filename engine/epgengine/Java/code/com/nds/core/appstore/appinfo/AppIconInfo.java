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
*  Task/Module Name    :  AppStore - Icon Descriptor Info
*  File Name           :  AppIconInfo.java
*  Author              :  Harsha Wardhana / Mazahir Andaleeb
*  Originated          :  Harsha Wardhana / Mazahir Andaleeb
*
******************************************************************************/

package com.nds.core.appstore.appinfo;

import com.nds.core.FeatureNotSupportedException;
/**
* <p>
* <code>AppIconInfo</code> The class represents the Application icon fields.
* The fields for icon info corresponds to application icon descriptor in PAIT structure.
* </p>
*/

public final class AppIconInfo{
//[FEATURE_APPSTORE_START]//
	private ApplicationInfo parentRef;
	private int index;

	private native int natGetWidth(int appHandle, int index);
	private native int natGetHeight(int appHandle, int index);
	private native String natGetLocation(int appHandle, int index);
//[FEATURE_APPSTORE_END]//
	public static final boolean featureEnabled = true;

	private AppIconInfo()
	{
	}

	AppIconInfo(ApplicationInfo parentRef, int index)
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			this.parentRef = parentRef;
			this.index = index;
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}
	/**
	 * Method returns width of Icon
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return width of icon
	 */
	public int getIconWidth()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return (natGetWidth(parentRef.getAppHandle(), index));
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}
	/**
	 * Method returns height of Icon
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return height of icon
	 */

	public int getIconHeight()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return (natGetHeight(parentRef.getAppHandle(), index));
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method returns location of Icon as specified in PAIT structure
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return location of Icon as specified in PAIT structure
	 */
	public String getIconLocation()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return (natGetLocation(parentRef.getAppHandle(), index));
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}
}

