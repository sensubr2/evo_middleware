//[FEATURE_MEDIA_EXTENDER_START]//
/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPGEngine
 *  Task/Module Name    :com.nds.core.dlna
 *  File Name           :  DLNAPlayListQueryListener.java
 *  Author              :
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.dlna;

/**
 *
 * <p>
 * <code>DLNAPlayListQueryListener</code> interface is used to provide response
 * event for the playlist query made by EPG. The response is given as
 * <code> DLNAPlayListQueryResponse</code>. </p>
 * <p>
 * This listener should be resgistered through
 * {@link DLNADeviceBrowser#queryPlayListData(BrowseRequestParams, HNDObject, DLNAPlayListQueryListener)}
 * </p>
 */

public interface DLNAPlayListQueryListener{

/**
 * Response notification to Application for the playlist query.
 *
 * @param event
 *			  {@link DLNAPlayListQueryResponse}
 */

public void queryResponseReceived(DLNAPlayListQueryResponse event);
}

//[FEATURE_MEDIA_EXTENDER_END]//

