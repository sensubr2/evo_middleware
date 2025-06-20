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
 *  File Name           :  SwimlaneItemImpl.java                                *
 *  Author              :   Smitha B S                                          *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface for getting Swimlane item infromation      *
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

import com.nds.epg.recommendations.SwimlaneItem;
import com.nds.epg.recommendations.RecommendationException;
import com.nds.epg.recommendations.Asset;
import com.nds.core.epg.recommendations.ChannelRecommendationAssetImpl;
import com.nds.core.epg.recommendations.PromotionAssetImpl;

/**
 * SwimlaneItem is the interface to get the details of the each item in a Swimlane.
 * Swimlane contains list of items. Each poster tiled horizontally is known as SwimlaneItem. 
 */
public class SwimlaneItemImpl implements SwimlaneItem
{
    private Asset asset;
    
    private int type;   
    
    private int id; 
    
    public SwimlaneItemImpl(int type) throws RecommendationException 
    {
        this.id = 0;
        this.type = type;
        
        if(type > SwimlaneItem.ITEM_TYPE_INVALID && type < SwimlaneItem.ITEM_TYPE_RE) {
            asset = new ChannelRecommendationAssetImpl();
        }else if(type == SwimlaneItem.ITEM_TYPE_PROMOTION) {
            asset = new PromotionAssetImpl();
        }else {
            throw new RecommendationException(RecommendationException.NO_INFO_AVAILABLE);
        }           
    }
    
    /**
     * Method returns the type of the swimlaneItem.
     *
     * @return type of the swimlaneItem.
     */
    public int getType() {
        return this.type;
    }
 
    /**
     * This method returns list of possible SwimlaneItem Item with recommendation data.
     * Method returns the SwimlaneItem Item objects, which contains the data for swimlane
     * item which represent an element of the row.
     *
     * @return Asset
     *         List of recommendation data and information for an row. 
     */
    public Asset getSwimlaneItem() {
        return this.asset;
    }
}
//[FEATURE_ONEWAY_RECOMMENDATIONS_END]//
