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
 *  Task/Module Name    :  Proj.com.nds.core.pnp                  				*
 *  File Name           :  PnPDevice.java		     	        				*
 *  Author              :  Rajesh Jain                                	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Plug and Play Device details		                    *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *
 *                                                                             	*
 ****************************************************************************** */


 package com.nds.core.pnp;

 /**
  * This interface tells the Device related information like Vendor Id,Product ID, Device class etc to JEPG.
 */

 public interface PnPDevice{

 /**
 *	 Gives the Vender ID of the Device notified.
 */
 public int getVendorId();

 /**
 *	 Gives the Product ID of the Device notified.
 */
 public int getProductId();

 /**
 *	 Gives the Device Class of the notified device.
 */
 public int getDeviceClass();

 /**
 *	 Gives the Sub class of the Device notified.
 */
 public int getSubClass();

 /**
 *	 Gives the Protocol of the device notified.
 */
 public int getProtocol();

 /**
 *	 Gives the vendor name of the Device notified.
 */
 public String getVendorName();

 /**
 *	 Gives the Serial Number of the Device Notified.
 */
 public String getSerialNumber();

 /**
 *	 Gives the name of the Device notified.
 */
 public String getName();

 /**
 *	 Gives the interface type of the Device notified.
 */
 public int getType();

 /**
 *	 Gives the Sub type of the Device notified.
 */
 public int getSubDeviceType();

 /**
 * It gives the handle of Device notified.
 * WARNING: This device handle might be NULL. this is not eror value, some
 * devices might not have device handle at all.
 * The illegal device handle value is -1.
 */
 public int getHandle();

}


