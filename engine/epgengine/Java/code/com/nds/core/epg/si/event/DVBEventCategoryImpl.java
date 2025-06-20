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
 *  Task/Module Name    :  com.nds.core.epg.si.event							*
 *  File Name           :  DVBEventCategoryImpl.java           					*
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

package com.nds.core.epg.si.event;

import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.si.event.DVBEventCategory;

/**
 * <p>
 * <code>DVBEventCategory</code> is an event category class.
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
public class DVBEventCategoryImpl extends DVBEventCategory {

	/**
	 * Constructor of the DVB Event category.
	 * 
	 * @param mainCategory
	 *            is the main category value broadcaster by the DVB broadcaster.
	 * @param subCategory
	 *            is the sub category value broadcaster by the DVB broadcaster.
	 */
	public DVBEventCategoryImpl(final int mainCategory, final int subCategory) {
		setMainCategory(mainCategory);
		setSubCategory(subCategory);
	}

	/**
	 * Constructor of the DVB Event category.
	 * 
	 * @param category
	 *            This is DVBEventCategory object.
	 */
	public DVBEventCategoryImpl(final DVBEventCategory category) {
		if (category != null) {
			setMainCategory(category.getMainCategory());
			setSubCategory(category.getSubCategory());
		}
	}

	/**
	 * Function sets the main category in generic event category super class object 
	 * as per the DVB specification.
	 * 
	 * Note: To retaining the exiting functionality, If the EPG set the category mask as 
	 * 0xFFFFFFFF, the engine has to ignore the sub genre matching.
	 * 
	 * @param mainCategory
	 *            Integer value of main category.
	 */
	public void setMainCategory(final int mainCategory) {
		int evtCategory 		= 0x00;
		int evtCategoryMask		= 0xFF;

		evtCategory = super.getCategory( );

		//[FEATURE_INCREASE_IN_MAIN_GENRE_RANGE_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			evtCategory = (evtCategory & 0x000F) | ((mainCategory << 4) & 0x0FF0);
		} else
		//[FEATURE_INCREASE_IN_MAIN_GENRE_RANGE_END]//
		{
			evtCategory = (evtCategory & 0x000F) | ((mainCategory << 4) & 0x00F0);
		}
		
		super.setCategory(evtCategory); 
		evtCategoryMask = super.getCategoryMask();
		if(mainCategory == 0xFFFFFFFF) {
			evtCategoryMask &= 0x0000;
		}
		else {
			evtCategoryMask |= 0x00F0;			
		}
		super.setCategoryMask(evtCategoryMask);
	}

	/**
	 * Function sets the Sub category in generic event category super class object 
	 * as per the DVB specification.
	 * 
	 * Note: To retaining the exiting functionality for SUB_CATEGORY_ALL, whenever the EPG
	 * request to filter with all the sub category, the engine will set the dont care mask
	 * for sub category nibble by automatically.
	 * 
	 * @param subCategory
	 *            Integer value of sub category.
	 */

	public void setSubCategory(final int subCategory) {
		int evtCategory 		= 0x00;
		int evtCategoryMask		= 0xFF;
		
		evtCategory = super.getCategory( );

		//[FEATURE_INCREASE_IN_MAIN_GENRE_RANGE_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			evtCategory = (evtCategory & 0x0FF0) | (subCategory & 0x0F0F);
		} else
		//[FEATURE_INCREASE_IN_MAIN_GENRE_RANGE_END]//
		{
			evtCategory = (evtCategory & 0x00F0) | (subCategory & 0x0F0F);
		}
		super.setCategory(evtCategory);
		evtCategoryMask = super.getCategoryMask();

		if((subCategory == DVBEventCategory.SUB_CATEGORY_ALL) || (subCategory == 0xFFFFFFFF) ||(subCategory == 0x0)) {
			evtCategoryMask &= 0xFFF0;
		}
		else {
			evtCategoryMask |= 0x000F;				
		}
			super.setCategoryMask(evtCategoryMask);
		}	

	/**
	 * Function returns the main category value from generic event category super class  
	 * as per the DVB specification.
	 * 
	 * @return 
	 *		Integer value of main category.
	 */
	public int getMainCategory() {
		int evtCategory 		= 0x00;

		evtCategory 		= super.getCategory( );
		//[FEATURE_INCREASE_IN_MAIN_GENRE_RANGE_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			return ((evtCategory >> 4 ) & 0x00FF);
		} else
		//[FEATURE_INCREASE_IN_MAIN_GENRE_RANGE_END]//
		{
			return ((evtCategory >> 4 ) & 0x000F);
		}
	}
	/**
	 * Function returns the Sub category value from generic event category super class 
	 * as per the DVB specification.
	 * 
	 * @return 
	 *		Integer value of sub category.
	 */
	public int getSubCategory() {
		int evtCategory 		= 0x00;

		evtCategory 		= super.getCategory( );
		return (evtCategory & 0x0F0F);
	}
}