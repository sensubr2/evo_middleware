/********************************************************************************
 *           Copyright (c) 2019       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  Recommendations                                       *
 *  Task/Module Name    :  com.nds.epg.recommendations                           *
 *  File Name           :  PromotionAsset.java                                   *
 *  Author              :   Smitha B S                                			*
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface for getting promotion asset infromation    *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *  $Revision:     $$Author:     $$Date:                                   $    *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.recommendations;


/**
 * RecommendationAsset is the interface to get the details of the promotion Asset.
 */
public interface PromotionAsset extends Asset
{
       
   /**
     * Method returns an image path from where Asset files can be read.
     *
     * @return String
     *
     */
    public String getImage();

   /**
     * Method returns an Link path(URL resource data) used to give navigation
     * information of an Promotion data.
     *
     * @return byte array object
     *
     * @throws RecommendationException
     *                  thrown if there is no Link.
     *
     */
    public byte[] getLink() throws RecommendationException;

    /**
     * Method returns Zone ID of Ad.
     *
     * @return zone ID
     *
     */
    public int getZoneID();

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


}

