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
 *  Task/Module Name    :  com.nds.epg.servicequery							    *
 *  File Name           :  ListPropertyImpl.java    						    *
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
package com.nds.core.epg.servicequery;

import com.nds.epg.servicequery.ListProperty;

//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
/**
This class gives list catagory and list type for the EPG service list. This method is called
from service factory to find the service catagory and list type for the EPG service list.
Service catagory tells the catagory for which list need to created and list type tells list
is either read only or read and write both.
*/

public class ListPropertyImpl implements ListProperty {

	public int listSize;

	public int listID;

	public int listCategory;

	public int listType;

	public int listSubType;

	public int numOfValidServices;

	public int listAccessMode;

	public ListPropertyImpl(){
	this.listSize = 0;
	this.listID = 0;
	this.listCategory = 0;
	this.listType = 0;
	this.listSubType = 0;
	this.numOfValidServices = 0;
	this.listAccessMode = 0;
	}

	public int getType() {
		return this.listType;
	}

	public int getSubType() {
		return this.listSubType;
	}

	public int getCategory() {
		return this.listCategory;
	}
}
//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//

