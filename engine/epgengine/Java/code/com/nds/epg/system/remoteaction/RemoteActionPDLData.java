/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.epg.system.remoteAction						*
 *  File Name           :  RemoteActionPDLData.java    							*
 *  Author              :  Anoop Samar                                    	   	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Object contains PDL remote action request data		*
 *                                                                            	*
 ****************************************************************************** */
package com.nds.epg.system.remoteaction;

import com.nds.epg.appbase.Locator;

/**
 * The <code>RemoteActionPDLData</code> provides input data from remote requests
 * to do actions on progressive download (PDL). The actions can be booking,
 * cancellation or purchase of a PDL asset.
 * 
 */
public interface RemoteActionPDLData {

	/**
	 * Method to know whether purchase is required for the PDL asset or not.
	 * 
	 * <strong>NOTE:</strong> <br>
	 * Case 1. If this field is set to TRUE and application finds that asset is
	 * not required to be purchase i.e. if asset is free asset then application
	 * has to book and purchase the asset. And then it has to send a response
	 * {@link RemoteActionManager#updateRemoteActionStatusEx} to CD with
	 * respective status and reason.<br>
	 * Case 2. If this field is set to FALSE and application finds that asset
	 * has to be purchase then application doesn't have to do any booking and it
	 * has to just send a response
	 * {@link RemoteActionManager#updateRemoteActionStatusEx} to CD with status
	 * failure {@link RemoteActionManager#STATUS_FAILURE} and failure reason
	 * {@link RemoteActionManager#FAILURE_REASON_PURCHASE_REQUIRED}.<br>
	 * Case 3. If this field is set to TRUE and application finds the asset as
	 * purchasable as well then application has to to a temporary booking and
	 * then it has to send a response
	 * {@link RemoteActionManager#updateRemoteActionStatusEx} to CD with status
	 * failure {@link RemoteActionManager#STATUS_SUCCESS} and failure reason
	 * {@link RemoteActionManager#FAILURE_REASON_TEMP_BOOKING_FOR_PURCHASE}<br>
	 * .<strong>NOTE:</strong>This field is valid only when a PDL asset booking
	 * request comes
	 * {@link com.nds.epg.system.remoteaction.RemoteActionType#PDL_EVENT_BOOKING_EX}
	 * else it will be FALSE.
	 * 
	 */
	public boolean isPurchaseRequired();

	/**
	 * Method gets remote action locator object.<br>
	 * If the action type is pdl booking
	 * {@link RemoteActionType#PDL_EVENT_BOOKING_EX} then method returns an IP
	 * event locator object {@link com.nds.epg.si.event.IPEventLocator} <br>
	 * If the action type is pdl confirm booking
	 * {@link RemoteActionType#PDL_EVENT_CONFIRM_BOOKING} or pdl cancel booking
	 * {@link RemoteActionType#PDL_EVENT_REMOVE_BOOKING} then method returns an
	 * XTV event locator object.
	 * 
	 * @return locator - on which remote action has to be done.
	 */
	public Locator getEventlocator();

	/**
	 * Method gets the remote action FECM. <br>
	 * Application has to do byte comparison of this FECM with FECM which they
	 * have queried from CMDC server. If it matches then application has to
	 * continue with commit and purchase/cancel operations else application has
	 * to send a response {@link RemoteActionManager#updateRemoteActionStatusEx}
	 * to CD with status failure{@link RemoteActionManager#STATUS_FAILURE} and
	 * failure reason invalid fecm validation.
	 * {@link RemoteActionManager#FAILURE_REASON_FECM_VALIDATION_ERROR}.<br>
	 * <strong>NOTE:</strong> This object is valid only when purchase
	 * confirmation of a PDL asset is being requested
	 * {@link com.nds.epg.system.remoteaction.RemoteActionType#PDL_EVENT_CONFIRM_BOOKING}
	 * else this will be NULL.
	 * 
	 */
	public byte[] getFECM();

	/**
	 * Method to get the offer Id.<br>
	 * 
	 * <strong>NOTE:</strong> offerId shall be 0 if not received.
	 * 
	 * @return offerId
	 */
	public long getOfferId();

	/**
	 * Method to get the PIN to be used for purchase.<br>
	 * 
	 * <strong>NOTE:</strong> pin will be null if not received.
	 * 
	 * @return pin as byteArray
	 */
	public byte[] getPIN();
}
