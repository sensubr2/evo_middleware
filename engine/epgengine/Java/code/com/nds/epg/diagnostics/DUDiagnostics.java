package com.nds.epg.diagnostics;

import com.nds.epg.si.service.ServiceLocator;

public interface DUDiagnostics {
	/**
	 * Method returns the cfg version of the
	 * update loaded by EPG.
	 * 
	 * @param
	 * @return cfg version	 
	 */
	public int getCfgVersion();
	
	/**
	 * Method returns the update mode using which the
	 * update was loaded by EPG.Update mode can be UPDATE_MODE_FORCED, 
	 * UPDATE_MODE_STANDBY_REBOOT or UPDATE_MODE_USER_PREFERENCE defined
	 * in com.nds.epg.girgit.DuControl
	 * 
	 * @param
	 * @return update mode	 
	 */
	public int getUpdateMode();
	
	/**
	 * Method returns the girgit action. Girgit action can be
	 * GIRGIT_ACTION_LOAD_DU or GIRGIT_ACTION_REMOVE_DU defined in
	 * com.nds.epg.girgit.DuControl 
	 * 
	 * @param
	 * @return girgit action	 
	 */
	public int getGirgitAction();
	
	/**
	 * Method returns the start date of the
	 * update loaded by EPG.
	 * 
	 * @param
	 * @return start date	 
	 */
	public int getStartDate();
	
	/**
	 * Method returns the end date of the
	 * update loaded by EPG.
	 * 
	 * @param
	 * @return end date	 
	 */
	public int getEndDate();
	
	/**
	 * Method returns the service locator which was used
	 * to tune to get the DU data.
	 * 
	 * @param
	 * @return service locator	 
	 */
	public ServiceLocator getServiceLocator();
}
