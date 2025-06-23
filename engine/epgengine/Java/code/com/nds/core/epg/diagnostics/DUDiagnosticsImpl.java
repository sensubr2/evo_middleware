//FEATURE_DU_TARGETING_START
package com.nds.core.epg.diagnostics;

import com.nds.core.epg.si.service.DVBServiceLocatorImpl;
import com.nds.epg.diagnostics.DUDiagnostics;
import com.nds.epg.si.service.ServiceLocator;

public class DUDiagnosticsImpl implements DUDiagnostics { 	
	private ServiceLocator servLoc;
	private int cfgVer;
	private int girgitAction;
	private int updateMode;	
	private int startDate;
	private int endDate;
	
	public DUDiagnosticsImpl()
	{
		servLoc = new DVBServiceLocatorImpl();
		cfgVer = -1;
		girgitAction = -1;
		updateMode = -1;
		startDate = -1;
		endDate = -1;
	}
	
	public int getCfgVersion() {		
		return cfgVer;
	}

	public int getGirgitAction() {		 
		return girgitAction;
	}

	public int getUpdateMode() {		
		return updateMode;
	}
	
	public int getStartDate() {		
		return startDate;
	}
	
	public int getEndDate() {		
		return endDate;
	}

	public ServiceLocator getServiceLocator() {		
		return servLoc;
	}	
}
//FEATURE_DU_TARGETING_END
