package com.cisco.evo.itv.testautomation.test;

import java.util.Enumeration;

import org.openqa.selenium.NoSuchElementException;
import org.openqa.selenium.WebElement;
import org.openqa.selenium.remote.RemoteWebDriver;

import com.cisco.evo.itv.testautomation.Config;
import com.cisco.evo.itv.testautomation.Report;
import com.cisco.evo.itv.testautomation.Test;

/**
 * Can be used to execute all basic CMAF test cases. 
 *
 */
public class CmafTest implements Test {

	public Report[] executeTest(RemoteWebDriver webDriver, Config[] configArr) {
		Enumeration e;
		Report[] reports = null;
		System.out.println("CmafTest.executeTest() !!");
		if(configArr != null && configArr.length > 0){
			reports = new Report[configArr.length];
			
			for(int i=0; configArr != null && i<configArr.length; i++){
				System.out.println("url : "+configArr[i].getUrl()+", wait millisec : "+configArr[i].getWaitForMilliSeconds());
				webDriver.get(configArr[i].getUrl());
				try{
					Thread.sleep(configArr[i].getWaitForMilliSeconds());
				}catch(InterruptedException ex){
					System.out.println("CmafTest.executeTest() : interupted from sleep, continuing. : "+ex.getMessage());
				}
				
				reports[i] = new Report();
				reports[i].setPage(configArr[i].getUrl());
				reports[i].setTestCaseName(configArr[i].getTestCaseName());
				reports[i].setResult(true);
				e = configArr[i].getElementIDs();
				System.out.println("CmafTest.executeTest() : verifying results.");
				while(e != null && e.hasMoreElements()){
					String key = (String)e.nextElement();
					try {
						WebElement element = webDriver.findElementById(key);
						if(!element.getText().equals(configArr[i].getElementValue(key))){
							reports[i].setResult(false);
							reports[i].addFailureDescription(key+":"+element.getText());
						}
					} catch (NoSuchElementException ex) {
						System.out.println("element ["+key+"] not found, considering the test a failure., "+ex.getMessage());
						reports[i].setResult(false);
						reports[i].addFailureDescription("element ["+key+"] not found");
						break;
					}
					
				}
			}
		}
		return reports;
	}
}
