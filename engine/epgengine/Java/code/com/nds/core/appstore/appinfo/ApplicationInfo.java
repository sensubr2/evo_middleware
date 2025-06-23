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
*  Task/Module Name    :  AppStore - Application Info
*  File Name           :  ApplicationInfo.java
*  Author              :  Harsha Wardhana / Mazahir Andaleeb
*  Originated          :  Harsha Wardhana / Mazahir Andaleeb
*
******************************************************************************/

package com.nds.core.appstore.appinfo;

import java.net.*;
import com.nds.core.FeatureNotSupportedException;

/**
 * <p>
 * <code>ApplicationInfo</code> The class represents the Application related fields.
 * The fields for application info corresponds to application descriptor in PAIT structure.
 * </p>
 */

public class ApplicationInfo{
//[FEATURE_APPSTORE_START]//
	private int nativeHandle;

	private native int natGetProviderID(int nativeHandle);
	private native int natGetType(int nativeHandle);
	private native int natGetAppID(int nativeHandle);
	private native void natIncreaseRefCount(int nativeHandle);
	private native String natGetVersion(int nativeHandle);
	private native String natGetGenre(int nativeHandle);
	private native void natAppInfoFinalizer();
	private native boolean natIsDownloaded(int nativeHandle);
//[FEATURE_APPSTORE_END]//
	public static final boolean featureEnabled = true;


	/*finalize will be invoked automatically on standard Vm*/
	protected void finalize() throws Throwable {
	//[FEATURE_APPSTORE_START]//
		natAppInfoFinalizer();
	//[FEATURE_APPSTORE_END]//
	}
	
	private ApplicationInfo()
	{

	}

	/**
	 * Method used internally by catalog manager to create new instance of
	 * application info using a handle. This public constructor should not be
	 * called by application with improper handle. If done so, may result in
	 * unpredictable behavior.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 *
	 * @param appHandle handle to application info
	 */
	public ApplicationInfo(int appHandle)
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			this.nativeHandle = appHandle;
			natIncreaseRefCount(nativeHandle);
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method used internally by catalog manager to get application info handle.
	 * This method should not be called by application
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 *
	 * @return handle to application info
	 */
	public int getAppHandle()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return this.nativeHandle;
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Application type specifier for Java application
	 */
	public static final int APPTYPE_JAVA=1;

	/**
	 * Application type specifier for HTML application
	 */
	public static final int APPTYPE_HTML=2;

	/**
	 * Application type specifier for EPG. Should not be used by interactive applications.
	 */
	public static final int APPTYPE_UNKNOWN=3;
	
	/**
	 * It indicates the application to be a bundle of only SSL certificates & is used by the browser.
	 */
	public static final int APPTYPE_CERT=9;

	/**
	 * It indicates the application to download a Talking OSD usecases.
	 */
	public static final int APPTYPE_TALKING_OSD=10;

	/**
	 * Method returns instance of app signalling info
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return instance of app signalling info
	 */
	public AppSignallingInfo getAppSignallingInfo()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return new AppSignallingInfo(this);
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method returns instance of app editorial info
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return instance of app editorial info
	 */
	public AppEditorialInfo getAppEditorialInfo()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return new AppEditorialInfo(this);
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method returns instance of app storage info
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return instance of app storage info
	 */
	public AppStorageInfo getAppStorageInfo()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return new AppStorageInfo(this);
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method returns instance of app profile info
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return instance of app profile info
	 */
	public AppProfileInfo getAppProfileInfo()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return new AppProfileInfo(this);
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method gets the application version
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return application version
	 */
	public String getVersion()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetVersion(nativeHandle);
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method gets the application type
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return -{@link ApplicationInfo#APPTYPE_JAVA} application is of
	 *         type java , {@link ApplicationInfo#APPTYPE_HTML} If
	 *         application is of type HTML, {@link ApplicationInfo#APPTYPE_UNKNOWN} for unknown applications.
	 */
	public int getType()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetType(nativeHandle);
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method gets application genre as a string
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return application genre
	 */
	public String getGenre()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetGenre(nativeHandle);
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method gets application provider ID
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return provider ID
	 */
	public int getProviderID()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return (natGetProviderID(nativeHandle));
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method get application ID. App ID and Provider ID pair uniquely identifies an application.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return application ID
	 */
	public int getID()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return (natGetAppID(nativeHandle));
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	* The intended use is to check download status upon getting a 
	* AppDownloadEvent.DOWNLOAD_PARTIAL notification. 
	* Hence it should not be used to see if application is stored in STB 
	* when ApplicationInfo is retrieved from an AppCatalog. 
	* That is, If app info is retrieved from pait.xml, this API might not indicate 
	* that the application is stored on the box.
	*
	* @throws com.nds.core.FeatureNotSupportedException - if FEATURE_APPSTORE is not available.
	* @return 'true' when application download was successful, 'false' otherwise.
	*/
	public boolean isDownloaded()
	{	
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natIsDownloaded(nativeHandle);
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

}

