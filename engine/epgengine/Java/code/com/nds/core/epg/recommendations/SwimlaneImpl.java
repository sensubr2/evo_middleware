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
 *  File Name           :  SwimlaneImpl.java                                        *
 *  Author              :  Smitha B S                                           *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface for getting Swimlane infromation           *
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

import com.nds.epg.recommendations.Swimlane;
import com.nds.epg.recommendations.SwimlaneItemList;
import com.nds.core.epg.recommendations.SwimlaneItemListImpl;
import com.nds.epg.recommendations.RecommendationException;

/**
 * Swimlane is the interface to get the details of the Swimlane recommendations data.
 * Swimlane is list of similar content recommendations/ promotions in a single row with 
 * posters tiled horizontally. Such a row is known as Swim Lane.
 */
public class SwimlaneImpl implements Swimlane {

    private String title;   
    
    private String titleLanguageCode;   
    
    private int type;   
    
    private int id;
        
    public SwimlaneImpl() 
    {           
        this.title = null;
        this.titleLanguageCode= null;       
        this.type = Swimlane.TYPE_INVALID;
        this.id = 0;
    }   
    
    /**
     * Method returns the type of the swimlane.
     *
     * @return type of the swimlane.
     */
    public int getType() {
        return this.type;
    }
    
    /**   
     * Method returns the title of the swimlane.
     *
     * @return title of the swimlane.
     */
    public String getTitle() {
        return this.title;
    }
    
    /**   
     * Method returns the title language  of the swimlane.
     *
     * @return title language of the swimlane.
     */
    public String getTitleLanguageCode() {
        return this.titleLanguageCode;
    }
    
    /**
     * This method returns list of possible Swimlane Item with recommendation data.
     * Method returns the Swimlane Item objects, which contains the data for swimlane
     * item which represent an element of the row.
     *
     * @return SwimlaneItemList
     *                  List of recommendation data and information for an row.
     * @throws RecommendationException
     *                  thrown if we are not able to recommendation List.    
     */
    public SwimlaneItemList getSwimlaneItemList() throws RecommendationException {
    
        final SwimlaneItemList swimlaneItemList = new SwimlaneItemListImpl(this.id);

        return swimlaneItemList;
    }
}
//[FEATURE_ONEWAY_RECOMMENDATIONS_END]//
