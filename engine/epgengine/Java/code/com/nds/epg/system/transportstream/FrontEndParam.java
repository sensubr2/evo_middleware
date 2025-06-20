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
 *  File Name           :  FrontEndParam.java                                	*
 *  Author              :  Prasad Joshi                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various TransportStream module*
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

/**
 * <code>FrontEndParam</code> provides interfaces for setting the different
 * filtering criteria's like retrieval source etc.
 * 
 */
public interface FrontEndParam {

	/**
	 * This constant is for getting Transport Stream list from NVRAM.
	 */
	public static final int RETRIEVAL_SOURCE_PERSISTANCE = 0x1;

	/**
	 * This constant is for getting Transport Stream list from client
	 * configuration.
	 */
	public static final int RETRIEVAL_SOURCE_CLIENT = 0x2;

	/**
	 * This constant is for getting Transport Stream list from NIT table.
	 */
	public static final int RETRIEVAL_SOURCE_NIT = 0x4;

	/**
	 * Method to Sets the retrieval source.
	 * 
	 * @param source
	 *            - the new Retrieval Source like {@link FrontEndParam}
	 * @throws IllegalArgumentException
	 *             the illegal argument exception
	 */
	public void setRetrievalSource(int source);

	/**
	 * Method to Gets the retrieval source.
	 * 
	 * @return the Retrieval Source like {@link FrontEndParam}
	 */
	public int getRetrievalSource();

	/**
	 * Method to Gets the type of FrontEndParam type.
	 * 
	 * @return the param type either of {@link FrontEndType#CABLE}/
	 *         {@link FrontEndType#SATELLITE}/{@link FrontEndType#TERRESTRIAL}/
	 *         {@link FrontEndType#IP}.
	 */
	public int getType();
}
