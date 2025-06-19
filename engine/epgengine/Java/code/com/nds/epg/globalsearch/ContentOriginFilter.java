//[FEATURE_GLOBAL_SEARCH_START]//
/****************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  ContentOriginFilter.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

import com.nds.core.content.ContentOriginType;
import com.nds.core.epg.globalsearch.ContentOriginFilterImpl;

/**
 * <code>ContentOriginFilter</code> provides an interface to the application to
 * specify which source to be searched on, in case same type of content is supported for
 * multiple origins like local or home network etc. <br>
 * For instance, DVR contents can be searched in local STB and also in the
 * connected STB (i.e. in Home Network). Thus using this interface, application
 * can provide information to search the content originating from local or in
 * Home Network or even in remote Network. <br>
 * Below table provides detail information how and which content will returned
 * as part of search result:<br>
 * 
 * <p>
 * <table border="2" bordercolor="#336699" cellpadding="2" cellspacing="2" * width="100%" summary="This table provides information about the sources being searched based on the origin types configured by application.">
 * <CAPTION>
 * <EM>This table provides information about the sources being searched based on the target type configured by application.</EM>
 * </CAPTION>
 * <tr>
 * <th bgcolor="#cccccc">Source</th>
 * <th bgcolor="#cccccc">Origin, where the search should be triggered</th>
 * <th bgcolor="#cccccc">Results provided from</th>
 * </tr>
 * <tr>
 * <td>SourceType.BROADCAST<br>
 * </td>
 * <td>{@link ContentOriginType#LOCAL}</td>
 * <td>DVBEvent's from Local STB i.e. from the EIT-Schedule tables.</td>
 * </tr>
 * <tr>
 * <td>SourceType.BROADCAST<br>
 * </td>
 * <td>{@link ContentOriginType#REMOTE_NETWORK}</td>
 * <td>DVBEvent's from Server i.e. from CMDC Server.</td>
 * </tr>
 * <tr>
 * <td>SourceType.BROADCAST<br>
 * </td>
 * <td>{@link ContentOriginType#LOCAL} &
 * {@link ContentOriginType#REMOTE_NETWORK}</td>
 * <td>DVBEvent's aggregated from both Server and Local STB.</td>
 * </tr>
 * <tr>
 * <td>SourceType.RECORDED<br>
 * </td>
 * <td>{@link ContentOriginType#LOCAL}</td>
 * <td>DiskEvent's from Local STB.</td>
 * </tr>
 * <tr>
 * <td>SourceType.RECORDED<br>
 * </td>
 * <td>{@link ContentOriginType#HOME_NETWORK}</td>
 * <td>DiskEvent's from another STB present in the Home Network.</td>
 * </tr>
 * <tr>
 * <td>SourceType.RECORDED<br>
 * </td>
 * <td>{@link ContentOriginType#LOCAL} & {@link ContentOriginType#HOME_NETWORK}</td>
 * <td>DiskEvent's aggregated from both Local STB and other STBs present in the
 * Home Network.</td>
 * </tr>
 * </table>
 * 
 * </p>
 * 
 * @see SearchFilter
 */
public abstract class ContentOriginFilter {

	/*
	 * protected constructor with default values.
	 */
	protected ContentOriginFilter() {
		/* Default constructor */
	}

	/**
	 * Method to get the <code>ContentOriginFilter</code> object with default
	 * values.
	 * 
	 * @param sourceType
	 *            {@link SourceType} for which origin configuration need to be
	 *            provided. <br>
	 *            Application can only provide one sourceType and not the mask
	 *            of multiple source types.
	 * 
	 * @throws IllegalArgumentException
	 *             If multiple source masks are provided by application or
	 *             invalid source type value is provided.
	 * 
	 * @return <code>ContentOriginFilter</code> object.
	 */
	public static ContentOriginFilter getContentOriginFilter(
			final int sourceType) {
		return new ContentOriginFilterImpl(sourceType);
	}

	/**
	 * Method to set the search origin for the selected source.
	 * 
	 * @param origin
	 *            - array of origin on which to perform search
	 *            {@link ContentOriginType#LOCAL} or
	 *            {@link ContentOriginType#REMOTE_NETWORK} or
	 *            {@link ContentOriginType#HOME_NETWORK} or any combination
	 * @throws IllegalArgumentException
	 *             - If input is other than the values specified above.
	 */
	public abstract void setOrigin(int[] origin);

	/**
	 * Method to get the source configured previously using
	 * {@link #getContentOriginFilter(int)}.
	 * 
	 * @return {@link SourceType}
	 */
	public abstract int getSourceType();

	/**
	 * Method to get the origin configured previously using
	 * {@link #setOrigin(int[])}
	 * 
	 * @return origin array of origin on which search is performed.
	 */
	public abstract int[] getOrigin();
}
//[FEATURE_GLOBAL_SEARCH_END]//
