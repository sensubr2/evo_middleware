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
 *  Task/Module Name    :  com.nds.epg.servicequery								*
 *  File Name           :  ListProperty .java    							    *
 *  Author              :  Devendhiran Subbaiah                                 *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         : 	                                                    *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.servicequery;

/**
 This interface gives the properties of the service list which includes list category, list type and sub-type.
 Service category tells the category for which the list was created and list type
 tells list type is AUTO/MANUAL/UNIQUE.
 */

public interface ListProperty {

	/**
	 * Method to get the type of the service list.
	 * 
	 * @return can be {@link EPGServiceListFilter#LIST_TYPE_AUTO},<br>
	 *         {@link EPGServiceListFilter#LIST_TYPE_UNIQUE},<br>
	 *         {@link EPGServiceListFilter#LIST_TYPE_MANUAL}
	 */
	public int getType();

	/**
	 * Method to get the sub type of the service list.
	 * 
	 * @return can be {@link EPGServiceListFilter#LIST_SUB_TYPE_VALID},<br>
	 *         {@link EPGServiceListFilter#LIST_SUB_TYPE_ALL}
	 */
	public int getSubType();

	/**
	 * Method to get the category of the service list.
	 * 
	 * @return can be {@link EPGServiceList#LIST_CATEGORY_GENERIC},<br>
	 *         {@link EPGServiceList#LIST_CATEGORY_FAVORITE},<br>
	 *         {@link EPGServiceList#LIST_CATEGORY_BLOCK},<br>
	 *         {@link EPGServiceList#LIST_CATEGORY_SERVICE_GENRE},<br>
	 *         {@link EPGServiceList#LIST_CATEGORY_OTHER_NETWORK_SEARCH},<br>
	 *         {@link EPGServiceList#LIST_CATEGORY_OTHER_NETWORK_STORED},<br>
	 *         {@link EPGServiceList#LIST_CATEGORY_AUTO_FAVORITES}
	 */
	public int getCategory();
}

