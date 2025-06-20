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
 *  File Name           :  AdManagerImpl.java                                   *
 *  Author              :  Venkata G                                            *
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

//[FEATURE_EPG_ADS_START]//
package com.nds.core.epg.epgads;

import java.util.Vector;

import com.nds.epg.appbase.JNI;
import com.nds.epg.epgads.AdAcquisitionStatusListener;
import com.nds.epg.epgads.AdAsset;
import com.nds.epg.epgads.AdAssetList;
import com.nds.epg.epgads.AdException;
import com.nds.epg.epgads.AdListener;
import com.nds.epg.epgads.AdManager;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.epg.epgads.AdConfig;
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

public class AdManagerImpl extends AdManager {

     /**
      * Handler to AdAcquisition Listener
      */
     private AdAcquisitionHandler adAcquisitionHandler = null;

     /**
      * Handler to notify Autonomous Ad
      */
     private AdHandler adHandler = null;

     private static native int natGetAdAssetByAssetID(int zoneID, AdAsset adAsset);

     private class AdAcquisitionHandler {

        private Vector notifyAdAcquisitionStatusListenerList = null;

        public void notifyAcquisitionStatusChanged(final byte status) {
            ((AdAcquisitionStatusListener) notifyAdAcquisitionStatusListenerList.elementAt(0))
                        .acquisitionStatusChanged(status);
        }

         /**
          * Constructor that constructs AdAcquisitionHandler object
          */
         public AdAcquisitionHandler() {
             notifyAdAcquisitionStatusListenerList = new Vector(0,1);
         }

         /**
          * Method to register the listener for handling GirgitUpdate events.
          */
         public void addListener(final AdAcquisitionStatusListener listener) {
             notifyAdAcquisitionStatusListenerList.addElement(listener);
             natSetAdAcquisitionStatusCallback(this);
        }
     }


     public void startAdAcquisition(final AdAcquisitionStatusListener listener)
                             throws AdException {

        if (listener == null) {
         throw new IllegalArgumentException("");
        }

        if (adAcquisitionHandler == null) {
         adAcquisitionHandler = new AdAcquisitionHandler();
        }

        adAcquisitionHandler.addListener(listener);

        if(natStartAdAcquisition() == JNI.ERROR) {
            throw new AdException(AdException.NOT_ABLE_TO_START_AD_ACQUISITION);
        }
     }

     public AdAsset getAdAsset(final int zoneID) throws AdException {

    	 final AdAsset adAsset = new AdAssetImpl();

        if(natGetAdAsset(zoneID,adAsset) == JNI.ERROR) {
            throw new AdException(AdException.NO_AD_AVAILABLE);
        }
        return adAsset;
    }
	 
   public AdAssetList getAdAssetList(final int zoneID) throws AdException {

	   final AdAssetList adAssetList = new AdAssetListImpl(zoneID);

       return adAssetList;
   }
   
    public void startAdPersistence() throws AdException {
        if(natStartAdPersistence() == JNI.ERROR) {
            throw new AdException(AdException.NO_AD_AVAILABLE);
        }
    }
	
    /**
     * Autonomous Ad Status Handler
     */
    private class AdHandler {
        private Vector notifyAdList = null;

        /**
         * Call back method for the native layer
         *
         * @param zoneID
         */
        public void notifyAd(final int zoneID) {
        	final AdAsset adAsset = new AdAssetImpl();
            if(natGetAdAsset(zoneID,adAsset) != JNI.ERROR) {
                ((AdListener) notifyAdList.elementAt(0)).notifyAd(adAsset);
            }
         }

        /**
         * Default constructor for AdHandler.
         *
         */
        public AdHandler() {
            notifyAdList = new Vector(0, 1);
        }

        public void addAdListener(final AdListener listener) {
            natSetAutoAdCallback(adHandler);
            notifyAdList.addElement(listener);
        }

        public void removeAdListener(final AdListener listener) {
            notifyAdList.removeElement(listener);
            natSetAutoAdCallback(null);
            adHandler = null;
        }
    }

    /**
     * @see Admanager for more information.
     */
    public void addAdListener(final AdListener listener) {
        if(listener == null)
        {
            throw new NullPointerException();
        }
        else if(adHandler != null)
        {
            throw new IllegalArgumentException("Invalid listener object");
        }
        adHandler = new AdHandler();
        adHandler.addAdListener(listener);
    }

    /**
     * @see Admanager for more information.
     */
    public void removeAdListener(final AdListener listener) {
        if(listener == null)
        {
            throw new NullPointerException();
        }
        else if(adHandler == null)
        {
            throw new IllegalArgumentException("Invalid listener object");
        }
        adHandler.removeAdListener(listener);
    }

    public void initializeAdManager() {
        natInitializeAdManager();
    }
	
     public AdAsset getAdAssetByAssetID(final int assetID) throws AdException {

    	 final AdAsset adAsset = new AdAssetImpl();

        if(natGetAdAssetByAssetID(assetID,adAsset) == JNI.ERROR) {
            throw new AdException(AdException.NO_AD_AVAILABLE);
        }
        return adAsset;
    }

    public AdConfig getAdConfig() {
	return ((PersistentStoreManagerImpl) PersistentStoreManager
			.getInstance()).getAdConfig();
    }

    public void setAdConfig(AdConfig adConfig) throws IllegalArgumentException,
			PersistentStoreException {
		((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
				.setAdConfig(adConfig);
    }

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
    public AdAsset getDefaultAdAsset(int zoneID,byte[] link){
    	return new AdAssetImpl(zoneID,link);
    }

     private static native void natSetAdAcquisitionStatusCallback(
                    AdAcquisitionHandler adAcquisitionHandler);

     private static native void natSetAutoAdCallback(AdHandler adHandler);

     private static native int natStartAdAcquisition();

     private static native int natGetAdAsset(int zoneID, AdAsset adAsset);
	 
     private static native int natStartAdPersistence();
     
     private static native void natInitializeAdManager();

}
//[FEATURE_EPG_ADS_END]//

