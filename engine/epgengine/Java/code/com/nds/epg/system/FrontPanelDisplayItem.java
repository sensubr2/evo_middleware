/* ******************************************************************************
 *           Copyright (c) 2009       : NDS - News Digital Systems                      *
 *                                                                                      *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L                       *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.                *
 * without whose prior written permission its contents must not be published,           *
 * adapted or reproduced in any form or disclosed or issued to any third party.         *
 ********************************************************************************
 *                                                                                      *
 *  Project Name            :  VMEngine                                                 *
 *  Task/Module Name        :  com.nds.epg.system                                       *
 *  File Name               :  FrontPanelDisplayItem.java                               *
 *  Author                  :  Pradeep R                                                *
 *  Originated              :                                                           *
 *                                                                                      *
 *  Description             :  Interface to configure an item to be displayed
 *                             on front panel display                                   *
 *                                                                                      *
 ********************************************************************************
 *                                                                                      *
 *  Last Modification  (Ref. PVCS for Modification History)                             *
 *  -------------------------------------------------------                             *
 *                                                                                      *
 ****************************************************************************** */

package com.nds.epg.system;

/**
 * <p>
 * <code>FrontPanelDisplayItem</code> is an interface for configuring a display item
 * to be displayed on front panel display.
 * </p>
 *
 */
public interface FrontPanelDisplayItem {

    /**
     * Invalid property of an item
     */
    public static final int ITEM_PROPERTY_INVALID = 0x00;

    /**
     * Display item of type text
     */
    public static final int ITEM_TYPE_TEXT = 0x01;
    /**
     * Display item of type time
     */
    public static final int ITEM_TYPE_TIME = 0x02;

    /**
     * To set the display type for the item. Currently item types are text and time.
     * By setting the type engine knows what has to be displayed on the front panel
     * for this object. This has to be set before calling setDisplayInfo else
     * setDisplayInfo will throw exception.
     *
     * @param type
     *            {@link com.nds.epg.system.FrontPanelDisplayItem#ITEM_TYPE_TEXT}
     * @return
     *
     */
    public void setType(int type);

    /**
     * To get the display type for the item. Currently the type can be text or time
     * based on what was set using setType API. If not set previously then it returns
     * time as type.
     *
     * @param
     * @return  int
     *              {@link com.nds.epg.system.FrontPanelDisplayItem#ITEM_TYPE_TEXT}
     */
    public int getType();

    /**
     * To set the either display text or time format for the item. If no info given then
     * illegal argument exception is thrown. Setting the type is mandatory before calling
     * this API.If the set type does not match with the type of info given then the
     * same exception is thrown. E.g if type is set as text and time format is passed
     * as info then exception is thrown.
     *
     * @param Object
     *
     * @return
     *
     */
    public void setDisplayInfo(Object info) throws IllegalArgumentException;

    /**
     * To get the display info for the item. It will return the display info object
     * which was set using setDisplayInfo.
     *
     * @param
     *
     * @return  Object
     *
     */
    public Object getDisplayInfo( );

    /**
     * To set the alignment for item on the front panel display. Currently supported alignments are
     * ALIGN_LEFT, ALIGN_CENTRE and ALIGN_RIGHT.
     * By default the alignment type would be ALIGN_RIGHT.
     * For SSD even though this API dosen't make sense, exception is not thrown.
     * The alignment set for SSD wont be taken care when
     * FrontPanelDisplayControl::displayItem is called with alignment set.
     *
     * @param   alignment
     *              {@link com.nds.epg.system.FrontPanelDisplayControl#ALIGN_LEFT}
     * @return
     *
     */
    public void setAlignment(int alignment);

    /**
     * To get the alignment for item on the front panel display. Currently supported alignments are
     * ALIGN_LEFT, ALIGN_CENTRE and ALIGN_RIGHT.
     *
     * @param
     * @return
     *      {@link com.nds.epg.system.FrontPanelDisplayControl#ALIGN_LEFT}
     */
    public int getAlignment();
}
