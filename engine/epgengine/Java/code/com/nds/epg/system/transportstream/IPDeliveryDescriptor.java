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
 *  Task/Module Name    :  com.nds.epg.system.TransportStream					*
 *  File Name           :  IPDeliveryDescriptor.java	            			*
 *  Author              :  Dipankar Dey                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with IP tuning module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   dipankard  $$Date:   Feb 29 2008 12:30:22  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * <P>
 * <code>IPDeliveryDescriptor</code> provides an interface to control the
 * entry point information for an IP box.
 * </P>
 */
public interface IPDeliveryDescriptor extends DeliveryDescriptor {
	
	/**
	 * IP stream of type AV.
	 */
	public static final int IP_STREAM_TYPE_AV = 1;

	/**
	 * IP Stream of type OCT_DATA.
	 */
	public static final int IP_STREAM_TYPE_OCT_DATA = 2;

	/**
	 * IP Stream of type SI_DATA.
	 */
	public static final int IP_SREAM_TYPE_SI_DATA = 3;

	/**
	 * IP Stream of type CA_DATA.
	 */
	public static final int IP_SREAM_TYPE_CA_DATA = 4;

	/**
	 * IP Stream of type ALL.
	 */
	public static final int IP_SREAM_TYPE_ALL = 0xFF;

	/**
	 * Get the IP Stream type AV, SI, OCT Data.
	 * @see IPDeliveryDescriptor#IP_STREAM_TYPE_AV, IPDeliveryDescriptor#IP_SREAM_TYPE_SI_DATA, IPDeliveryDescriptor#IP_STREAM_TYPE_OCT_DATA
	 * for more information
	 *
	 * @return
	 */
	public int getStreamType();

	/**
	 * Set the IP Stream type AV, SI, OCT Data.
	 * @see IPDeliveryDescriptor#IP_STREAM_TYPE_AV, IPDeliveryDescriptor#IP_SREAM_TYPE_SI_DATA, IPDeliveryDescriptor#IP_STREAM_TYPE_OCT_DATA
	 *
	 * @param streamType
	 */
	public void setStreamType(int streamType);

	/**
	 * Get the IP descriptor, from which the ipaddress or FQDN can be retrived
	 * 
	 * @return
	 */
	public IPDescriptor getIPDescriptor();

	/**
	 * Set the IP descriptor, in which the ipaddress or FQDN can be set
	 * 
	 * @param ipDescriptor
	 */
	public void setIPDescriptor(IPDescriptor ipDescriptor)
			throws InvalidParameterException;

}
