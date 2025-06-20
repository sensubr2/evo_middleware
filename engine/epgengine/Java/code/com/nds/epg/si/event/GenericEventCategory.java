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
 *  Project Name        :  VMEngine                                                     *
 *  Task/Module Name    :  com.nds.epg.si.event                             *
 *  File Name           :  GenericEventCategory.java                            *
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

package com.nds.epg.si.event;

/**
 * <p>
 * <code>GenericEventCategory</code> is an non standard event category class.
 * </p>
 * The Generic event category is the class which provide the non standard category(genre)
 * information of DVB event.
 * <p>
 * The broadcaster can change these values in which case the application is
 * responsibile to map the category as per the broadcasters specification.
 * </p>
 */
public class GenericEventCategory implements EventCategory {

    /**
	 * No Category defined in the event.
	 */
	public static final int CATEGORY_NONE 		= 0x00000000;
	/**
	 * No Category defined in the event.
	 */
	public static final int CATEGORY_MASK_NONE	= 0x00000000;


    /**
     * Event category data 
     */
    private int eventCategory               = GenericEventCategory.CATEGORY_NONE;

    /**
     * Event category data mask
     */
    private int eventCategoryMask           = GenericEventCategory.CATEGORY_MASK_NONE;


    /**
     * Category constructor for the dvb compliant events.
     * 
    */
    public GenericEventCategory ( ) {
        this.eventCategory      = GenericEventCategory.CATEGORY_NONE;
        this.eventCategoryMask  = GenericEventCategory.CATEGORY_MASK_NONE;
    }
    
    /**
     * Category constructor for the dvb compliant events.
     * 
     * @param category
     *            of the event.
     * @param eventCategoryMask
     *            of the event category mask.
     *
    */
    public GenericEventCategory (int eventCategory, int eventCategoryMask) {
        this.eventCategory = eventCategory;
		this.eventCategoryMask = eventCategoryMask;
    }

    /**
     * Sets the event category data in the generic event category object. 
     * The current configuration limits the value to the integer type value.
     * 
     * @param newCategory
     *		the integer category value.
     */
    public void setCategory(int newCategory) {
        this.eventCategory = newCategory;
    }

    /**
     * Returns the event category data from the generic event category object. The current
     * configuration limits the value to the integer type value.
     * 
     * @return the integer category value.
     */

    public int getCategory() {
        return (this.eventCategory);
    }

    /**
     * Sets the mask in the generic event category object. The current configuration
     * limits the value to the integer type value.
     * 
     * @param eventCategoryFilterMask
     *          the event category mask value.
     */
    public void setCategoryMask(int eventCategoryFilterMask) {
        this.eventCategoryMask = eventCategoryFilterMask;
    }

    /**
     * Returns the mask from the generic event category object. The current
     * configuration limits the value to the integer type value.
     * 
     * @return the event category mask value.
     */
    public int getCategoryMask(){
        return (this.eventCategoryMask);
    }
}


