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
 *  Project Name        :  EPGEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.system.transportstream					*
 *  File Name           :  ActiveTransportStreamInfo.java    	                         	*
 *  Author              :  Rajesh Jain                              			*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various other transport module*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   rajeshJ  $$Date:   May 22 2008 18:26:08  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system.transportstream;



/**
 * This interface tells which Transportstream is active and provide related information 
 * like Transportstream ID,Network id etc.
 */
public interface ActiveTransportStreamInfo {

	/**
	 * Gives the Active Transport stream delivery descriptor. 
	 *
	 * @return object DeliveryDescriptor.
	 */
	public DeliveryDescriptor getActiveDeliveryDescriptor()
		throws TransportStreamException;

	/**
	 * It tells the JEPG about whether home transponder is running or not.
	 *
	 * @return boolean value.
	 * @true for Home TS running
	 * @false for if other TS is running. 
	 */
	public boolean IsHomeTransponderActive()
		throws TransportStreamException;

	/**
	 *  This Api gives the Active Transportstream ID.
	 *
	 * @return the Id of active TS.
	 */
	public int getActiveTransponderId ()
		throws TransportStreamException;

	/**
	 *  This Api gives the Active Network ID.
	 *
	 * @return Network ID.
	 */
	public int getActiveOriginalNetworkId ()
		throws TransportStreamException;

	/**
	 * Returns type of Transport Stream.
	 * 
	 * @return byte TS_TYPE_SATELLITE or TS_TYPE_CABLE or TS_TYPE_TERRESTRIAL
	 * 
	 * @throws TransportStreamException
	 *             If transport stream is not available or unable to get
	 *             transport stream info
	 */
	public byte getActiveTransportStreamType() throws TransportStreamException;

}

