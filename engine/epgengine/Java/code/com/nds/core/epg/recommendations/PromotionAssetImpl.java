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
 *  File Name           :  PromotionAssetImpl.java                               *
 *  Author              :  Smitha B S                                            *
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
//[FEATURE_ONEWAY_RECOMMENDATIONS_START]//

package com.nds.core.epg.recommendations;

import com.nds.epg.recommendations.RecommendationException;
import com.nds.epg.recommendations.PromotionAsset;

/**
 * PromotionAsset is the interface to get the details of the promotion Asset.
 */
public class PromotionAssetImpl implements PromotionAsset
{
    private String imagePath;

    private byte[] link;

    private int zoneID;

    private int campaignID;

    private int assetID;


    public PromotionAssetImpl()
    {
        this.imagePath = null;
        this.link = null;
        this.zoneID = 0;
        this.campaignID = 0;
        this.assetID = 0;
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
     * Method returns Zone ID of Ad.
     *
     * @return zone ID
     *
     */
    public int getZoneID() {
        return this.zoneID;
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
     * Method returns an Link path(URL resource data) used to give navigation
     * information of an Promotion data.
     *
     * @return byte array object
     *
     * @throws RecommendationException
     *                  thrown if there is no Link.
     *
     */
    public byte[] getLink() throws RecommendationException {
        if(this.link == null)
        {
            throw new RecommendationException(RecommendationException.NO_LINK_AVAILABLE);
        }
        return this.link;
    }
}
//[FEATURE_ONEWAY_RECOMMENDATIONS_END]//
