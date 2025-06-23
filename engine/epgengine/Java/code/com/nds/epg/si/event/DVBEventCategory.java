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
 *  File Name           :  DVBEventCategory.java              					*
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

import com.nds.core.epg.si.event.DVBEventCategoryImpl;
import com.nds.core.si.event.IDVBGenre;

/**
 * <p>
 * <code>DVBEventCategory</code> is an event category class.
 * </p>
 * The DVB Event Category is the class which provide the category(genre)
 * information of DVB event as per the DVB Specification.
 * <p>
 * The broadcaster can change these values in which case the application is
 * responsibile to map the category as per the broadcasters specification.
 * </p>
 */
public abstract class DVBEventCategory extends GenericEventCategory implements IDVBGenre{

	/**
	 * Category constructor for the dvb compliant events.
	 * 
	 * @param mainCategory
	 *            of the event.
	 * @param subCategory
	 *            of the event
	 * @return the event category object.
	 */
	public static EventCategory getDVBEventCategory(int mainCategory,
			int subCategory) {
		return new DVBEventCategoryImpl(mainCategory, subCategory);

	}

	/**
	 * Function returns the main category value as per the DVB specification.
	 * 
	 * @return main category value.
	 */
	public abstract int getMainCategory();

	/**
	 * Function sets the main category value as per the DVB specification.
	 * 
	 * @param category
	 *            value.
	 */
	public abstract void setMainCategory(int category);

	/**
	 * Function returns the sub category value as per the DVB specification.
	 * 
	 * @return sub category value.
	 */
	public abstract int getSubCategory();

	/**
	 * Function sets the sub category value as per the DVB specification.
	 * 
	 * @param category
	 *            value.
	 */
	public abstract void setSubCategory(int category);

}