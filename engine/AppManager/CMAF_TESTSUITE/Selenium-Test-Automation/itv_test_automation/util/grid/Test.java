package grid;

import java.io.IOException;
import java.net.URL;
import java.util.logging.Level;

import junit.framework.TestCase;

import org.openqa.selenium.By;
import org.openqa.selenium.NoSuchElementException;
import org.openqa.selenium.WebElement;
import org.openqa.selenium.logging.LogType;
import org.openqa.selenium.logging.LoggingPreferences;
import org.openqa.selenium.qtwebkit.QtWebKitDriver;
import org.openqa.selenium.remote.CapabilityType;
import org.openqa.selenium.remote.DesiredCapabilities;

public class Test extends TestCase {

	QtWebKitDriver driver;
	String hubURL = "http://10.100.89.52:9517";

	protected void setUp() throws Exception {
		// TODO Auto-generated method stub
		super.setUp();
		DesiredCapabilities capability = DesiredCapabilities.chrome();
		LoggingPreferences logs = new LoggingPreferences();
		Level level = Level.ALL;
		logs.enable(LogType.DRIVER, level);
		logs.enable(LogType.BROWSER, level);
		logs.enable(LogType.CLIENT, level);
		logs.enable(LogType.SERVER, level);
		capability.setCapability(CapabilityType.LOGGING_PREFS, logs);
		capability.setCapability("browserStartWindow", "*");
		driver = new QtWebKitDriver(new URL(hubURL), capability);
	}

	public void test() throws InterruptedException, IOException {
		final int[][][] pageArr = {{{0,0,0,0},{0,0},{0,0},{0,0}},{{0,0},{0,0,0,0,0,0,0,0}},{{0,0},{0}}};
//		final int[][][] pageArr = {{{0}}};
		final String id1 = "col", id2 = "status";
		StringBuilder idString = new StringBuilder();
		driver.get("http://10.100.89.23/cmaf_1_testappl.html");

		/*
		 * Logs logs = driver.manage().logs(); Set availableLogTypes =
		 * logs.getAvailableLogTypes();
		 * System.out.println("RTestTN.test() availableLogTypes " +
		 * availableLogTypes); LogEntries logEntries = logs.get(LogType.DRIVER);
		 * System.out.println("RTestTN.test() log entry " +
		 * logEntries.getAll());
		 */
		Thread.sleep(80000);
		try {

			WebElement element = null;
			System.out.println("Total number of pages : "+pageArr.length);
			for (int i = 0; i < pageArr.length; i++) {
				System.out.println("Page "+i+", number of sequences : "+pageArr[i].length);
				for (int j = 0; j < pageArr[i].length; j++) {
					System.out.println("Sequence "+j+", number of Tests : "+pageArr[i][j].length);
					for (int k = 0; k < pageArr[i][j].length; k++) {
						idString.delete(0, idString.length());
						idString.append(id1);
						idString.append(i);
						idString.append(j);
						idString.append(k);
						idString.append(id2);
						idString.trimToSize();
						element = driver.findElement(By.id(idString.toString()));
						System.out.println("page : "+i+", seq : "+j+", test : "+k+" = "+element.getText());
					}
				}
			}
		} catch (NoSuchElementException e) {
			System.out.println("not able to get results.");
			e.printStackTrace();
		}
	}

	protected void tearDown() throws Exception {
		// TODO Auto-generated method stub
		super.tearDown();
		driver.quit();
	}

}
