package com.cisco.evo.util;

import java.io.BufferedReader;
import java.io.BufferedWriter;
import java.io.DataInputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileNotFoundException;
import java.io.FileOutputStream;
import java.io.FileWriter;
import java.io.IOException;
import java.io.InputStreamReader;
import java.nio.channels.FileChannel;

public class CiscoFileUtil {

	public static String getFileData(String fileName) {
		FileInputStream f;
		String strFull = null;
		try {
			f = new FileInputStream(fileName);
			DataInputStream in = new DataInputStream(f);
			BufferedReader br = new BufferedReader(new InputStreamReader(in));
			String strLine;
			strFull = new String();
			while ((strLine = br.readLine()) != null) {
				strFull += strLine + "\n";
			}
			f.close();
		} catch (FileNotFoundException e) {
			System.out.println("FileUtil - " + "getFileData - "
					+ "Unable to find file: " + fileName);
			e.printStackTrace();
		} catch (IOException e) {
			System.out.println("FileUtil - " + "getFileData - "
					+ "Unable to open file: " + fileName);
			e.printStackTrace();
		}

		return strFull;
	}

	public static boolean isFileExists(String fileName) {
		File f = new File(fileName);
		if (f.exists()) {
			return true;
		}
		return false;
	}

	public static BufferedWriter createNewFile(String fileName)
			throws IOException {
		FileWriter fstream = new FileWriter(fileName, true);
		BufferedWriter bufWrt = new BufferedWriter(fstream);
		return bufWrt;
	}

	public static void close(BufferedWriter bufWrt) throws IOException {
		bufWrt.close();
	}

	public void copyFile(File sourceFile, File destFile) throws IOException {
		if (!sourceFile.exists()) {
			return;
		}
		if (!destFile.exists()) {
			destFile.createNewFile();
		}
		FileChannel source = null;
		FileChannel destination = null;
		source = new FileInputStream(sourceFile).getChannel();
		destination = new FileOutputStream(destFile).getChannel();
		if (destination != null && source != null) {
			destination.transferFrom(source, 0, source.size());
		}
		if (source != null) {
			source.close();
		}
		if (destination != null) {
			destination.close();
		}

	}
}
