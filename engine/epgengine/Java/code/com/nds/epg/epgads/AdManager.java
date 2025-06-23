/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  DynamicLite                                          *
 *  Task/Module Name    :  com.nds.epg.epgads                                   *
 *  File Name           :  AdManager.java                                       *
 *  Author              :  Mohan Ramanan                                        *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with EPG Advertisement             *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *                                                                              *
 ****************************************************************************** */

package com.nds.epg.epgads;

import com.nds.core.FeatureNotSupportedException;
//[FEATURE_EPG_ADS_START]//
import com.nds.core.epg.epgads.AdManagerImpl;
//[FEATURE_EPG_ADS_END]//
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * <p>
 * <code>AdManager</code> is the singleton class for managing the EPG
 * advertisements.
 * </p>
 *
 * <p>
 * <code>AdManager</code> will provide the functionality to access the Ad
 * asset to be displayed.
 * <p>
 */
public abstract class AdManager
{
    /**
     * Private static instance of the AdManager.
     */
    private static AdManager _Instance = null;

    public static final boolean featureEnabled = true;

    /**
     * Method returns Singleton AdManager handle for the application.
     * Application can perform AD related functionlities (Ad asset retrieval)
     * using this.
     *
     * @return an Instance of the AdManager.
     */

     public static AdManager getInstance() {
//[FEATURE_EPG_ADS_START]//
            if(featureEnabled) {
                if (_Instance == null) {
                    _Instance = new AdManagerImpl();
                }
                return _Instance;
            } else
//[FEATURE_EPG_ADS_END]//
            {
                throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_EPG_ADS);
            }
        }



  /**
     * Method returns the AD Asset object, which contains the asset information
     * associated with the requested zone id.
     *
     * @return AdAsset
     *                  Ad asset data and information.
     * @throws AdException
     *                  thrown if we are not able to retrieve AD asset.
     */
    public abstract AdAsset getAdAsset(int zoneID) throws AdException;

  /**
     * Method initiates the Dynamic Lite component to start the adc control and
     * asset acquisition. This method should be called in the boot-up.
     * EPG has to block all the keys and functionlities till receive the
     * ready notificaiton from the listener
     *
     * @param listener
     *          is the callback object to notify the asynchronous acquistion
     *          status of the ad.
     * @throws AdException
     *                  thrown if not able to initiate the ad acquistion.
     */
    public abstract void startAdAcquisition(AdAcquisitionStatusListener listener)
                        throws AdException;

    /**
     * Method to add the listener, which notify current Ad to display.
     *
     * @param listener
     *            callback object to notify the current Ad to display.
     *
     * @throws NullPointerException
     *            throw NullPointerException If listener is null.
     *
     * @throws IllegalArgumentException
     *            throw IllegalArgumentException If listener is registered more than once.
     *
     */
    public abstract void addAdListener(AdListener listener)
                        throws NullPointerException, IllegalArgumentException;

    /**
     * Method to remove the listener, not to notify Ad.
     *
     * @param listener
     *            The listener to remove from the list
     *
     * @throws NullPointerException
     *            throw NullPointerException If listener is null.
     *
     * @throws IllegalArgumentException
     *            throw IllegalArgumentException If listener does not exist.
     *
     */
    public abstract void removeAdListener(AdListener listener)
                        throws NullPointerException, IllegalArgumentException;
    
    /**
     * This method returns list of applicable ads for a list ad zone. 
     * Method returns the AD Asset List object, which contains the list of ad assets
     * for the requested zone id.
     *
     * @param zoneID
     *            zoneID of a list ad widget
     * @return AdAssetList
     *                  List of Ad asset data and information. 
     * @throws AdException
     *                  thrown if we are not able to retrieve AD asset List.
     */
    public abstract AdAssetList getAdAssetList(int zoneID) throws AdException;

    /**
     * Method initiates the DynamicLite component to persist the ad data.
     * If there are assets to persist then EPG has to block all the keys and functionalities
     * till it receives the STATUS_PERSISTED from the AdAcquisitionStatusListener.
     * 
     * @throws AdException
     *                  thrown if no ad assets to persist.
     */
    public abstract void startAdPersistence() throws AdException;

    /**
     * Method to initialize the Ad database with the persisted assets. This API
     * has to be called even before the OMP screen is launched in order to get
     * the persisted asset at any point of time. In order to update the
     * database with the assets which are available in carousel,
     * {@link AdManager#startAdAcquisition(AdAcquisitionStatusListener)}has to
     * be called once the signal is locked.<br>
     * 
     * Note: There is a possibility in displaying the expired asset in OMP screen since
     * the acquisition will happen later.
     */
    public abstract void initializeAdManager();

   /**
     * Method returns the AD Asset object, which contains the asset information
     * associated with the requested asset id.
     *
     * @return AdAsset
     *                  Ad asset data and information.
     * @throws AdException
     *                  thrown if we are not able to retrieve AD asset.
     */
    public abstract AdAsset getAdAssetByAssetID(int assetID) throws AdException;
   
   /**
     * Method to return  Ad Config which contains the config information from NVRAM.
     * If it is failed to get the configuration from NVRAM, will return the default values.
     *
     * @return AdConfig
     * 		 Ad config information.<br>
     */
    public abstract AdConfig getAdConfig();

	/**
	 * Method to set the Ad Config which commits the config information into
	 * NVRAM.
	 * 
	 * @param AdConfig
	 *            object which consists of the Configuration related to ADs <br>
	 * @throws IllegalArgumentException
	 *             : If the passed object is null. 
	 * @throws PersistentStoreException : If
	 *             failed to set the configuration into NVRAM,
	 */
	public abstract void setAdConfig(AdConfig adConfig)
			throws IllegalArgumentException, PersistentStoreException;
   
	/**
	 * This method returns the AdAsset object which is initialized with zoneID
	 * and link.
	 * 
	 * @param zoneID
	 *            - Zone Id of the Ad
	 * @param link
	 *            - Link configured in designer for the Ad
	 * @return AdAsset object
	 */
	public abstract AdAsset getDefaultAdAsset(int zoneID, byte[] link);
   
  }


