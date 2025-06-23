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
 *  Author              :   Smitha B S                                          *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface for getting Swimlaneitem infromation       *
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
 * SwimlaneItem is the interface to get the details of the each item in a Swimlane.
 * Swimlane contains list of items. Each poster tiled horizontally is known as SwimlaneItem. 
 */
public interface SwimlaneItem
{
    /**
     * SwimlaneItem type is Invalid.
     */
    public static final int ITEM_TYPE_INVALID = 0;

    /**
     * SwimlaneItem type is Most viewed channel.
     */
    public static final int ITEM_TYPE_MVC = 1;

    /**
     * SwimlaneItem type is Most viewed Genre.
     */
    public static final int ITEM_TYPE_MVG = 2;

    /**
     * SwimlaneItem type is Recommendation channel.
     */
    public static final int ITEM_TYPE_RC = 3;
    
     /**
     * SwimlaneItem type is Recommendation Event.
     */
    public static final int ITEM_TYPE_RE = 4;
    
     /**
     * SwimlaneItem type is Promotion.
     */
    public static final int ITEM_TYPE_PROMOTION = 5;

    /**
     * Method returns the type of the swimlaneItem.
     *
     * @return type of the swimlane.
     */
    public int getType();
 
    /**
     * This method returns list of possible SwimlaneItem Item with recommendation data.
     * Method returns the SwimlaneItem Item objects, which contains the data for swimlane
     * item which represent an element of the row.
     *
     * @return SwimlaneItemList
     *                  List of recommendation data and information for an row. 
     * 
     */
    public Asset getSwimlaneItem();


}

