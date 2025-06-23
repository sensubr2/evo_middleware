/* ******************************************************************************
 *           Copyright (c) 2009       : NDS - News Digital Systems              *
 *                                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L                       *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                                              *
 *  Project Name        :  NDS Core EPG Engine                                                      *
 *  Task/Module Name    :  com.nds.core.si.event                             *
 *  File Name           :  iGenericEventCategory.java                            *
 *  Author          :  Kalyanasundaram G                                            *
 *  Originated          :                                                   *
 *                                                                                              *
 *  Description     :  Interface to deal with various SI module                 *
 *                  :                                                                   *
 *                                                                                              *
 ********************************************************************************
 *                                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                         *
 *  -------------------------------------------------------         *
 *                                                                  *
 ****************************************************************************** */

package com.nds.core.si.event;

//[FEATURE_IXTV_START]//
/**
 * <p>
 * <code>iGenericEventCategory</code> is an non standard event category class.
 * </p>
 * The Generic event category is the class which provide the non standard category(genre)
 * information of DVB event.
 * <p>
 * The broadcaster can change these values in which case the application is
 * responsibile to map the category as per the broadcasters specification.
 * </p>
 */
public class IGenericEventCategory implements IEventCategory {

    /**
	 * No Category defined in the event.
	 */
	public static final int CATEGORY_NONE 		= 0x00000000;

    /**
     * Event category data
     */
    private int EventCategory               = IGenericEventCategory.CATEGORY_NONE;

    /**
     * Category constructor for the dvb compliant events.
     *
    */
    public IGenericEventCategory ( ) {
        this.EventCategory      = IGenericEventCategory.CATEGORY_NONE;
    }

    /**
     * Category constructor for the dvb compliant events.
     *
     * @param iEventCategory
     *            of the event.
     *
    */
    public IGenericEventCategory (int iEventCategory) {
        this.EventCategory = iEventCategory;
    }

    /**
     * Sets the event category data in the generic event category object.
     * The current configuration limits the value to the integer type value.
     *
     * @param newCategory
     *		the integer category value.
     */
    public void setCategory(int newCategory) {
        this.EventCategory = newCategory;
    }

    /**
     * Returns the event category data from the generic event category object. The current
     * configuration limits the value to the integer type value.
     *
     * @return the integer category value.
     */

    public int getCategory() {
        return this.EventCategory;
    }


}
//[FEATURE_IXTV_END]//


