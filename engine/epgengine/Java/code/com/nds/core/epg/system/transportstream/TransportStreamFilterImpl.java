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
 *  File Name           :  TransportStreamFilterImpl.java                     	*
 *  Author              :  Prasad Joshi                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class to deal with various TransportStream module    *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   PrasadJ  $$Date:   01 Apr 2015 02:12:28  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.system.transportstream;

import com.nds.epg.system.transportstream.FrontEndParam;
import com.nds.epg.system.transportstream.FrontEndType;
import com.nds.epg.system.transportstream.IPFrontEndParam;
import com.nds.epg.system.transportstream.SatelliteFrontEndParam;
import com.nds.epg.system.transportstream.TransportStreamFilter;

/**
 * <code> TransportStreamListFilterImpl </code> implements all the abstract functions 
 * of its extending class - TransportStreamListFilter .
 * It will get and set the filters like frontEndType {@link FrontEndType} 
 * and Retrieval Source like {@link FrontEndParam} 
 */
public class TransportStreamFilterImpl extends TransportStreamFilter {
	
	/** frontEndParam - An object of FrontEndParam interface */
	private FrontEndParam frontEndParam;

	/** frontEndType {@link FrontEndType} */
	private int frontEndType;
	
	/**
	 * It will take the frontEndType {@link FrontEndType} as input
	 * and sets the value to its instance variable 
	 *
	 * @param frontEndType the front end type
	 */
	public TransportStreamFilterImpl(int frontEndType) {
		this.frontEndType = frontEndType;
	}

	/**
	 * Method to sets the frontEndParam.
	 * Currently Data used is Retrieval Source like {@link FrontEndParam}
	 * @param frontEndData the new frontEndParam
	 */
	public void setFrontEndParam(FrontEndParam frontEndParam) throws IllegalArgumentException {
		if(frontEndParam==null){
			throw new IllegalArgumentException();
		}
		
		if((frontEndParam instanceof SatelliteFrontEndParam)&& (this.frontEndType!=FrontEndType.SATELLITE)){
			throw new IllegalArgumentException();
		}else if((frontEndParam instanceof IPFrontEndParam)&& (this.frontEndType!=FrontEndType.IP)){
			throw new IllegalArgumentException();
		}else if((frontEndParam.getRetrievalSource() < FrontEndParam.RETRIEVAL_SOURCE_PERSISTANCE)
				  || (frontEndParam.getRetrievalSource() > FrontEndParam.RETRIEVAL_SOURCE_NIT)) {
			throw new IllegalArgumentException();
		}else{
			this.frontEndParam= frontEndParam;
		}
	}
	
	/**
	 * Method to Gets the frontEndParam.
	 * Currently Data used is Retrieval Source like {@link FrontEndParam}
	 * @return the frontEndParam
	 */
	public FrontEndParam getFrontEndParam() {
		return frontEndParam;
	}
	
	/**
	 * Method to Gets the front end type.
	 * The front end type like {@link FrontEndType}
	 * @return the front end type
	 */
	public int getFrontEndType() {
		return frontEndType;
	}

}
