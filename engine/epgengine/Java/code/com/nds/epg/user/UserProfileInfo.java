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
 *  Task/Module Name    :  com.nds.epg.user;					                *
 *  File Name           :  UserProfileInfo.java     	                        *
 *  Author              :  Ravichandranr                             			*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with UserProfileInfo 	            *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   	 $$Author:   	  $$Date:    	$ 							*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.user;

/**
 * Class UserProfileInfo.
 * It provides information about user profile settings( like surfmode.)  
 * <b>UserProfileInfo</b> acts as a data class for MultiUserProfile.  
 */
public interface UserProfileInfo {

	/**
	 * This surfmode will be used to determine the zapping behavior when the
	 * user surfing through BAT Services only user personalize the profile
	 */
	public static int SURF_MODE_ALL = 0;

	/**
	 * This surfmode will be used to determine the zapping behavior when the
	 * user surfing through Favorite Services only user personalize the profile
	 */
	public static int SURF_MODE_FAVOUTIRE = 1;

	/**
	 * This surf mode will be used to determine the zapping behavior when the
	 * user surfing through Services which are enable in Card. It is to be used
	 * only for EPG Colouring feature.
	 */
	public static int SURF_MODE_SERVICE_ENABLE = 2;
}

