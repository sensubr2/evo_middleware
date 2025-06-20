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
 *  File Name           :  UpdateInfo.java             							*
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

import com.nds.epg.appbase.JNI;

/**
 * UpdateInfo gives details about an update(DU/ Themeupdate) such as Girgit Action,
 * Update Mode and skin loader object to load /unload the update.
 */

public class UpdateInfo {

	/**
	 * Girgit action to indicate DU load.
	 */
    public static final int GIRGIT_ACTION_LOAD_DU = 0;

    /**
	 * Girgit action to indicate DU remove.
	 */
    public static final int GIRGIT_ACTION_REMOVE_DU = 1;

    /**
	 * Girgit action to indicate Theme Update.
	 */
    public static final int GIRGIT_ACTION_UPDATE_THEME = 2;

    /**
	 * Girgit action to indicate Theme remove.
	 */
    public static final int GIRGIT_ACTION_REMOVE_THEME = 3;

    /**
	 * Girgit action to indicate Change of Theme Index Service.
	 */
    public static final int GIRGIT_ACTION_CHANGE_THEMEIDX_SERVICE = 4;

   /**
	 * Girgit action to indicate LP Update.
	 */
    public static final int GIRGIT_ACTION_LOAD_LANGUAGE_PACK = 7;

    /**
	 * Girgit action to indicate LP remove.
	 */
    public static final int GIRGIT_ACTION_REMOVE_LANGUAGE_PACK = 8;
    
    public static final int GIRGIT_ACTION_LOAD_EPG_UPDATE = 9;
    public static final int GIRGIT_ACTION_REMOVE_EPG_UPDATE = 10;

    /**
	 * Update mode to indicate immediate update.
	 */
    public static final int UPDATE_MODE_FORCED = 0;

    /**
	 * Update mode to indicate update on stand-by or reboot.
	 */
    public static final int UPDATE_MODE_STANDBY_REBOOT = 1;

    /**
	 * Update mode to indicate snooze update.
	 */
    public static final int UPDATE_MODE_SNOOZE = 2;


	private SkinLoader sLoader;

	private int girgitAction;

	private int updateMode;

	UpdateInfo(final int updateHandle) throws GirgitException {

		int ret = JNI.ERROR;

		sLoader = new SkinLoader(updateHandle);

//[FEATURE_GIRGIT_MANAGER_START]//
		ret = natGetUpdateInfo(this);
//[FEATURE_GIRGIT_MANAGER_END]//

		if(ret != JNI.OK) {
			throw new GirgitException(GirgitException.GET_LOADER_FAILED);
		}
	}
    /**
	 * Gets the girgit action of update
	 *
	 * @return  girgit action of update
	 *
	 */
	public int getGirgitAction() {

		return this.girgitAction;
    }

	/**
	 * Gets the Update mode of update
	 *
	 * @return Update mode of the Update
	 *
	 */
	public int getUpdateMode() {

		return this.updateMode;
	}


	/**
	 * Used to change the mode of the update.
	 *
	 * @param updatemode
	 * 				UPDATE_MODE_FORCED/ UPDATE_MODE_SNOOZE / UPDATE_MODE_STANDBY_REBOOT
	 *
	 * @throws GirgitException if input mode is invalid
	 */
	public void setUpdateMode(final int updatemode) throws GirgitException {

		int ret = JNI.ERROR;

//[FEATURE_GIRGIT_MANAGER_START]//
		ret = natSetUpdateMode(updatemode, this.sLoader);
//[FEATURE_GIRGIT_MANAGER_END]//

		if(ret == JNI.OK){
			this.updateMode = updatemode;
		}
		else
		{
			throw new GirgitException(GirgitException.OPERATION_NOT_SUPPORTED);
		}
	}

	/**
	 * Gets the SkinLoader from the UpdateInfo.
	 *
	 * @return SkinLoader {@link com.nds.core.epg.girgitmanager.SkinLoader}
	 *
	 */
	public SkinLoader getLoader() {
		return this.sLoader;
	}

//[FEATURE_GIRGIT_MANAGER_START]//
	private static native int natGetUpdateInfo(UpdateInfo updateInfo);

	private static native int natSetUpdateMode(int updateMode, SkinLoader loader);
//[FEATURE_GIRGIT_MANAGER_END]//
}

