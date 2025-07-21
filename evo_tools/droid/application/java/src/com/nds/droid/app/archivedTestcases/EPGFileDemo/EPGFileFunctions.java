package com.nds.droid.app.testcases.EPGFileDemo;

import java.io.IOException;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droidFileOpr.DroidFileOpr;

public class EPGFileFunctions extends TestCase {

	private byte[] bData = { 55, 66, 66, 68, 69, 45, 79, 89, 90, 91, 92, 89, 6,
			1, 3, 4, 6, 2, 6, 6 };
	private byte[] bout = new byte[25];
	private int iLength;
	private int iOffset;

	public boolean init(String sequenceId, TestCaseParam param) {

		DroidFileOpr file = DroidFileOpr.getInstance();

		try {
			int status = file.open("xyz.txt", "a+");
			System.out.println("file create status " + status);
			status = file.write(bData, bData.length, 1);
			System.out.println("[DROID] file write  status --->  " + status);
			status = file.seek(DroidFileOpr.SEEK_SET, 0);
			System.out.println("[DROID]  file seek  status " + status);
			status = file.read(bout, bData.length, 1);
			for (int i = 0; i < bout.length; i++) {
				System.out.println("[DROID]  OUT put  " + bout[i]);
			}
			System.out.println("[DROID]  file read   status " + status);

			status = file.close();
			System.out.println("[DROID]  file close  status " + status);
			status = file.delete();
			System.out.println("[DROID]  file delete status " + status);

		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException ");
		} catch (IOException e) {
			TestLog.info("IOException ");
		}

		return true;
	}

	public void execute() {

		setResult(PASS);
	}

	public void unInit() {

	}

}
