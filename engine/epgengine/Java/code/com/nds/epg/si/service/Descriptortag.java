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
 *  File Name           :  DescriptorTag.java                   				*
 *  Author              :  Sujal Nalawade                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with Service Descriptor Tag .   	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   sujal  $$Date:   Jan 14 2008 18:00:32  $		*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si.service;

public interface Descriptortag {

	/* EPG Information descriptor */
	public static final int DT_EPG_INFORMATION = 0xCC;

	/* Record Replay Descriptor */
	public static final int RECORD_REPLAY_DESCRIPTOR = 0xCF;

	/**
	 * URL Service Descriptor is used to get the service URL information.
	 * An URL shall be associated with a service and its value will be sent
	 * with this descriptor. Using this descriptor tag with
	 * {@link DVBService#getPrivateUrlServiceInfo()}, EPG can check the
	 * presence of descriptor availability for a service.
	 */
	public static final int URL_SERVICE_DESCRIPTOR = 0xCD;
	/**
	 * CA Association Descriptor is used in EPG coloring feature. A bit shall be
	 * associated in the card for a CA service id and that bit position will be
	 * sent with this descriptor. Using this descriptor tag with
	 * {@link DVBService#getEPGPrivateInfoBits()}, EPG can check the presence of
	 * this descriptor availability for the service.
	 */
	public static final int CA_ASSOCIATION_DESCRIPTOR = 0xEB;
	/**
	 * This descriptor is only used within the Service Descriptor Table and is
	 * used to carry the abbreviated form for the names of the service providers
	 * and services.<br>
	 *
	 * This ID will be used to get the EPG info of the extended service
	 * descriptor. This ID will be the parameter for the api
	 * {@link DVBService#getEPGPrivateInfoBits()} to get the descriptor as byte
	 * array in {@link DVBService#MAX_NUM_EPG_INFO_BYTES_FOR_EXT_SVC_DESC}
	 * bytes.
	 */
	public static final int EXTENDED_SERVICE_DESCRIPTOR = 0xC0;
	/**
	 * This descriptor is only used within the Service Descriptor Table and is
	 * used to carry the abbreviated form for the names of the service providers
	 * and services.<br>
	 *
	 * This ID will be used to get the EPG info of the extended service
	 * descriptor. This ID will be the parameter for the api
	 * {@link DVBService#getEPGPrivateInfoBits()} to get the descriptor as byte
	 * array in {@link DVBService#MAX_NUM_EPG_INFO_BYTES_FOR_EXT_SVC_DESC}
	 * bytes.
	 */
	public static final int EXTENDED_SERVICE_DESCRIPTOR_2 = 0x90;
}
