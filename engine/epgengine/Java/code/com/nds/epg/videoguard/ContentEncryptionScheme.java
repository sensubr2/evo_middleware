
/* ******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems       		*
 *                                                                       		*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L        		*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd. 		*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  Videguard Module                                     *
 *  Task/Module Name    :  com.nds.epg.videoguard								*
 *  File Name           :  ContentEncryptionScheme.java   						*
 *  Author              :  Akil R												*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :   The Interface for Application to Specify whehter the*
 *   	          		   Content is CA,DRM Protected or Clear					*
 *                      :                                                      	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 ****************************************************************************** */
package com.nds.epg.videoguard;

/**
 * The <code>EncryptionScheme</code> provides application, the Different
 * Encryption Scheme for the Currently Playing Content .<br>
 * The Content Can be CA Protected,DRM Protected or Clear.<br>
 * <lo>
 * <li>1.Application should set the Encyption Scheme for ABRVodPlayback using the
 * {@link com.nds.epg.stream.PlaybackConfig#setContentEncryptionScheme(int encryptionScheme)}</li>
 * <li>On Receiving the Callback
 * {@link com.nds.epg.playercontext.PlayerContextStatusListener#receivePlayerContextUpdate(com.nds.epg.playercontext.PlayerContextEvent)}
 * as {@link com.nds.epg.playercontext.CADRMStatusEvent} application can query
 * for Encryption Scheme using
 * {@link com.nds.epg.playercontext.CADRMStatusEvent#getContentProtectionScheme()}
 * @see com.nds.epg.playercontext.CADRMStatusEvent#getContentProtectionScheme()</li>
 * </lo>
 */

public interface ContentEncryptionScheme {
	/**
	 * Constant to define that content is not encrypted.
	 */
	public static final int CONTENT_ENCRYPTION_SCHEME_NONE = 0;
	/**
	 * Constant to define that content is CA(conditional Access) protected.
	 */
	public static final int CONTENT_ENCRYPTION_SCHEME_VG_CA = 1;
	/**
	 * Constant to define that content is DRM(Digital Rights Management)
	 * protected.
	 */
	public static final int CONTENT_ENCRYPTION_SCHEME_VG_DRM = 2;
	/**
	 * Constant to define that content is protected.
	 */
	public static final int CONTENT_ENCRYPTION_SCHEME_UNKNOWN = 3;

}