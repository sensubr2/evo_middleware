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
 *  Task/Module Name    :  com.nds.epg.si.service								*
 *  File Name           :  DVBServiceCategory.java             					*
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
 *  $Revision:   1.1  $$Author:   ruchid  $$Date:   Apr 30 2007 12:28:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si.service;

import com.nds.core.epg.si.service.DVBServiceCategoryImpl;

/**
 * <p>
 * <code>DVBServiceCategory</code> is a service category of the DVB service.
 * </p>
 * The DVB Service Category is the class which provide the category(genere)
 * information of DVB service as per the DVB Specification.
 * <p>
 * The broadcaster can change these values in that case Application
 * responsibility to map the category as per the broadcaster specification.
 * </p>
 */
public abstract class DVBServiceCategory implements ServiceCategory {
	// This list must be kept in sync with the one in APP Engine.
	/**
	 * No Category defiend for this service.
	 */
	public static final short SVC_CATEGORY_NONE = 0;

	/**
	 * Method to get instance of DVBServiceCategory.
	 * 
	 * @param genre
	 *            genre value of the service.
	 * @return the object of the DVBServiceCategory
	 */
	static public DVBServiceCategory getDVBServiceCategory(int genre) {
		return new DVBServiceCategoryImpl(genre);
	}

	/**
	 * Method to get instance of DVBServiceCategory.
	 * 
	 * @param genres
	 *            List of service genres.
	 * @param exclude
	 *            TRUE: Engine will omit the services which fall under categories list
	 * 					and will add rest of services in service list
	 *            FALSE:Engine will add the services in service list which fall under
	 *					categories list
	 *
	 * @return the object of the DVBServiceCategory
	 */
	static public DVBServiceCategory getDVBServiceCategory(int[] genres, boolean exclude) {
		return new DVBServiceCategoryImpl(genres, exclude);
	}

	/**
	 * Method to get instance of DVBServiceCategory.
	 * 
	 * @param genres
	 *            List of service genres.
	 * @param exclude
	 *            TRUE: Engine will omit the services which fall under categories list
	 * 					and will add rest of services in service list
	 *            FALSE:Engine will add the services in service list which fall under
	 *					categories list
	 *@param matchAll
	 *            TRUE: Engine will add the services which have all service genres matched with the list
	 *            FALSE:Engine will add the services which have atleast one service genre matched with the list
	 *
	 * @return the object of the DVBServiceCategory
	 */
	static public DVBServiceCategory getDVBServiceCategory(int[] genres, boolean exclude, boolean matchAll) {
		return new DVBServiceCategoryImpl(genres, exclude, matchAll);
	}

	public abstract boolean isEqualTo(final DVBServiceCategoryImpl category);
 }
