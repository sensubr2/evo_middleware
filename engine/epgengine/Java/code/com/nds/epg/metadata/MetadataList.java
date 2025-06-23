/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.metadata
 *  File Name           :  MetadataList.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

import com.nds.core.util.PageConfig;
import com.nds.core.util.PageList;

/**
 * <code>MetadataList</code> is a generic interface for all metadata list which
 * could be returned by {@link MetadataDescriptor#getProperty(int)}.
 * 
 * <p>
 * Possible metadata list are:
 * <ol>
 * <li>{@link AwardInfo}</li>
 * <li>{@link Keyword}</li>
 * <li>{@link Credit}</li>
 * <li>{@link CriticsReview}</li>
 * <li>{@link Media}</li>
 * <li>{@link Classification}</li>
 * <li>{@link ContentDelivery}</li>
 * <li>{@link BaseOffer}</li>
 * <li>{@link SubtitleLang}</li>
 * <li>{@link WebKey}</li>
 * <li>{@link Genre}</li>
 * </ol>
 * 
 * Hence for MetadataList Iterator with either of above metadata object will be
 * returned to application.
 * </p>
 * 
 * <p>
 * As metadata list are synchronous list and the list content are already cached
 * in STB, application can get these results in page by page.<br>
 * For getting the page flexibility application shall provide the page size and
 * the page start index using {@link PageConfig} interface. <br>
 * </p>
 * 
 * @see PageConfig
 */
public interface MetadataList extends PageList {

	/**
	 * Method returns the total number of records available for this list.
	 * 
	 * <p>
	 * {@link #getTotalCount()} may return different value compared to
	 * {@link PageList#size()} method. <br>
	 * {@link PageList#size()} will return the number of elements which was previously
	 * queried by application using {@link PageConfig#setSize(int)} whereas
	 * {@link #getTotalCount()} provides application with the total number of
	 * records that can be fetched by application.
	 * </p>
	 * 
	 * @return the totalSize
	 */
	public int getTotalCount();
}
