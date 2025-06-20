/********************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.girgit									*
 *  File Name           :  DuControl.java             				            *
 *  Author              :  Arunkumar C                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface for targeting dynamic updates				*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     $$Author:     $$Date:                                   $ 	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.epg.girgit;

import java.net.URL;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.ServiceLocator;

/**
 * DUcontrol is the interface to check for update,get the update mode
 * and the DU service reference.
 */
public interface DuControl
{
	/**
	 * Update mode to indicate immediate update.
	 */
    public static final int UPDATE_MODE_FORCED = 0;
    /**
	 * Update mode to indicate update on stand-by or reboot.
	 */
    public static final int UPDATE_MODE_STANDBY_REBOOT = 1;
    /**
	 * Update mode to indicate update on user preference.
	 */
    public static final int UPDATE_MODE_USER_PREFERENCE = 2;

    /**
	 * Girgit action to indicate DU load.
	 */
    public static final int GIRGIT_ACTION_LOAD_DU = 0;

    /**
	 * Girgit action to indicate DU removal.
	 */
    public static final int GIRGIT_ACTION_REMOVE_DU = 1;

    /**
	 * Girgit action to indicate Theme load.
	 */
    public static final int GIRGIT_ACTION_LOAD_THEME = 2;

    /**
	 * Girgit action to indicate Theme removal.
	 */
    public static final int GIRGIT_ACTION_REMOVE_THEME = 3;
    
    /**
	 * Status to indicate that DU is loaded successfully.
	 */
    public static final int GIRGIT_STATUS_DU_LOADED = 0;
    
    /**
	 * Status to indicate that DU is persisted to FFS.
	 */
    public static final int GIRGIT_STATUS_DU_PERSISTED = 1;
    
    /**
	 * Status to indicate that DU is removed from FFS.
	 */
    public static final int GIRGIT_STATUS_DU_REMOVED = 2;
    
    /**
	 * Status to indicate that DU could not be loaded successfully.
	 */
    public static final int GIRGIT_STATUS_DU_LOAD_FAILED = 3;
    
	/**
	 * Method returns a boolean value to indicate
     * whether an update is available or not.
	 * 
	 * @param
	 * @return a boolean value to indicate
     * whether an update is available or not.	 
	 */
    public boolean isUpdateable();
    /**
	 * Method returns the tuning mode from the EMM.
	 *
	 * @param
	 * @return the update mode from the EMM.	
	 */
    public int getDUUpdateMode();

    /**
	 * Method returns the girgit action from the EMM.
	 *
	 * @param
	 * @return the girgit action from the EMM.	 
	 */
    public int getGirgitActionType();
    
     /**
     * Method returns the DU service reference for tuning to the service
     * and getting the update.
     *     
     * @return ServiceLocator
     *                  Service locator to tune to the DU service.    
     * @throws GirgitException
     *                  thrown if we are not able to retrieve service reference. 
     */
    public ServiceLocator getDUServRef() throws GirgitException;


     /**
     * Method returns an URL Object from where DU files can be read.
     * Incase of Service bound DU, refer to
     * {@link com.nds.core.ServiceSelection} class for DVB URL format.
     * In case of service unbound DU, the URI could be
     * HTTP://duFileInfo (or) DSMCC://duFileInfo.
     *
	 * @return uri
	 *            an URL object.
	 *
     * @throws GirgitException
     *                  thrown if we are not able to retrieve URL info.
     */
	public URL getURL() throws GirgitException;

	/**
     * Method updates the DU config version in NVRAM.Application calls 
     * this method after successfully loading the DU data.     
     *         
     * @throws GirgitException
     *                  thrown if DU config version could not be
     *                  written to NVRAM. 
     */
	public void updateCurrCfgVer() throws GirgitException;


    
    /* Method resets the DU configuration version and DU diagnostics in NVRAM to default values.  
    *
    * @throws GirgitException
    *                  thrown if DU configuration version / DU diagnostics could not be reset in NVRAM.
    *
    */
    public void resetCurrCfgVer() throws GirgitException;


    /**
     * Method sets the Girgit Id(GID). EPG on reading the cfg.bin from Flash has to set the
     * GID with Engine. Engine on receiving a DU EMM compares the GID set by EPG with
     * the GID in the EMM. If the GID matches, Engine proceeds with the cfg version and girgit
     * action comparison. If the GID does not match, Engine discards the incoming EMM.
     *
     * @throws InvalidParameterException
     *                  thrown if Girgit Id is invalid.
     */
    public void setGirgitId(int girgitProjId, int girgitProjVer) throws InvalidParameterException;

	/**
     * @deprecated Please use new method {@link com.nds.epg.xtvsi.rcm.ResourceConflictManager#isTunerAvailable(int, int)
     * Method returns TRUE if there is atleast one tuner available
     * for a period of time deemed sufficient by the application to load DU data.
     * 
     * @param  int
     * 					estimated time for loading DU data.
     * @return boolean
     *                  TRUE if application can load DU data now.    
     * @throws InvalidParameterException
     *                  thrown if input time is invalid. 
     */
	public boolean isTunerAvailable(int seconds)
			throws InvalidParameterException;
    
    /**
	 * @deprecated Please use new method {@link com.nds.epg.xtvsi.rcm.ResourceConflictManager#getNextAvailableTunerSlot(int, int)
	 * Method checks if there is atleast one tuner free for the estimated period
	 * of time and returns the least among the end times of the events blocking
	 * the tuners for recording in this time slot. Application should still call
	 * isTunerAvailable() before tuning to DU service.
     * 
	 * @param int estimated time for loading DU data.
	 * @return int nearest time for attempting DU data load.
     * @throws InvalidParameterException
     *                  thrown if input time is invalid. 
     */
	public int getNextAvailableTunerSlot(int seconds)
			throws InvalidParameterException;

    /**
	 * Method to notify current status of Dynamic Update status to Engine.
	 * Engine maintains the state and makes necessary changes in NVRAM, in order
	 * to process subsequent DU EMMs accordingly.
	 * 
	 * @param duStatus
	 *            Current status of Dynamic Updates. Status can be any of
	 *            {@link #GIRGIT_STATUS_DU_LOADED},
	 *            {@link #GIRGIT_STATUS_DU_PERSISTED},
	 *            {@link #GIRGIT_STATUS_DU_REMOVED} and
	 *            {@link #GIRGIT_STATUS_DU_LOAD_FAILED}.
	 * @throws IllegalArgumentException
	 *				thrown if the method is called with a wrong status as input. 
	 * @throws GirgitException
	 *				thrown if the status could not be written to NVRAM.
	 */
    public void setCurrentStatus(int duStatus) throws IllegalArgumentException, GirgitException;
	
}

