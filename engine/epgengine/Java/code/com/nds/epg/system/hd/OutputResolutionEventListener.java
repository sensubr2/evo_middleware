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
 *  Project Name        :  NDS Core EPG Engine - Interface
 *  Task/Module Name    :  com.nds.epg.system.hd
 *  File Name           :  OutputResolutionEventListener.Java
 *  Author              :  Dipankar Dey
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.system.hd;

/**
 * Derive from this to implement an Output resolution listener. When the hidef
 * output resolution changes the callback method will be called.
 */
public interface OutputResolutionEventListener {
	
	
	
	/**
	 * Implement this call back to handle the output resolution change events
	 * 
	 * @param newResolution The new Video Mode set for the display device
	 * 						if the resolution change was successful or the
	 * 						incompatible resolution
	 * @param result A boolean value indicating if the resolution change was
	 *               successful or not. TRUE if succesful, FALSE otherwise
	 */
	public void resolutionChanged(int newResolution, int result);
}
