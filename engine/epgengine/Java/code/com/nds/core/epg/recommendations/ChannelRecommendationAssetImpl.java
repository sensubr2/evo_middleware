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
 *  Project Name        :  Recommendations                                      *
 *  Task/Module Name    :  com.nds.epg.recommendations                          *
 *  File Name           :  ChannelRecommendationAssetImpl.java                  *
 *  Author              :  Smitha B s                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface for getting recommendation asset infromation           *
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

import com.nds.epg.appbase.Locator;
import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.epg.recommendations.RecommendationException;
import com.nds.epg.recommendations.ChannelRecommendationAsset;

/**
 * RecommendationAsset is the interface to get the details of the Recommendation Asset.
 */
public class ChannelRecommendationAssetImpl implements ChannelRecommendationAsset
{
    private Locator locator;
    
    private String imagePath;   
    
    private byte[] link;
    
    public ChannelRecommendationAssetImpl()
    {
        this.imagePath = null;
        this.locator = new DVBServiceLocatorImpl();
        this.link = null;       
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
     * Method to get the locator of the event or service for which event is
     * being raised.
     * 
     * @return {@link Locator}
     */
    public Locator getServiceLocator() {
        return this.locator;
    }

   /**
     * Method returns an Link path(URL resource data) used to give navigation
     * information of an Recommend data.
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
