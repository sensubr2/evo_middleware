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
 *  Project Name        :  NDS Core EPG Engine                                             	*
 *  Task/Module Name    :  com.nds.core.si.event									*
 *  File Name           :  iEventCategory.java            						*
 *  Author              :                                        	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  interface to the broadcaster's event category          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.2  $$Author:   raghug  $$Date:   Apr 26 2006 18:35:38  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.si.event;

//[FEATURE_IXTV_START]//
/**
 * The Event Category provides an interface to the broadcaster's event
 * category. The broadcaster can define their own event category , in which
 * case the application is responsibile to map the category based on the
 * broadcaster specification.
 * </p>
 */
public interface IEventCategory {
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
	 * @see com.nds.core.si.event.IDVBEventCategory
	 * @param category 
	 *		the integer category value.
	 */
	public void setCategory(int category);
}
//[FEATURE_IXTV_END]//
