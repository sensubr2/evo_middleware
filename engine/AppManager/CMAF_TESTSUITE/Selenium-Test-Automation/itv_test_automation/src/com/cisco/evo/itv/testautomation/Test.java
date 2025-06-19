package com.cisco.evo.itv.testautomation;

import org.openqa.selenium.remote.RemoteWebDriver;
/**
 * All tests implement this interface. 
 *
 */
public interface Test {

	 Report[] executeTest(RemoteWebDriver webDriver, Config[] configArr);
}
