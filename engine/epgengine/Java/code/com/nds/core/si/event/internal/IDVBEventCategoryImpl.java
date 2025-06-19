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
 *  Task/Module Name    :  com.nds.core.si.event							*
 *  File Name           :  IDVBEventCategoryImpl.java           					*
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
 *  $Revision:   1.2  $$Author:   surendras  $$Date:   Apr 21 2006 18:49:12  $ 	*
 *                                                                             	*
 ****************************************************************************** */


package com.nds.core.si.event.internal;

//[FEATURE_IXTV_START]//
import com.nds.core.si.event.IDVBEventCategory;

/**
 * <p>
 * <code>IDVBEventCategory</code> is an event category class.
 * </p>
 * The DVB Event Category is the class which provide the category(genere)
 * information of DVB event as per the DVB Specification. The DVB specification
 * has specifies main and its sub categories event info in the category
 * byte(first nibble is main and second one as a main category).
 * <p>
 * The broadcaster can change these values in that case Application
 * responsibility to map the category as per the broadcaster specification.
 * </p>
 *
 * @author ramarajb
 *
 */
public class IDVBEventCategoryImpl extends IDVBEventCategory {

	/**
	 * Constructor of the DVB Event category.
	 *
	 * @param mainCategory
	 *            is the main category value broadcaster by the DVB broadcaster.
	 * @param subCategory
	 *            is the sub category value broadcaster by the DVB broadcaster.
	 */
	public IDVBEventCategoryImpl(int mainCategory, int subCategory) {
		setMainCategory(mainCategory);
		setSubCategory(subCategory);
	}

	/**
	 * Constructor of the DVB Event category.
	 *
	 * @param category
	 *            This is IDVBEventCategory object.
	 */
	public IDVBEventCategoryImpl(IDVBEventCategory category) {
		if (category != null) {
			setMainCategory(category.getMainCategory());
			setSubCategory(category.getSubCategory());
		}
	}

	/**
	 * Function sets the main category in generic event category super class object
	 * as per the DVB specification.
	 *
	 *
	 * @param mainCategory
	 *            Integer value of main category.
	 */
	public void setMainCategory(int mainCategory) {
		int evtCategory 		= 0x00;

		evtCategory = super.getCategory( );
		evtCategory = (evtCategory & 0x000F) | ((mainCategory << 4) & 0x00F0);
		super.setCategory(evtCategory);
	}

	/**
	 * Function sets the Sub category in generic event category super class object
	 * as per the DVB specification.
	 *
	 *
	 * @param subCategory
	 *            Integer value of sub category.
	 */

	public void setSubCategory(int subCategory) {
		int evtCategory 		= 0x00;
		evtCategory = super.getCategory( );
		evtCategory = (evtCategory & 0x00F0) | (subCategory & 0x0F0F);
		super.setCategory(evtCategory);
	}

	/**
	 * Function returns the main category value from generic event category super class
	 * as per the DVB specification.
	 *
	 * @return
	 *		Integer value of main category.
	 */
	public int getMainCategory() {
		int evtCategory = 0x00;
		evtCategory = super.getCategory( );
		evtCategory = (evtCategory >> 4 ) & 0x000F;
		return evtCategory;
	}
	/**
	 * Function returns the Sub category value from generic event category super class
	 * as per the DVB specification.
	 *
	 * @return
	 *		Integer value of sub category.
	 */
	public int getSubCategory() {
		int evtCategory = 0x00;
		evtCategory = super.getCategory( );
		evtCategory = evtCategory & 0x0F0F;
		return evtCategory;
	}
}
//[FEATURE_IXTV_END]//
