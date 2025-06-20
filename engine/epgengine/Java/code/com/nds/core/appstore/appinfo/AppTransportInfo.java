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
*  Task/Module Name    :  AppStore - Transport Descriptor Info
*  File Name           :  AppTransportInfo.java
*  Author              :  Harsha Wardhana / Mazahir Andaleeb
*  Originated          :  Harsha Wardhana / Mazahir Andaleeb
*
******************************************************************************/

package com.nds.core.appstore.appinfo;

import com.nds.core.FeatureNotSupportedException;

/**
* <p>
* <code>AppTransportInfo</code> The class represents the Application transport fields.
* Class gives info about application path and acquisition parameters
* The fields for transport info corresponds to application transport descriptor in PAIT structure.
* </p>
*/
public final class AppTransportInfo{
//[FEATURE_APPSTORE_START]//
	private ApplicationInfo parentRef;

	private native int natGetTransportProtocol(int appHandle);
	private native String natGetURI(int appHandle);
	private native String natGetStartObject(int appHandle);
	private native String natGetRootDirectory(int appHandle);
//[FEATURE_APPSTORE_END]//
	public static final boolean featureEnabled = true;

	/**
	 * constant indicating protocol for acquiring the application is HTTP
	 */
	public static final int PROTOCOL_HTTP = 0;

	/**
	 * constant indicating protocol for acquiring the application is DSMCC
	 */
	public static final int PROTOCOL_DSMCC = 1;

	AppTransportInfo(ApplicationInfo parentRef)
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
	 * Method returns a type enumerated protocol for launching/downloading application.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return transport protocol
	 */
	public int getTransportProtocol()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetTransportProtocol(parentRef.getAppHandle());
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method returns URI for application
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return Application URI
	 */
	public String getURI()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetURI(parentRef.getAppHandle());
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method returns start object for application. For html applications, this field
	 * may be redundant.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return application start object
	 */
	public String getStartObject()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetStartObject(parentRef.getAppHandle());
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method gets root directory for the application
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return application root directory
	 */
	public String getRootDirectory()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetRootDirectory(parentRef.getAppHandle());
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method gets absolute root directory path for the application
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return application root directory
	 */
	public String getAbsoluteRootDirectoryPath()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			String rootPath = natGetRootDirectory(parentRef.getAppHandle());
			if(rootPath != null)
			{
				rootPath = rootPath.substring(14, rootPath.length());
			}
			return rootPath;
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}
}

