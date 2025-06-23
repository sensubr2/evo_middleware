/* ***************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPGEngine
 *  Task/Module Name    :  com.nds.epg.system
 *  File Name           :  MediaControl.java
 *  Author              :  MohanT
 *  Originated          :
 *  Description         :
 ******************************************************************************/
package com.nds.epg.system;

/**
*<code>MediaControl</code> is a interface to retrieve or set media related persistent
*settings such as slide show delay.
*/
public interface MediaControl{

/**
*<p>
 *Method to get the current slide show delay value.</p>
 *@return --Delay duration in secs
 */
public byte getSlideShowDelay();

/**
 *<p>
 *Method to set the delay duration for slide show of images.
 *</p>
 *@params -delay -in secs
 *
 *@throws IllegalArgumentException - if duration is negative
 */
public void setSlideShowDelay(byte delay) throws
	IllegalArgumentException;

}



