/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.si.event									*
 *  File Name           :  EventCategory.java            						*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.2  $$Author:   raghug  $$Date:   Apr 26 2006 18:35:38  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si.event;

/**
 * The Event Category provides an interface to the broadcaster's event
 * catategory. The broadcaster can define their own event category , in which
 * case the application is responsibile to map the category based on the
 * broadcaster specification.
 * </p>
 */
public interface EventCategory {
	/**
	 * Returns the category data from the category object. The current
	 * configuration limits the value to the integer type value.
	 * 
	 * @return 
	 *		the integer category value.
	 */
	public int getCategory();

	/**
	 * Sets the category data in the category object. The current configuration
	 * limits the value to the integer type value.
	 * 
	 * @param category
	 *		the integer category value.
	 */
	public void setCategory(int category);


	/**
	 * Returns the mask from the category object. The current
	 * configuration limits the value to the integer type value.
	 * 
	 * @return 
	 *		the event category mask value.
	 */
	public int getCategoryMask();

	/**
	 * Sets the mask in the category object. The current configuration
	 * limits the value to the integer type value.
	 * 
	 * @param eventCategoryFilterMask
	 *			the event category mask value.
	 */
	public void setCategoryMask(int eventCategoryFilterMask);
}