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
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  java.applet.AudioClip object implementation
*  File Name           :  AudioClip.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   gibsonw  $$Date:   Sep 24 2003 09:53:22  $
*
******************************************************************************/

package java.applet;

/**
 * <p>The <code>AudioClip</code> interface is a simple abstraction for
 * playing audio clips. These are MPEG audio PES streams, using layer I or
 * layer II encoding. Only one audio clip can be active. If a clip is playing,
 * and another is started, the current clip will be terminated.</p>
 *
 * <h3>Local Methods not implemented</h3>
 *
 * <li><code>  loop() </code></li>
 */
public interface AudioClip 
{
    /**
     * Starts playing this audio clip. Each time this method is called,
     * the clip is restarted from the beginning.
     */
	public
    void play();

    /**
     * Stops playing this audio clip.
     */
	public
    void stop();
}
