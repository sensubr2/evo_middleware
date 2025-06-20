package com.cisco.evo.itv.testautomation;

import java.io.File;
import java.io.FileFilter;
import java.io.FileWriter;
import java.io.IOException;
import java.io.InputStream;
import java.net.MalformedURLException;
import java.net.URL;
import java.net.URLConnection;
import java.util.Vector;
import java.util.logging.Level;

import org.openqa.selenium.WebDriverException;
import org.openqa.selenium.logging.LogType;
import org.openqa.selenium.logging.LoggingPreferences;
import org.openqa.selenium.qtwebkit.QtWebKitDriver;
import org.openqa.selenium.remote.CapabilityType;
import org.openqa.selenium.remote.DesiredCapabilities;
import org.openqa.selenium.remote.RemoteWebDriver;

/**
 * executes all test pages and generates the report data.
 *
 */
public class ITVTestExecutor implements Runnable {

    private static final String SERVER_IP_PORT = "10.197.36.188:4000";
    private static final String KEY_CODE = "KEY_CLEAR";

    private static final String CONFIG_FILE_EXTENTION = ".json";
    private static final JsonFileFilter JSON_FILE_FILTER = new JsonFileFilter();
    private static Vector reportNodes;
    private static File[] configFiles = null;
    private static File mainConfigFile = null;
    private static RemoteWebDriver webDriver = null;
    private static MainConfig mconfig;

    //args[0] :box ip:port
    //args[1] :config folder // extend these for multiple TCs
    //args[2] :report folder
    public static void main(String[] args) {

        boolean resJasmineTCs = false;

        System.out.println("ITVTestExecutor.main() : arg[0]" + args[0] + " ,arg[1] " + args[1] + " ,arg[2] " + args[2]);

        mconfig = MainConfig.prepareMainConfigFromJSON(args[1].concat("//TestCaseMapper.json"));
        if(mconfig == null) {
            System.out.println("ITVTestExecutor.main() : main config file NOT found at [" + args[1] + "//TestCaseMapper.json" + "]");
            return;        	
        }

        System.out.println( "mconfig.getserverIPAddress : "+ mconfig.getserverIPAddress() +

        					" , mconfig.getJasmineReportFilePath" + mconfig.getJasmineReportFilePath() +
        					" , mconfig.getserverIPAddress : "+ mconfig.getJSPAURL());

        resJasmineTCs = checkJasmineTestCases(args);
        if (resJasmineTCs == false) return;


        Thread worker = null;

        if (args == null || args.length < 3) {
            System.out.println("ITVTestExecutor.main() : no arguments supplied.");
        }else if (null == (configFiles = getConfigFiles(args[1])) || configFiles.length == 0) {
			System.out.println("ITVTestExecutor.main() : test config files NOT found at ["+args[1]+"]");
        } else if (null == (webDriver = getWebDriver(args[0]))) {
            System.out.println("ITVTestExecutor.main() : could not create web driver instance.");
        } else {

           

            reportNodes = new Vector();
            worker = new Thread(new ITVTestExecutor());
            worker.start();
            try {
                worker.join();
            } catch (InterruptedException ex) {
                System.out.println("ITVTestExecutor.main() : worker thread interrupted, closing driver connection. : " + ex.getMessage());
            } finally {
                System.out.println("ITVTestExecutor.main() : FINALLY CALLED  : ");
                System.out.println("ITVTestExecutor.main() : quiting web driver.");
                webDriver.quit();
                System.out.println("ITVTestExecutor.main() : generating report.");
                String reportStr = Report.generateReport(reportNodes.iterator());
                percistTestReport(reportStr, args[2]);
                System.out.println("ITVTestExecutor.main() : end.");
            }

            generateExitKey();

        }
    }

    private static boolean checkJasmineTestCases(String[] args) {
        // check if the file exists. If not, run Jasmine TCs.
		File reportFile = new File(mconfig.getJasmineReportFilePath());

        try {
            System.out.println("checkJasmineTestCases() examining file : " + reportFile.getCanonicalPath());
        } catch (IOException e) {
            System.out.println("checkJasmineTestCases(). unable to create report. : " + e.getMessage());
        }

        FileWriter fWriter = null;


        if (reportFile.isFile()) {
            System.out.println("checkJasmineTestCases() JasmineJspaReport.xml File exists . : ");
            return true; // file exists, no need to execute the jasmine TCs
        } else {
            System.out.println("checkJasmineTestCases() JasmineJspaReport.xml File doesnt exist ");

			(new BrowserTest()).startTestExecution(args, mconfig);

            // Jasmine TestReport generated, Exit this App now.
            generateExitKey();
        }

        return false;
    }


    private static void percistTestReport(String report, String reportLoc) {
        File reportFile = new File(reportLoc);
        FileWriter fWriter = null;
        if (reportFile.exists() && reportFile.isDirectory()) {
            reportFile = new File(reportFile, "report.json");
        }

        reportFile.delete();
        try {
            System.out.println("ITVTestExecutor.percistTestReport() writing to file : " + reportFile.getCanonicalPath());
            reportFile.createNewFile();
            fWriter = new FileWriter(reportFile);
            fWriter.write(report);
        } catch (IOException e) {
            System.out.println("ITVTestExecutor.percistTestReport(). unable to create report. : " + e.getMessage());
        } finally {
            try {
                if (null != fWriter)
                    fWriter.close();
            } catch (IOException e) {
                System.out.println("ITVTestExecutor.percistTestReport(). unable to close file. : " + e.getMessage());
            }
        }

    }

    private static void executeAllTests(Test test, File[] configFiles, RemoteWebDriver webDriver) {
        Report[] report;

        for (int i = 0; i < configFiles.length; i++) {
            report = test.executeTest(webDriver, Config.prepareConfigFromJSON(configFiles[i]));
            reportNodes.add(Report.createReportNode(report, configFiles[i].getParent(), configFiles[i].getName()));
        }

    }

    private static File[] getConfigFiles(String path) {
        File[] filesArr = null;
        File configLoc = new File(path);
        if (configLoc.isDirectory()) {

            filesArr = configLoc.listFiles(new FileFilter() {
                public boolean accept(File f) {
                    boolean res = false;

                    if (f.isDirectory()) {
                        File[] jsonFArr = null;

                        res = (null != (jsonFArr = f.listFiles(JSON_FILE_FILTER)) && jsonFArr.length > 0);

                    }

                    System.out
                        .println("FileFilter.accept() : " + f.getName() + " : " + res);
                    return res;
                }
            });
        }

        return filesArr;
    }


   

    private static RemoteWebDriver getWebDriver(String boxUrl) {
        RemoteWebDriver driver = null;

        DesiredCapabilities capability = DesiredCapabilities.chrome();
        LoggingPreferences logs = new LoggingPreferences();
        Level level = Level.ALL;
        logs.enable(LogType.DRIVER, level);
        logs.enable(LogType.BROWSER, level);
        logs.enable(LogType.CLIENT, level);
        logs.enable(LogType.SERVER, level);
        capability.setCapability(CapabilityType.LOGGING_PREFS, logs);
        capability.setCapability("browserStartWindow", "*");
        try {
            driver = new QtWebKitDriver(new URL(boxUrl), capability);
        } catch (MalformedURLException e) {
            System.out.println("ITVTestExecutor.getWebDriver() : invalid url " + boxUrl + ", " + e.getMessage());
        } catch (WebDriverException e) {
            System.out.println("ITVTestExecutor.getWebDriver() : unable create driver instance. " + e.getMessage());
        }

        return driver;
    }

    public void run() {
        String className = null;

        for (int i = 0; i < configFiles.length; i++) {
            className = configFiles[i].getName();
            System.out.println("ITVTestExecutor.main() : looking up class [" + className + "]");

            try {
                Class testClass = Class.forName(className);
                Object testObj = testClass.newInstance();
                if (testObj instanceof Test) {
                    executeAllTests((Test) testObj, configFiles[i].listFiles(JSON_FILE_FILTER), webDriver);
                } else {
                    System.out.println("ITVTestExecutor.main() : Unknown type of test case, cannot execute it.");
                    System.out.println("ITVTestExecutor.main() : test Class must implement 'com.cisco.evo.itv.testautomation.TestCase'");
                }

            } catch (ClassNotFoundException e) {
                System.out.println("ITVTestExecutor.main() Test [" + className + "] not found. : " + e.getMessage());
            } catch (IllegalAccessException e) {
                System.out.println("ITVTestExecutor.main() Unable to instantiate Test [" + className + "] : " + e.getMessage());
            } catch (InstantiationException e) {
                System.out.println("ITVTestExecutor.main() Unable to instantiate Test [" + className + "] : " + e.getMessage());
            }
        }

    }


    private static class JsonFileFilter implements FileFilter {
        public JsonFileFilter() {}
        public boolean accept(File fName) {
            return (fName.isFile() && fName.getName().endsWith(CONFIG_FILE_EXTENTION));
        }
    }

    private static void generateExitKey() {
        try {
            //Ask Server to send a EXIT/BACK KEY to exit HTML testsuite.
            System.out.println("ITVTestExecutor.main() : generating key to server - http://" + SERVER_IP_PORT + "/sendkey?KeyID=" + KEY_CODE);

            URLConnection connection = new URL("http://" + SERVER_IP_PORT + "/sendkey?KeyID=" + KEY_CODE).openConnection();
            connection.setRequestProperty("Accept-Charset", "UTF-8");
            InputStream response = connection.getInputStream();
            System.out.println(" Done !!");

        } catch (IOException e) {
            System.out.println("ITVTestExecutor.main(). unable to send key to server : " + e.getMessage());
        }
    }
}
