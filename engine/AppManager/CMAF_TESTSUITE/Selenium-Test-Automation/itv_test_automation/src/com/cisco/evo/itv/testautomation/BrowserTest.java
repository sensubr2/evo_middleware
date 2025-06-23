package com.cisco.evo.itv.testautomation;

import java.net.MalformedURLException;
import java.net.URL;
import java.util.Iterator;
import java.util.Set;

import org.openqa.selenium.JavascriptExecutor;
import org.openqa.selenium.WebDriver;
import org.openqa.selenium.qtwebkit.QtWebKitDriver;
import org.openqa.selenium.remote.DesiredCapabilities;
import org.reflections.Reflections;

import com.cisco.evo.itv.testautomation.test.EvoTestCase;

public class BrowserTest {

	public void startTestExecution(String[] args, MainConfig mconfig) {
        String hubURL = null;
        String outputPath = null;
        String inputPath = null;

        hubURL = args[0];
        outputPath = args[2];
        inputPath = "";

        DesiredCapabilities capability = new DesiredCapabilities();
        capability.setCapability("browserStartWindow", "*");
        capability.setCapability("browserClass",
            "WindowWithEmbeddedViewTestWidget");
        WebDriver driver = null;
        try {
            driver = new QtWebKitDriver(new URL(hubURL), capability);
        } catch (MalformedURLException e) {
            e.printStackTrace();
        }

        // Find all the test case and execute them
		executeTesCase(driver, outputPath, inputPath, mconfig);

        // Close the browser
        driver.quit();
        //((JavascriptExecutor) driver).executeScript("window.close()");

    }

    private void executeTesCase(WebDriver driver, String outputPath,
			String inputPath, MainConfig mconfig) {
        Reflections reflections = new Reflections("com.cisco.evo.itv.testautomation.test");

        Set < Class <? extends EvoTestCase >> subTypes = reflections
            .getSubTypesOf(EvoTestCase.class);

        System.out.println("subTypes = " + subTypes.size() + " " + subTypes.iterator().next());

        Iterator < Class <? extends EvoTestCase >> itr = subTypes.iterator();
        while (itr.hasNext()) {
            Class <? > cl = itr.next();
            System.out.println("Class Name = " + cl.getName());
            try {
                EvoTestCase testCase = (EvoTestCase) Class
                    .forName(cl.getName()).newInstance();
                if (driver != null) {
					testCase.setUp(outputPath, inputPath, mconfig);
                    testCase.test(driver);
                    testCase.tearDown();
                    driver.quit();
                }
            } catch (InstantiationException e) {
                e.printStackTrace();
            } catch (IllegalAccessException e) {
                e.printStackTrace();
            } catch (ClassNotFoundException e) {
                e.printStackTrace();
            }
        }
    }

}
