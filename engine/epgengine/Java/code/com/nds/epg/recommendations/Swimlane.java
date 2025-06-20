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
 *  File Name           :  Swimlane.java                                        *
 *  Author              :  Smitha B S                                                     *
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

package com.nds.epg.recommendations;


/**
 * Swimlane is the interface to get the details of the Swimlane recommendations data.
 * Swimlane is list of similar content recommendations/ promotions in a single row with 
 * posters tiled horizontally. Such a row is known as Swim Lane.
 */
public interface Swimlane
{
    /**
     * Swimlane type is Invalid.
     */
    public static final int TYPE_INVALID = 0;

    /**
     * Swimlane type is recommendation.
     */
    public static final int TYPE_RECOMMENDATION = 1;

    /**
     * Swimlane type is Promotion.
     */
    public static final int TYPE_PROMOTIONS = 2;

    /**
     * Method returns the type of the swimlane.
     *
     * @return type of the swimlane.
     */
    public int getType();
    /**   
     * Method returns the title of the swimlane.
     *
     * @return title of the swimlane.
     */
    public String getTitle();

    /**
     * To get Language code for the Title.
     *
     * @return languageCode 
     */
    public String getTitleLanguageCode();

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
    public SwimlaneItemList getSwimlaneItemList() throws RecommendationException;

}

