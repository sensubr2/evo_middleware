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
*  Task/Module Name    :  AppStore - Storage Descriptor Info
*  File Name           :  AppStorageInfo.java
*  Author              :  Harsha Wardhana / Mazahir Andaleeb
*  Originated          :  Harsha Wardhana / Mazahir Andaleeb
*
******************************************************************************/

package com.nds.core.appstore.appinfo;

import com.nds.core.FeatureNotSupportedException;

/**
* <p>
* <code>AppStorageInfo</code> The class represents the Application storage fields.
* The fields for profile info corresponds to application storage descriptor in PAIT structure.
* </p>
*/

public final class AppStorageInfo{
//[FEATURE_APPSTORE_START]//
	private ApplicationInfo parentRef;

	private native boolean natIsStorageRequired(int appHandle);
	private native int natGetApplicationSize(int appHandle);
	private native int natGetStorageLocation(int appHandle);
	private native String natGetExpiryDate(int appHandle);
//[FEATURE_APPSTORE_END]//
	public static final boolean featureEnabled = true;

	/**
	 * constant indication application must be stored in flash memory
	 */
	public static final int STORAGE_FLASH=0;

	/**
	 * constant indication application must be stored in hard disk drive
	 */
	public static final int STORAGE_HDD=1;

	AppStorageInfo(ApplicationInfo parentRef)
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
	 * Method returns if storage is required for the given application.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return flag indicating storage requirement
	 */
	public boolean isStorageRequired()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natIsStorageRequired(parentRef.getAppHandle());
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method returns indicative value for application size.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return application size (Indicative)
	 */
	public int getApplicationSize()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetApplicationSize(parentRef.getAppHandle());
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method return storage location as type enumeration
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return storage location
	 */
	public int getStorageLocation()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetStorageLocation(parentRef.getAppHandle());
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method return expiry date for the application in String.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return expiry date.
	 */
	public String getExpiryDate()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetExpiryDate(parentRef.getAppHandle());
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}
}

