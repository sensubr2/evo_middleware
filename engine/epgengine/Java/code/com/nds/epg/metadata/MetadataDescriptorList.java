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
 *  File Name           :  MetadataDescriptorList.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

import com.nds.epg.appbase.ListIterator;

/**
 * <code>MetadataDescriptorList</code> provides interface to application for
 * accessing the list of {@link MetadataDescriptor} which could be returned as
 * part of the
 * {@link MetadataRequestListener#notifyMetadataResponse(MetadataResponseEvent)}
 * response.
 * 
 * <p>
 * <code>MetadataDescriptorList</code> provides a list of
 * {@link MetadataDescriptor} objects.
 * </p>
 * 
 * <p>
 * <table border="2" bordercolor="#336699" cellpadding="2" cellspacing="2" * width="100%" summary="This table gives mapping between the requestType that if passed by application, would result in the the corresponding list.">
 * <CAPTION><EM>This table gives mapping between the
 * requestType that if passed by application, would result in the the
 * corresponding list.</EM></CAPTION>
 * <tr>
 * <th bgcolor="#cccccc">Request type</th>
 * <th bgcolor="#cccccc">Returned list</th>
 * </tr>
 * <tr>
 * <td>{@link RequestInfo#CLASSIFICATION_DETAIL}<br>
 * {@link RequestInfo#CONTENT_DETAIL} <br>
 * {@link RequestInfo#CONTENT_OFFER_PROPERTY}<br>
 * {@link RequestInfo#CATALOGUE_ID}</td>
 * <td>MetadataDescriptorList with {@link MetadataDescriptorList#size()} as 1</td>
 * </tr>
 * <tr>
 * <td>{@link RequestInfo#CLASSIFICATION_HIERARCHY}<br>
 * {@link RequestInfo#CONTENT_DELIVERY} <br>
 * {@link RequestInfo#CONTENT_OFFER_LIST}</td>
 * <td>MetadataDescriptorList with {@link MetadataDescriptorList#size()} may be
 * greater than 1 based on the number of instances present.</td>
 * </tr>
 * </table>
 * </p>
 * 
 * @see MetadataRequestListener
 * @see MetadataResponseEvent
 */
public interface MetadataDescriptorList extends ListIterator {

}
