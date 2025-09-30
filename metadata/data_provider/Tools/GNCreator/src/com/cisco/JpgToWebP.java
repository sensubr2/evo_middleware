package com.cisco;

import java.io.BufferedInputStream;
import java.io.BufferedOutputStream;
import java.io.BufferedReader;
import java.io.File;
import java.io.FileNotFoundException;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.net.MalformedURLException;
import java.net.URL;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

import org.apache.http.HttpResponse;
import org.apache.http.client.ClientProtocolException;
import org.apache.http.client.HttpClient;
import org.apache.http.client.methods.HttpGet;
import org.apache.http.impl.client.HttpClientBuilder;

public class JpgToWebP {
static	class WorkerThread implements Runnable {  
	    
	    private String sourceUrl;
	    private String jpgPath;
	    private String webpApp;
	    private String webp80Path;
	    private String webp100Path;
	    public WorkerThread(String sourceUrl, String jpgPath,String webpApp,String webp80Path,String webp100Path){  
	        this.sourceUrl=sourceUrl;
	        this.jpgPath=jpgPath;
	        this.webpApp=webpApp;
	        this.webp80Path=webp80Path;
	        this.webp100Path=webp100Path;
	    }  
	     public void run() {  
	        //System.out.println(Thread.currentThread().getName()+" (Start) message = "+sourceUrl);  
	        try {
				downloadImage();
			} catch (IOException e) {
				// TODO Auto-generated catch block
				e.printStackTrace();
			}//call processmessage method that sleeps the thread for 2 seconds  
	        //System.out.println(Thread.currentThread().getName()+" (End)");//prints thread name  
	    }  
	    
	    private void downloadImage()
	            throws MalformedURLException, IOException, FileNotFoundException
	    {
	        URL imageUrl = new URL(sourceUrl);
	        String fileName=sourceUrl.substring(sourceUrl.lastIndexOf("/")+1);
	        try (InputStream imageReader = new BufferedInputStream(
	                imageUrl.openStream());
	                OutputStream imageWriter = new BufferedOutputStream(
	                        new FileOutputStream(jpgPath + File.separator
	                                + fileName));)
	        {
	            int readByte;

	            while ((readByte = imageReader.read()) != -1)
	            {
	                imageWriter.write(readByte);
	            }
	            saveAsWebP80(webpApp,jpgPath + File.separator+ fileName,webp80Path+File.separator+fileName.substring(0,fileName.lastIndexOf("."))+".webp");
	            saveAsWebP100(webpApp,jpgPath + File.separator+ fileName,webp100Path+File.separator+fileName.substring(0,fileName.lastIndexOf("."))+".webp");
	        }
	    }
		private void saveAsWebP100(String webpApp, String source, String dest) {
			saveAsWebp(webpApp,source,dest,100);
			
		}
		private void saveAsWebp(String webpApp, String source, String dest, int quality) {
			final Runtime rt = Runtime.getRuntime();
			String cmd;
			if(quality!=80){
			cmd= webpApp + " -q " + quality + " " + source + " -o " + dest;
			}
			else{
				cmd= webpApp + " " + source + " -o " + dest;
			}
			System.out.println(cmd);
			try {
				rt.exec(cmd);
			} catch (IOException e) {
				// TODO Auto-generated catch block
				e.printStackTrace();
			}
			
			
		}
		private void saveAsWebP80(String webpApp, String source, String dest) {
			saveAsWebp(webpApp,source,dest,80);
			
		}

	}  

		public static void main(String[] args) {
		// TODO Auto-generated method stub
		String pageURL = "http://14.140.112.56/content/logos/";
		final String USER_AGENT = "Mozilla/5.0";
		final int MAX_THERADS=5;
		HttpClient client = HttpClientBuilder.create().build();
		HttpGet request = new HttpGet(pageURL);
		ExecutorService executor = Executors.newFixedThreadPool(MAX_THERADS);
		// add request header
		request.addHeader("User-Agent", USER_AGENT);
		HttpResponse response = null;
		try {
			response = client.execute(request);
		} catch (ClientProtocolException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		} catch (IOException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}

		System.out.println("Response Code : "
		                + response.getStatusLine().getStatusCode());

		BufferedReader rd = null;
		try {
			rd = new BufferedReader(
				new InputStreamReader(response.getEntity().getContent()));
			
			
		
		} catch (UnsupportedOperationException | IOException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}

		StringBuffer result = new StringBuffer();
		String line = "";
		int href=0;
		int jpg=0;
		String imageName;
		int imageCount=0;
		try {
			while ((line = rd.readLine()) != null) {
				result.append(line);
				//System.out.println(line);
				href=line.indexOf("a href=");
				if(href>0){
					jpg=line.indexOf(".jpg");
					if(jpg>0){
						imageName=line.substring(href+8, jpg+4);
						imageCount++;
						System.out.println(imageCount + " " +imageName);
						Runnable worker= new WorkerThread(pageURL+imageName,args[0],args[1],args[2],args[3]);
						executor.execute(worker);
					}
				}
			}
		} catch (IOException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
		
	}

}
