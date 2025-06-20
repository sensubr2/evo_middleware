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
*  Task/Module Name    :  AppStore - Signaling Descriptor Info
*  File Name           :  AppSignallingInfo.java
*  Author              :  Harsha Wardhana / Mazahir Andaleeb
*  Originated          :  Harsha Wardhana / Mazahir Andaleeb
*
******************************************************************************/

package com.nds.core.appstore.appinfo;

import com.nds.core.FeatureNotSupportedException;

/**
* <p>
* <code>AppSignallingInfo</code> The class represents the Application signalling related fields.
* The class represents the information related to acquiring and launching the application.
* The fields for Application signalling info corresponds to Application signalling descriptor in PAIT structure.
* </p>
*/
public final class AppSignallingInfo{
//[FEATURE_APPSTORE_START]//
	private ApplicationInfo parentRef;

	private native String natGetDefaultCmdLineParam(int appHandle);
	private native int natGetDefaultPriority(int appHandle);
	private native boolean natGetDefaultServiceBoundFlag(int appHandle);
	private native boolean natGetDefaultCohabitionFlag(int appHandle);
	private native int natGetDefaultVisibility(int appHandle);
	private native int natGetDefaultControlFlag(int appHandle);
	private native String natGetPrivateData(int appHandle, String primaryKey, String secondaryKey);
	private native int natGetNumberOfPrivateData(int appHandle);
	private native int natGetNumServiceSpecificInfos(int appHandle);
//[FEATURE_APPSTORE_END]//
	public static final boolean featureEnabled = true;

	AppSignallingInfo(ApplicationInfo parentRef)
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
	 * Method return a list of service specific parameters for the applicaton
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return list of service specific info objects
	 */
	public AppServiceSpecificInfo[] getServiceSpecificInfo()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			AppServiceSpecificInfo[] appServSpecInfos = null;
			final int numSerSpecInfos = natGetNumServiceSpecificInfos(parentRef.getAppHandle());
			if(numSerSpecInfos != 0)
			{
				appServSpecInfos = new AppServiceSpecificInfo[numSerSpecInfos];
				for(int i =0; i < numSerSpecInfos; i++)
				{
					appServSpecInfos[i] = new AppServiceSpecificInfo(parentRef, i);
				}
			}
			return appServSpecInfos;
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method returns private data specified in PAIT structure.
	 * Private data in PAIT structure should be grouped as two level structure
	 * and can be accessed using two keys. Primary key identifies the first group of
	 * private data and secondary key identifies the actual element for query.
	 *
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @param primaryKey Key identifies the group of name-value pairs
	 * @param secondaryKey	The property for which we need the value
	 * @return private data
	 */
	public String getPrivateData(String primaryKey,String secondaryKey)
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetPrivateData(parentRef.getAppHandle(), primaryKey, secondaryKey);
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method returns number of private data specified in PAIT structure.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 *
	 * @return private data
	 */
	public int getNumberOfPrivateData()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetNumberOfPrivateData(parentRef.getAppHandle());
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method returns Application transport info that gives information as
	 * to how to acquire files.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return	Instance of Application transport info
	 */
	public AppTransportInfo getAppTransportInfo()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return new AppTransportInfo(parentRef);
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
	 * @return -{@link AppServiceSpecificInfo#CONTROL_AUTO_START} application is
	 *         to be auto started after tuning to service, {@link AppServiceSpecificInfo#CONTROL_PRESENT} If
	 *         application is part of applications available on service.
	 */
	public int getDefaultControlFlag()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			final int controlflag = natGetDefaultControlFlag(parentRef.getAppHandle());
			if(controlflag < AppServiceSpecificInfo.CONTROL_AUTO_START || controlflag > AppServiceSpecificInfo.CONTROL_PRESENT)
			{
				return -1;
			}
			return controlflag;
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method gets deafault application visibility.
	 * 
	 * @throws com.nds.core.FeatureNotSupportedException
	 *             if FEATURE_APPSTORE is not available.
	 * @return -{@link AppServiceSpecificInfo#VISIBILITY_NONE} application is
	 *         not visible , {@link AppServiceSpecificInfo#VISIBILITY_USER} If
	 *         application is visible for listing for user,
	 *         {@link ApplicationInfo#VISIBILITY_APP} for application visible
	 *         for App but not for user.
	 */
	public int getDefaultVisibility() {
		//[FEATURE_APPSTORE_START]//
		if (featureEnabled) {
			return natGetDefaultVisibility(parentRef.getAppHandle());
		} else
		//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method to get the defalut cohabition flag for the applications.The flag indicates if
	 * applicaiton is bound to any of the services.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return defalut cohabition flag for the applications.
	 */
	public boolean getDefaultCohabitionFlag()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetDefaultCohabitionFlag(parentRef.getAppHandle());
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method gets default service bound flag for applications. The flag indicates if
	 * applicaitons are bound to any of the services.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return default service bound flag
	 */
	public boolean getDefaultServiceBoundFlag()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetDefaultServiceBoundFlag(parentRef.getAppHandle());
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method to get the defalut priority for the applications.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return defalut priority for the applications.
	 */
	public int getDefaultPriority()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetDefaultPriority(parentRef.getAppHandle());
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}

	/**
	 * Method to get the defalut command line parameters for launching the application.
	 * @throws com.nds.core.FeatureNotSupportedException if FEATURE_APPSTORE is not available.
	 * @return default command line paramenters
	 */
	public String getDefaultCmdLineParam()
	{
//[FEATURE_APPSTORE_START]//
		if (featureEnabled)
		{
			return natGetDefaultCmdLineParam(parentRef.getAppHandle());
		}
		else
//[FEATURE_APPSTORE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_APPSTORE);
		}
	}
}

