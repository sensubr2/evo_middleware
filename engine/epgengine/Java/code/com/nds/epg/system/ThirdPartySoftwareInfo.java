/* ******************************************************************************
 *           Copyright (c) 2009       : NDS - News Digital Systems             						*
 *                                                                             									*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              						*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       					*
 * without whose prior written permission its contents must not be published,  					*
 * adapted or reproduced in any form or disclosed or issued to any third party.				*
 ********************************************************************************
 *                                                                             									*
 *  Project Name        		:  VMEngine                                            						*
 *  Task/Module Name    	:  com.nds.core.epg.system									*
 *  File Name           		:  ThirdPartySoftwareInfo.java       							*
 *  Author             			:  Pranay J                              								*
 *  Originated         	       :							                  					*
 *                                                                             									*
 *  Description         		:  Data Class to deal with Third Party Software Information		*
 *                                                                           									*
 *                                                                             									*
 ********************************************************************************
 *                                                                             									*
 *  Last Modification  (Ref. PVCS for Modification History)                    						*
 *  -----------------------------------------------------------------------------	*
 *  $Revision:   1.0  $$Author:   PranayJ  $$Date:   March 20th 2009  		$ 				*
 *                                                                             									*
 ****************************************************************************** */

package com.nds.epg.system;

public class ThirdPartySoftwareInfo {

	/**
	 * This field is used to specify the software version.
	 */
	private int softwareVersion;

	/**
	 * This field is used to specify the software release date.
	 */
	private int softwareReleaseDate;


	public ThirdPartySoftwareInfo(){
		this.softwareVersion = 0;
		this.softwareReleaseDate = 0;
	}
	
	/**
	 * Get the Software Version
	 * 
	 * @return Software Version
	 */
	public int getSoftwareVersion(){
		return softwareVersion;
	}

	/**
	 * Get the Software Release Date
	 * 
	 * @return Software Release Date
	 */
	public int getSoftwareReleaseDate(){
		return softwareReleaseDate;
	}
}

