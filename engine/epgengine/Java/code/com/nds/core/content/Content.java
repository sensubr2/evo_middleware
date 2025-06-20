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
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.globalsearch.content
 *  File Name           :  Content.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 *
 ******************************************************************************/
package com.nds.core.content;

/**
 * <code>Content</code> is the basic interface that represents the TV
 * contents.
 *
 * <p>
 * <code>Content</code> defines the all possible media that can be played on
 * STB. <br>
 * <code>Content</code> could be of following types:
 * <ol>
 * <li> Broadcast Contents.</li>
 * <li> Recorded Contents.</li>
 * <li> Downloaded Contents. </li>
 * <li> Video On Demand Contents. </li>
 * <li> Progressive Download Contents. </li>
 * <li> DLNA Contents. </li>
 * <li> Purchase History Contents. </li>
 * </ol>
 * <code>Content</code> could originate from:
 * <ol>
 * <li> Local STB.</li>
 * <li> Home Network. Ex: Multi-room DVR, Companion Devices.</li>
 * <li> Remote Network. Ex: Network PVR.</li>
 * </ol>
 * </p>
 *
 */
public interface Content {

	/**
	 * Method returns the source of <code>Content</code>.
	 *
	 * @return sourceType {@link ContentSourceType}
	 */
	public int getSource();

	/**
	 * Method returns where the <code>Content</code> originated from.
	 *
	 * @return originType {@link ContentOriginType}
	 */
	public int getOrigin();

}
