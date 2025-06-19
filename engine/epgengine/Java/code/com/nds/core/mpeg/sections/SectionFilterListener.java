/********************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  MPEG                                                 *
 *  Task/Module Name    :  com.nds.core.mpeg.sections                           *
 *  File Name           :  SectionFilterListener.java                           *
 *  Author              :  Kunal Kishor                                         *
 ********************************************************************************/
package com.nds.core.mpeg.sections;

/**
 * <code>SectionFilterListener</code> interface is used to notify the
 * Application that whenever there is change in filter status or new section is acquired.
 * 
 * <p>
 * Application starts the section acquisition on calling
 * {@link SectionFilter#start} method on <code>SectionFilter</code> object. 
 * </p>
 * 
 *  Middle ware notify as Section Filter notification on below scenario <br>
 * <li>New section is acquired</li> <li>Time out for a particular section</li>
 * <li>Last section is acquired</li> </p>
 * 
 * @see SectionFilter#start()
 * @see SectionFilter#stop()
 */
public interface SectionFilterListener {
	/**
	 * Notification to Application that section acquired or timeout happens.
	 * 
	 * @param filterStatus
	 *            - object of <code>FilterStatus</code> .
	 * 
	 */
	public void notifySectionFilterUpdate(FilterStatus filterStatus);
}
