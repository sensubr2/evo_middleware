/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VM Engine
 *  Task/Module Name    :  com.nds.core.media
 *  File Name           :  SessionParameters.java
 *  Author              :  Vijay Prakash
 *  Originated          :  
 *
 ******************************************************************************/

package com.nds.core.media;

/**
 * This <code>SessionParameters</code>class is used to hold the generic
 * session related parameter. <br>
 * For HTTP Playback, Application uses {@link HTTPSessionParameters} to 
 * set parameters such as HTTP_TIMEOUT.
 */
public abstract class SessionParameters {

	protected SessionParameters() {
		/* Default constructor */
	}
}
