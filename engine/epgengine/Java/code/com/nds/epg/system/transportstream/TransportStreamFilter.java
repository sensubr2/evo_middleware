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
 *  Task/Module Name    :  com.nds.core.epg.system.TransportStream				*
 *  File Name           :  TransportStreamFilter.java                     	    *
 *  Author              :  Prasad Joshi                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Abstract Class to deal with various TS module        *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   PrasadJ  $$Date:   01 Apr 2015 02:12:28  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system.transportstream;

import com.nds.core.epg.system.transportstream.TransportStreamFilterImpl;

/**
 * <code> TransportStreamListFilter </code> will provide the filtering options
 * on Transport stream, like {@link FrontEndType} and FrontEnd Retrieval Source
 * like {@link FrontEndParam#RETRIEVAL_SOURCE_CLIENT}/
 * {@link FrontEndParam#RETRIEVAL_SOURCE_PERSISTANCE}
 */
public abstract class TransportStreamFilter {

	/**
	 * Gets the TransportStreamList filters. Also creates the instance of the TS
	 * Filter class
	 * 
	 * @param frontEndType
	 *            - The front end type like (IP,Satellite etc)
	 * @return tsFilter - The transport stream filter object
	 */
	public static TransportStreamFilter getTransportStreamFilter(
			int frontEndType) {
		if ((frontEndType < FrontEndType.SATELLITE)
				|| (frontEndType > FrontEndType.TERRESTRIAL)) {
			throw new IllegalArgumentException();
		}
		TransportStreamFilter tsFilter = new TransportStreamFilterImpl(
				frontEndType);
		return tsFilter;
	}

	/**
	 * Method to sets the frontEndParam.
	 * 
	 * @param frontEndParam
	 *            {@link FrontEndParam} object.
	 * @throws IllegalArgumentException
	 *             If invalid input is provided.
	 */
	public abstract void setFrontEndParam(FrontEndParam frontEndParam);

	/**
	 * Method to Gets the frontEndParam previously set using
	 * {@link #setFrontEndParam(FrontEndParam)}
	 * 
	 * @return the frontEndParam
	 */
	public abstract FrontEndParam getFrontEndParam();

	/**
	 * Method to Gets the front end type previously set using
	 * {@link #getTransportStreamListFilter(int)}
	 * 
	 * @return the front end type from {@link FrontEndType}
	 */
	public abstract int getFrontEndType();
}
