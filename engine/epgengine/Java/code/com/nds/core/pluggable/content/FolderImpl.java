/* ***************************************************************************
 *  Copyright (c) 2017  : CISCO systems.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Core EPG Engine
 *  Task/Module Name    :  com.nds.core.pluggable.device.content
 *  File Name           :  FolderImpl.java
 *  Author              :  Sunil SH
 *  Originated          :
 *
 *
 ******************************************************************************/
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_START]//
package com.nds.core.pluggable.content;

/**
 * <p>
 * <code>FolderImpl</code> is an implementation of Folder interface class.
 * </p>
 */
public class FolderImpl extends ContenImpl implements Folder {

	private int isEmpty = 0;

	public boolean isEmpty() {
		return (isEmpty == 0) ? false : true;
	}

}
//[FEATURE_USB_MEDIAPLAYBACK_SUPPORT_END]//
