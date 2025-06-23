/* ******************************************************************************
 *           Copyright (c) 2009       : NDS - News Digital Systems 				*
 *																				*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L				*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.		*
 * without whose prior written permission its contents must not be published,	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name				:  VMEngine                                     *
 *  Task/Module Name			:  com.nds.core.epg.stream						*
 *  File Name					:  NDSMusicEvent.java       					*
 *  Author						:  Pranay Jain                              	*
 *  Originated					:							                  	*
 *																				*
 *  Description         		:  Data Class to deal with NDS Music Events		*
 *																				*
 ********************************************************************************
 *																				*
 *  Last Modification  (Ref. PVCS for Modification History)						*
 *------------------------------------------------------------------------------*
 *  $Revision:   1.0  $$Author:   PranayJ  $$Date:   Jan 19th 2009  		$	*
 *																				*
 ****************************************************************************** */

package com.nds.epg.stream;

/**
 * <code>NDSMusicEventInfo</code> provides interfaces to get information related 
 * to music album, if the current program is a music track.Data such as title, artist, record label can be extracted 
 * using this interface.
 * @see StreamManager#getMusicEventInfo
 */
public class NDSMusicEventInfo {

	private String songTitle;

	
	private String artistName;

	
	private String labelName;

	
	private String albumName;

	/**
	 * Get the Song Title
	 *
	 * @return Song Title
	 */
	public String getSongTitle(){
		return songTitle;
	}

	/**
	 * Get the Artist Name
	 *
	 * @return Artist Name
	 */
	public String getArtistName(){
		return artistName;
	}

	/**
	 * Get the Label Name
	 *
	 * @return Label Name
	 */
	public String getLabelName(){
		return labelName;
	}

	/**
	 * Get the Album Name
	 *
	 * @return Album Name
	 */
	public String getAlbumName(){
		return albumName;
	}
}

