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
 *  File Name           :  ChannelRecommendationAsset.java                      *
 *  Author              :  Smitha B S                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface for getting ChannelRecommendation asset infromation           *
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

import com.nds.epg.appbase.Locator;

/**
 * ChannelRecommendationAsset is the interface to get the details of the channel recommendation.
 */
public interface ChannelRecommendationAsset extends Asset
{
    
   /**
     * Method returns an image path from where Asset files can be read.
     *
     * @return String
     *
     */
    public String getImage();
    
    /**
     * Method to get the locator of the service
     * 
     * @return {@link DVBServiceLocator}
     */
    public Locator getServiceLocator();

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
    public byte[] getLink() throws RecommendationException;


}

