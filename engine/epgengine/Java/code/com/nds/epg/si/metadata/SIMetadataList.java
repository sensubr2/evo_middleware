/****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.si.metadata
 *  File Name           :  SIMetadataList.java
 *  Author              :  Surendra Singh
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.si.metadata;

import com.nds.core.util.List;

/**
 * <code>SIMetadataList</code> provides interface to application for accessing
 * the list of SI Meta data{@link SIMetadata} which could be returned as part of
 * the response
 * {@link SIMetadataRequestListener#notifySIMetadataResponse(SIMetadataResponseEvent)}
 * .
 * 
 * @see SIMetadataRequestListener
 * @see SIMetadataResponseEvent
 */
public interface SIMetadataList extends List {

}
