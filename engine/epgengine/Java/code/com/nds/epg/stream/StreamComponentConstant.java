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
 *  Task/Module Name    :  com.nds.epg.stream									*
 *  File Name           :  ComponentConstant.java    								*
 *  Author              :  Ramanan M		                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various Stream module	        *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.stream;

/**
 * The StreamComponentConstant represent the different status of a component 
 * present in the current decoding stream. 
 * @see com.nds.epg.stream.StreamComponentType for more information of the component types
 */
public interface StreamComponentConstant {
    /**
     * component status : Not running. This indicates component is not present in the service.
     */
    public static final int CS_NOT_RUNNING			= 0;

    /**
     * component status : Waiting for control word to descramble the component.
     */
    public static final int CS_AWAITING_CW_VALID	= 1;

    /**
     * component status : Waiting for running. Indicates decoding is pending.
     */
    public static final int CS_WAITING_RUNNING		= 2;

    /**
     * component status : Running timed out. Decoding failed to start.
     */
    public static final int CS_RUNNING_TIMEOUT		= 3;

    /**
     * component status : running. Indicates decoding has started.
     */
    public static final int CS_RUNNING			 	= 4;

}
