//[FEATURE_DUPM_SUPPORT_START]//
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
 *  Task/Module Name    :  com.nds.epg.user.upm
 *  File Name           :  PropertyChangeListener.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :  
 *
 *  Description         : Interface to deal with User Profile property changes
 *
 ******************************************************************************/
package com.nds.epg.user.upm;

/**
 * <code>PropertyChangeListener</code> interface is used to notify the user
 * profile property changes.
 * 
 * <P>
 * Application will get notified with the registered listener via
 * {@link UserProfileProvider#addPropertyChangeListener(int[], PropertyChangeListener)}
 * </P>
 */
public interface PropertyChangeListener {
	/**
	 * Method to notify when the property got changed
	 * 
	 * @param event
	 */
	public void notifyPropertyChange(final PropertyChangeEvent event);
}
//[FEATURE_DUPM_SUPPORT_END]//
