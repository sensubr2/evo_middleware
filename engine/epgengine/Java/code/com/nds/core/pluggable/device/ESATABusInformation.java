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
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  com.nds.core.pluggable.device                  		*
 *  File Name           : ESATABusInformation.java	     	       				*
 *  Author              :  Pradeep R                                 	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  eSATA Bus information.			                		*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *										*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.pluggable.device;

/**
 * <p>
 * <code>ESATABusInformation</code> Interface gives the eSATA(Bus) information.
 * </p>
 */
public interface ESATABusInformation extends BusInformation {
	/**
	 * Gives the model number of the eSATA device notified.
	 * Max length of the same would be 41 bytes.
	 *
	 * @return String
	 */
	public String getModelNumber();

	/**
	 * Gives the manufacturer ID of the eSATA device notified.
	 * Max length of the same would be 32 bytes.
	 *
	 * @return String
	 */
	public String getManufacturerID();

	/**
	 * Gives the serial number of the eSATA device notified.
	 * Max length of the same would be 21 bytes.
	 *
	 * @return String
	 */
	public String getSerialNumber();

	/**
	 * @deprecated replaced by {@link Device#getName()}
	 *             <p>
	 *             Gives the name of the eSATA device notified. Max length of
	 *             name would be 64 bytes.
	 *             </p>
	 * 
	 * @return String.
	 */
	public String getDeviceName();

	/**
	 * Gives the firmware revision number of the eSATA device notified.
	 * Max length of name would be 9 bytes.
	 *
	 * @return String.
	 */
	public String getFirmwareRevisionNumber();
}
