/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   MHC Droid
 *  Task/Module Name        :   com.nds.droid.app.testcases.OTTDrmVod
 *  File Name               :   DRMVODSuite.java
 *  Author                  :   Manjunath B
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTDrmVod;

import com.nds.droid.framework.util.TestLog;
import com.nds.core.ip.IPDiagnostics;
import com.nds.core.ip.IPException;
import com.nds.core.ip.IPManager;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.MonitorSITableStatusListener;
import com.nds.epg.si.SIManager;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.FrontEndType;
import com.nds.epg.system.transportstream.IPDeliveryDescriptor;
import com.nds.epg.system.transportstream.SignalLockStatusListener;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.TunerStatus;

/**
 * 
 * 
 *
 *
 *
 *
 */
public class DRMVOD_signalLock implements SignalLockStatusListener
{
	public static boolean isSignalLocked;
	private IPDiagnostics ipDiagnostics;
	private int connectionStatus;
	private TransportStreamManager TP_SRM_MGR;
	private String className = "DRMVOD_signalLock: ";
	private SIManager SI_MGR = SIManager.getInstance();
	private boolean GOT_NIT;
	private boolean GOT_BAT;
	IPDeliveryDescriptor IP_DESC = null;

	public void doSignalLock()
	{
		try 
		{
			ipDiagnostics = IPManager.getInstance().getIPDiagnostics();
			connectionStatus = ipDiagnostics.getIPConnectionStatus();
			System.out.println(className + "doSignalLock: connectionStatus:" + connectionStatus);

			if (connectionStatus == IPDiagnostics.IP_STATUS_SUCCESS)
			{
				TP_SRM_MGR = TransportStreamManager.getInstance();
				int[] frontEndType = null;
				frontEndType = new int[] { FrontEndType.IP };
				
				SystemManager.getInstance().setSelectedFrontEndTypes(frontEndType, true);
				int frontendVal = 2;
				
				TP_SRM_MGR.registerSignalListener(TransportStreamManager.TUNER_1, this);
				System.out.println(className + "doSignalLock: TransportStreamName:" + (TP_SRM_MGR.getDefaultTransportStream(frontendVal)).getTransportStreamName());

				TP_SRM_MGR.selectTransportStream(TransportStreamManager.TUNER_1, TP_SRM_MGR.getDefaultTransportStream(frontendVal));
				System.out.println(className + "doSignalLock: Registered signal listener");

				GOT_NIT = SI_MGR.getSITableLoadStatus(MonitorSITableStatusListener.NIT_TABLE_ID);
				GOT_BAT = SI_MGR.getSITableLoadStatus(MonitorSITableStatusListener.BAT_TABLE_ID);
				System.out.println(className + "doSignalLock: BAT_TABLE_ID:" + GOT_BAT + " NIT_TABLE_ID:" + GOT_NIT);
				
				if (GOT_NIT && GOT_BAT) 
				{
					System.out.println(className + "doSignalLock: GOT_NIT and GOT_BAT");
					SystemManager.getInstance().setupDone();
				}
				
				frontEndType = new int[] { FrontEndType.IP };
				SystemManager.getInstance().setSelectedFrontEndTypes(frontEndType, true);
				System.out.println(className + "doSignalLock: frontEndType IP set Success");
			}
			else
			{
				System.out.println(className + "doSignalLock: !!!!! IP is not connected");
			}
		} 
		catch (IPException e)
		{
			System.out.println(className + "doSignalLock: !!!!! IPException:" + e.getMessage());
		}
		catch (PersistentStoreException e) 
		{
			System.out.println(className + "doSignalLock: !!!!! PersistentStoreException:" + e.getClass().getName());
		} 
		catch (InvalidParameterException e)
		{
			System.out.println(className + "doSignalLock: !!!!! InvalidParameterException:" + e.getMessageId());
		} 
		catch (TransportStreamException e)
		{
			System.out.println(className + "doSignalLock: !!!!! TransportStreamException:" + e.getMessageId());
		}
		catch (Exception e)
		{
			System.out.println(className + "doSignalLock: !!!!! Exception:" + e.getClass().getName());
		}
	}

	public void signalLockStatus(int tunerID, int lockStatus) 
	{
		System.out.println(className + "***** Recieved SignalLock notification *****, lockStatus:" +lockStatus);

		if (lockStatus == TunerStatus.NOT_LOCKED)
		{
			System.out.println("signalLockStatus: !!!!! Signal is Not locked");

		}
		else
		if (lockStatus == TunerStatus.LOCKED)
		{
			try 
			{
				isSignalLocked = true;
				System.out.println("signalLockStatus: <<<<< Signal is Locked >>>>>");
				TP_SRM_MGR.deRegisterSignalListener(TransportStreamManager.TUNER_1, this);
			} 
			catch (InvalidParameterException e)
			{
				System.out.println(className + "signalLockStatus: !!!!! InvalidParameterException: " +e.getMessageId());
			}
		}
	}
}
