/********************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  DynamicLite                                           	*
 *  Task/Module Name    :  com.nds.epg.epgads									*
 *  File Name           :  AdAssetImpl.java             				            *
 *  Author              :  Venkata G	                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface for getting ad asset infromation			*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     $$Author:     $$Date:                                   $ 	*
 *                                                                             	*
 ********************************************************************************/

//[FEATURE_EPG_ADS_START]//
package com.nds.core.epg.epgads;

import com.nds.epg.epgads.AdException;
import com.nds.epg.epgads.AdAsset;
import com.nds.epg.appbase.DVBString;
import com.nds.core.epg.appbase.DVBStringImpl;

/**
 * AdAsset is the interface to get the details of the Ad Asset.
 */
public class AdAssetImpl implements AdAsset {

    private DVBString text;

    private String imagePath;

    private String videoPath;

    private byte[] link;

    private int assetType;

    private int zoneID;

    private int campaignID;

    private int assetID;

    private int duration;

    public AdAssetImpl()
    {
        this.assetType = AdAsset.TYPE_INVALID;
        this.text = new DVBStringImpl();
        this.imagePath = null;
        this.videoPath = null;
        this.zoneID = 0;
        this.campaignID = 0;
        this.assetID = 0;
        this.link = null;
        this.duration = 0;
    }

	/**
	 * This is constructor in which zoneID and link are initialized with desired
	 * values.
	 * 
	 * @param zoneID
	 * @param link
	 */
	public AdAssetImpl(int zoneID, byte[] link) {
		this.assetType = AdAsset.TYPE_INVALID;
		this.text = new DVBStringImpl();
		this.imagePath = null;
		this.videoPath = null;
		this.zoneID = zoneID;
		this.campaignID = 0;
		this.assetID = 0;
		this.link = link;
		this.duration = 0;
	}

    /** Method returns the type of the asset.
     *
     * @return type of the asset.
     */
    public int getAssetType() {
        return this.assetType;
    }

    /**
     * Method returns an DVBString Object for the text asset.
     * The EPG can get assert text information and emphasis string information
     * in Language which was configured.
     *
     * @return Asset text information as DVBString.
     *
     */
    public DVBString getText() {
        return this.text;
    }

    /**
     * Method returns an image path from where Asset files can be read.
     *
     * @return String
     *
     */
    public String getImage() {
        return this.imagePath;
    }

    /**
     * Method returns a video path from where video asset file can be read.
     *
     * @return String
     *
     */
    public String getVideoURL() {
        return this.videoPath;
    }

    /**
     * Method returns an Link path(URL resource data) used to give navigation
     * information of an Ad.
     *
     * @return byte array object
     *
     * @throws AdException
     *                  thrown if there is no Link.
     *
     */
    public byte[] getLink()
            throws AdException {
        if(this.link == null)
        {
            throw new AdException(AdException.NO_LINK_AVAILABLE);
        }
        return this.link;
    }

    /**
     * Method returns Zone ID of Ad.
     *
     * @return zone ID
     *
     */
    public int getZoneID() {
        return this.zoneID;
    }

    /**
     * Method returns display duration of Ad in seconds.
     * 0 - Indicates the display of Ad forever.
     *
     * @return display duration
     *
     */
    public int getDuration() {
        return this.duration;
    }

    /**
     * Method sets the status of ad asset as showed
     *
     * @deprecated please use new method {@link #setDisplayStatus(int displayStatus)}
     */
    public void setAdShowed() {
        this.setDisplayStatus(DISPLAY_STATUS_FINISHED);
    }

   /**
     * Method returns asset ID of Ad.
     *
     * @return asset ID
     *
     */
    public int getAssetID() {
        return this.assetID;
    }

   /**
     * Method returns Campaign ID of Ad.
     *
     * @return Campaign ID
     *
     */
    public int getCampaignID() {
        return this.campaignID;
    }

    /**
     * Method sets the status of ad asset display.
     *
     * For asset of image and text:
     *   Application can call this API with  parameter
     * {@link AdAsset#DISPLAY_STATUS_FINISHED}<br> directly.
     *
     * For video asset:
     *   After start of playback, this API has to be called with parameter
     * {@link AdAsset#DISPLAY_STATUS_STARTED}<br>,
     *   After playback is finished, this API has to be called with parameter
     * {@link AdAsset#DISPLAY_STATUS_FINISHED}<br>
     *
     * @param displayStatus
     *          {@link AdAsset#DISPLAY_STATUS_STARTED}<br> Or
     *          {@link AdAsset#DISPLAY_STATUS_FINISHED}<br>
     */
    public void setDisplayStatus(int displayStatus) {
        natSetDisplayStatus(this, displayStatus);
    }

    private static native void natSetDisplayStatus(AdAssetImpl adAsset, int displayStatus);
}
//[FEATURE_EPG_ADS_END]//

