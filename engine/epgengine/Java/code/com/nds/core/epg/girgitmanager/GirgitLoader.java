/********************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  GirgitManager                                       	*
 *  Task/Module Name    :  com.nds.core.epg.girgitmanager						*
 *  File Name           :  GirgitLoaderImpl.java	                   			*
 *  Author              :  Venkata G                                          	*
 *  Originated          :									                  	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     	$$Author:     	$$Date:    								$ 	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.core.epg.girgitmanager;

import com.nds.core.FeatureNotSupportedException;

/**
 *
 * The interface dictated by GirgitLoader is implemented by Skin,ThemeCatalog
 * and Housekeeping Loaders.Application can trigger a load or unload on this.
 * To abort an already initiated load action, application can call unload on the loader object.
 */

public class GirgitLoader {

	/*Loader Categories*/
	/**
	 * Loader type unknown
	 */
	public static final int LOADER_TYPE_UNKNOWN 		= -1;

	/**
	 * Loader type SKIN
	 */
	public static final int LOADER_TYPE_SKIN 			= 0;

	/**
	 * Loader type THEME CATALOG
	 */
	public static final int LOADER_TYPE_THEME_CATALOG 	= 1;

	/**
	 * Loader type HOUSE KEEPING.
	 */
	public static final int LOADER_TYPE_HOUSE_KEEPING 	= 2;

	/**
	 * Loader type LANGUAGE PACK CATALOG.
	 */
	public static final int LOADER_TYPE_LANGUAGE_PACK_CATALOG = 3;
	
	public static final boolean featureEnabled = true;

	int type;

	int loaderHandle;

	boolean tunerRequired;

	GirgitLoader() {
		//[FEATURE_GIRGIT_MANAGER_START]//
		if (featureEnabled) {
			this.type = LOADER_TYPE_UNKNOWN;
		} else
		//[FEATURE_GIRGIT_MANAGER_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_GIRGIT_MANAGER);
		}
	}

	public int getType() {
		return this.type;
	}

	 /**
	 * Initiate load on a girgit entity
	 *
	 * @return status {@see com.nds.core.epg.girgitmanager.UpdateManager}
	 *
	 * @throws GirgitException
	 * 			OPERATION_FAILED -- if failed to initiate load on the current loader
	 */
	public int load() throws GirgitException {

		final Integer status = new Integer(UpdateManager.STATUS_FAILURE);

//[FEATURE_GIRGIT_MANAGER_START]//
		natLoad(this.loaderHandle,status);
//[FEATURE_GIRGIT_MANAGER_END]//

		if(status.intValue() == UpdateManager.STATUS_FAILURE)
		{
			throw new GirgitException(GirgitException.OPERATION_FAILED);
		}

		return status.intValue();
	}

	 /**
	 * Initiate unload of an already loaded girgit entity
	 *
	 * @return status {@see com.nds.core.epg.girgitmanager.UpdateManager}
	 *
	 * @throws GirgitException
	 * 			OPERATION_FAILED --if failed to initiate unload on the current loader
	 */
	public int unload()throws GirgitException {

		final Integer status = new Integer(UpdateManager.STATUS_FAILURE);

//[FEATURE_GIRGIT_MANAGER_START]//
		natUnLoad(this.loaderHandle,status);
//[FEATURE_GIRGIT_MANAGER_END]//

		if(status.intValue() == UpdateManager.STATUS_FAILURE)
		{
			throw new GirgitException(GirgitException.OPERATION_FAILED);
		}

		return status.intValue();
	 }

	/**
	 * Checks if is tuner required to perform load / unload.
	 *
	 * @return true, if is tuner required else false
	 */
	public boolean isTunerRequired() {
		return this.tunerRequired;
	}

	/**
	 * Generates a unique Handle.
	 *
	 * @return a unique Handle
	 */
	protected int createHandle() {
//[FEATURE_GIRGIT_MANAGER_START]//
		if(featureEnabled){
			return natCreateHandle();
		}else 
//[FEATURE_GIRGIT_MANAGER_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_GIRGIT_MANAGER);
		}
	}

//[FEATURE_GIRGIT_MANAGER_START]//
	private static native void natLoad(int loaderHandle,Integer status);

	private static native void natUnLoad(int loaderHandle,Integer status);

	private static native int natCreateHandle();
//[FEATURE_GIRGIT_MANAGER_END]//
}

