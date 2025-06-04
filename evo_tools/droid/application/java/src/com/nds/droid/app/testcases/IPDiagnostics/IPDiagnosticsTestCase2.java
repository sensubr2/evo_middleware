/* ***************************************************************************
 *  Created on Dec 15, 2011
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  IPDiagnostics
 *  File Name           :  IPDiagnosticsTestCase2.java
 *  Author              :  Roshini Hegde
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.IPDiagnostics;

import java.net.Inet6Address;
import java.net.Inet4Address;
import java.net.InetAddress;
import java.net.UnknownHostException;
import com.nds.core.ip.IPDiagnostics;
import com.nds.core.ip.IPException;
import com.nds.core.ip.IPManager;
import com.nds.core.ip.InetAddressList;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;


/* TestCase to get the DHCP Inet Addresslist with default interface type */
public class IPDiagnosticsTestCase2 extends TestCase {

	private IPDiagnostics ipDiagnostics = null;
	private InetAddressList inetAddressList = null;
	private InetAddress inetAddress = null;

	public boolean init(String Id, TestCaseParam param) {
		boolean ret = true;
		try {
			ipDiagnostics = IPManager.getInstance().getIPDiagnostics();
		} catch (IPException e) {
			TestLog.info(" === init():IPException thrown ===");
			e.printStackTrace();
			ret = false;
		}
		return ret;
	}

	public void execute() {

		try {
			inetAddressList = ipDiagnostics
					.getDHCPInetAddress(IPDiagnostics.STB_DEFAULT_INTERFACE);
		} catch (IllegalArgumentException e) {
			TestLog
					.info(" === execute()DHCPInet :IllegalArgumentException thrown ===");
			e.printStackTrace();
		} catch (IPException e) {
			TestLog.info(" === execute()DHCPInet:IPException thrown ===");
			e.printStackTrace();
		}

		if (inetAddressList != null && inetAddressList.size() != 0) {
			TestLog.info("Size of InetAddress List is " + inetAddressList.size());

			for (int index = 0; index < inetAddressList.size(); index++) {
				byte[] dhcpInet = ((InetAddress) inetAddressList
						.elementAt(index)).getAddress();
				String dhcpInetAddress = null;
				try {
					inetAddress = InetAddress.getByAddress(dhcpInet);
					if (inetAddress != null) {
						if (inetAddress instanceof Inet4Address) {
							dhcpInetAddress = (String) ((Inet4Address) inetAddress)
									.getHostAddress();
						} else {
							dhcpInetAddress = (String) ((Inet6Address) inetAddress)
									.getHostAddress();
						}

						if (dhcpInetAddress != null) {
							TestLog.info("The DHCP Inet Address " + index + " "
									+ "is" + dhcpInetAddress);
							setResult(PASS);
						} else {
							TestLog.info(" DHCP Inet Address is null ");
							setResult(FAIL);
						}
					}
				} catch (UnknownHostException e) {
					TestLog
							.info(" === execute()DHCPInet: UnknownHostException thrown ===");
					setResult(FAIL);
				} catch (Exception e) {
					TestLog.info(" === execute()DHCPInet: Exception thrown ===");
					e.printStackTrace();
					setResult(FAIL);
				}
			}
		}
	}

	public void unInit() {
		TestLog.info(" === In UnInit ===");
	}
}
