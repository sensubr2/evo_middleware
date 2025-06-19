/********************************************************************************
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
 *  File Name           :  AdAsset.java                                         *
 *  Author              :  Ramanan M                                            *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface for getting ad asset infromation           *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *  $Revision:     $$Author:     $$Date:                                   $    *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.epgads;

import com.nds.epg.appbase.DVBString;

/**
 * AdAsset is the interface to get the details of the Ad Asset.
 */
public interface AdAsset
{
    /**
     * Asset type is Invalid.
     */
    public static final int TYPE_INVALID = 0;

    /**
     * Asset type is Video.
     */
    public static final int TYPE_VIDEO = 1;

    /**
     * Asset type is image.
     */
    public static final int TYPE_IMAGE = 2;

    /**
     * Asset type is Text.
     */
    public static final int TYPE_TEXT = 3;

    /**
     * Asset display is forever.
     */
    public static final int DISPLAY_FOREVER = 0;

    /**
     * Asset display status is display started.
     */
    public static final int DISPLAY_STATUS_STARTED = 1;

    /**
     * Asset display status is display finished.
     */
    public static final int DISPLAY_STATUS_FINISHED = 2;

    /**
     * Method returns the type of the asset.
     *
     * @return type of the asset.
     */
    public int getAssetType();

    /**
     * Method returns an DVBString Object for the text asset.
     * The EPG can get assert text information and emphasis string information
     * in Language which was configured.
     *
     * @return Asset text information as DVBString.
     *
     */
    public DVBString getText();

    /**
     * Method returns an image path from where Asset files can be read.
     *
     * @return String
     *
     */
    public String getImage();

    /**
     * Method returns a video path from where video asset file can be read.
     *
     * @return String
     *
     */
    public String getVideoURL();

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
                throws AdException;

    /**
     * Method returns Zone ID of Ad.
     *
     * @return zone ID
     *
     */
    public int getZoneID();

    /**
     * Method returns display duration of Ad in seconds.
     * 0 - Indicates the display of Ad forever.
     *
     * @return display duration
     *
     */
    public int getDuration();

    /**
     * Method sets the status of ad asset as showed
     *
     * @deprecated please use new method {@link #setDisplayStatus(int displayStatus)}
     */
    public void setAdShowed();

    /**
     * Method returns asset ID of Ad.
     *
     * @return asset ID
     *
     */
    public int getAssetID();

   /**
     * Method returns Campaign ID of Ad.
     *
     * @return Campaign ID
     *
     */
    public int getCampaignID();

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
    public void setDisplayStatus(int displayStatus);

}

