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
 *  Task/Module Name			        :  com.nds.epg.stream						*
 *  File Name					:  StreamContentInfo.java       			    *
 *  Author						:  Mujammi Basha S                              *
 *  Originated					:							                  	*
 *																				*
 *  Description         		:  Data Class to deal with user private data    *
 *									of current LIVE stream						*
 *																				*
 ********************************************************************************
 *																				*
 *  Last Modification  (Ref. PVCS for Modification History)						*
 *------------------------------------------------------------------------------*
 *																				*
 ****************************************************************************** */


//[FEATURE_USER_PRIVATE_DATA_SUPPORT_START]//

package com.nds.epg.stream;

/**
 * <code>StreamContentInfo</code> provides interfaces to get information related
 * to current playing radio channel metadata info such as title, artist, album,
 * label can be extracted using this interface.
 * 
 * StreamManager#StreamContentInfo
 */
public interface StreamContentInfo {

	public static final int CONTENT_TYPE_TITLE = 0x00000001;
	public static final int CONTENT_TYPE_ARTIST = 0x00000002;
	public static final int CONTENT_TYPE_COMPOSER = 0x00000003;
	public static final int CONTENT_TYPE_ALBUM = 0x00000004;
	public static final int CONTENT_TYPE_DMXID = 0x00000005;
	public static final int CONTENT_TYPE_LABEL = 0x00000006;
	public static final int CONTENT_TYPE_MAX = 0x00000007;

	/**
	 * The method is used get extracted information for the content of the
	 * streamContentInfo object with type passed as input parameter.
	 * 
	 * @return Object Currently it supports only string value for a particular content
	 * type passed as input and NULL is returned for invalid content type passed.
	 *
	 * Currently only below content type are supported for input parameter to be passed.
	 *      <li> {@link com.nds.epg.stream.StreamContentInfo#CONTENT_TYPE_TITLE} <li>
	 *      <li> {@link com.nds.epg.stream.StreamContentInfo#CONTENT_TYPE_ARTIST} <li>
	 *      <li> {@link com.nds.epg.stream.StreamContentInfo#CONTENT_TYPE_COMPOSER} <li>
	 *      <li> {@link com.nds.epg.stream.StreamContentInfo#CONTENT_TYPE_ALBUM} <li>
	 *      <li> {@link com.nds.epg.stream.StreamContentInfo#CONTENT_TYPE_DMXID} <li>
	 *      <li> {@link com.nds.epg.stream.StreamContentInfo#CONTENT_TYPE_LABEL} <li>
	 *      content.
	 */
	public Object getValue(int type);

	/**
	 * The method is used get information about the
	 * {@link com.nds.epg.stream.StreamComponentType} for which the data was
	 * requested.
	 * 
	 * Currently only below content type are supported for input parameter to be passed.
	 *      <li> {@link com.nds.epg.stream.StreamComponentType.java#VIDEO_MASK} <li>
	 *      <li> {@link com.nds.epg.stream.StreamComponentType.java#AUDIO_MASK} <li>
	 *      <li> {@link com.nds.epg.stream.StreamComponentType.java#DATA_MASK} <li>
	 *      <li> {@link com.nds.epg.stream.StreamComponentType.java#SUBTITLE_MASK} <li>
	 *      <li> {@link com.nds.epg.stream.StreamComponentType.java#TELETEXT_MASK} <li>
	 *      <li> {@link com.nds.epg.stream.StreamComponentType.java#DSMCC_MASK} <li>
	 *      <li> {@link com.nds.epg.stream.StreamComponentType.java#TRIGGER_MASK} <li>
	 *      content.
	 */
	public int getComponentType();

}
//[FEATURE_USER_PRIVATE_DATA_SUPPORT_END]//

