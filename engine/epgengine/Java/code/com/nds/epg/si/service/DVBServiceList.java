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
 *  File Name           :  DVBServiceList.java                 					*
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
 *  $Revision:   1.1  $$Author:   raghug  $$Date:   Apr 26 2006 18:35:40  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si.service;

/**
 * <p>
 * <code>DVBServiceList</code> is the Service List interface contains a list
 * of services retrieved from the native DVB SI database.
 * </p>
 * 
 * <p>
 * It will provide the List of DVB Services. Reterieval of individual DVB
 * service from this list is one of the list operations.
 * </p>
 */
public interface DVBServiceList extends ServiceList {

}
