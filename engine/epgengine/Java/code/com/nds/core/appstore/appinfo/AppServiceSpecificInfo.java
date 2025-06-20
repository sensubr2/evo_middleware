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
*  Task/Module Name    :  AppStore - Service Specific Descriptor Info
*  File Name           :  AppServiceSpecificInfo.java
*  Author              :  Harsha Wardhana / Mazahir Andaleeb
*  Originated          :  Harsha Wardhana / Mazahir Andaleeb
*
******************************************************************************/

package com.nds.core.appstore.appinfo;

import com.nds.core.FeatureNotSupportedException;

public final class AppServiceSpecificInfo{
//[FEATURE_APPSTORE_START]//
	private int index;
	private ApplicationInfo parentRef;

	private native String natGetCommandLineParameter(int appHandle, int index);
	private native String natGetUri(int appHandle, int index);
	private native int natGetVisibility(int appHandle, int index);
	private native int natGetPriority(int appHandle, int index);
	private native boolean natGetServiceBoundFlag(int appHandle, int index);
	private native boolean natGetCohabitationFlag(int appHandle, int index);
	private native int natGetControlFlag(int appHandle, int index);
//[FEATURE_APPSTORE_END]//
	public static final boolean featureEnabled = true;

	/**
	 * Constant indicating application is invisible.
	 */
	public static final int VISIBILITY_NONE=0;

	/**
	 * Constant indicating application is visible only to application catalog APIs.
	 */
	public static final int VISIBILITY_APP=1;

	/**
	 * Constant indicating application visible for listing for user.
	 */
	public static final int VISIBILITY_USER=3;

	/**
	 * Constant indicating application starts automatically upon tuning to a service
	 */
	public static final int CONTROL_AUTO_START=1;

	/**
	 * Constant indicating application only resident in a service
	 */
	public static final int CONTROL_PRESENT=2;

	AppServiceSpecificInfo(ApplicationInfo parentRef, int index)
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
	 * Method gets command line parameters for launching application in present service.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return command line parameters
	 */
	public String getCommandLineParameter()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetCommandLineParameter(parentRef.getAppHandle(), index);
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method gets application URI.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return application URI
	 */
	public String getUri()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetUri(parentRef.getAppHandle(), index);
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method gets application visibility.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return application visibility
	 */
	public int getVisibility()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetVisibility(parentRef.getAppHandle(), index);
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method gets application priority
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return application priority
	 */
	public int getPriority()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetPriority(parentRef.getAppHandle(), index);
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method gets service bound flag for application. The flag indicates if
	 * applicaiton is bound to any of the services.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return service bound flag
	 */
	public boolean getServiceBoundFlag()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetServiceBoundFlag(parentRef.getAppHandle(), index);
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method gets control flag for application
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return application control flag
	 */
	public int getControlFlag()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetControlFlag(parentRef.getAppHandle(), index);
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method gets cohabitation flag which indicates if application has to be
	 * launched overlaid on EPG.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return cohabitation flag
	 */
	public boolean getCohabitationFlag()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetCohabitationFlag(parentRef.getAppHandle(), index);
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}
}


