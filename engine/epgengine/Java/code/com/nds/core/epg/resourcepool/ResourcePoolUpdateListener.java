/********************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  GirgitManager                                       	*
 *  Task/Module Name    :  com.nds.core.epg.resourcepool						*
 *  File Name           :  ResourcePoolUpdateListener.java      						*
 *  Author              :  Pranay J                                          	*
 *  Originated          :									                  	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. Clear Case for Modification History)              	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     	$$Author:     	$$Date:    								$ 	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.core.epg.resourcepool;


/**
 * Application will get notifications whenever resourcepool gets updated.
 */
public interface ResourcePoolUpdateListener {

	/**
	 * Method to notify resourcepool updates to the application.
	 * @param resourcePool - updated resourcepool 
	 * @param resourcePoolSchemaID - updated schema 
	 * @param resourceIDList - list of updated resources
	 */
	public void notifyResourcePoolUpdate(ResourcePool resourcePool,byte resourcePoolSchemaID,int[] resourceIDList);
}

