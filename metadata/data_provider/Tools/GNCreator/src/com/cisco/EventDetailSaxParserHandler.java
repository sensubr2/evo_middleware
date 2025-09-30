package com.cisco;
import java.io.UnsupportedEncodingException;
import java.math.BigInteger;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

import org.xml.sax.Attributes;
import org.xml.sax.SAXException;
import org.xml.sax.helpers.DefaultHandler;

import com.cisco.EventDetail.ImageInfo;
public class EventDetailSaxParserHandler extends DefaultHandler{

	private XMLParserHandler xmlParserHandler;
	private EventDetail eventDetail=null;
	private boolean title;
	private boolean synopsis;
	private boolean episodeTitle;
	private boolean poster;
	private String posterUrl;
	private MessageDigest digest = null;
	public EventDetailSaxParserHandler(XMLParserHandler xmlParserHandler) {
		this.xmlParserHandler=xmlParserHandler;

		try {
			digest = MessageDigest.getInstance("MD5");
		} catch (NoSuchAlgorithmException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
	}

	public void startDocument() throws SAXException{

	}
	public void startElement(String uri, String localName,String qName,
			Attributes attributes) throws SAXException {
		//System.out.println("Start : uri " + uri + " localName " + localName + " qName " + qName);
		if (qName.equals("ProgramInformation")){
			eventDetail= new EventDetail();
			eventDetail.TMSId= attributes.getValue("programId");
			eventDetail.lang="ENG";


			/*eventDetail.connectorId=attributes.getValue("connectorId");
			temp = attributes.getValue("rootId");
			if(temp!=null) eventDetail.rootId =  Integer.parseInt(temp);
			temp = attributes.getValue("seasonId");
			if(temp!=null)  eventDetail.seasonId=Integer.parseInt(temp);
			temp = attributes.getValue("seriesId");
			if(temp!=null)eventDetail.seriesId=Integer.parseInt(temp);*/

		}
		else if (qName.equals("Title"))
		{
			if(attributes.getValue("type").equals("main")){
				title=true;
			}
			if(attributes.getValue("type").equals("episodeTitle")){
				episodeTitle=true;
			}
		}else if (qName.equals("Synopsis")){
			synopsis=true;
		}
		else if (qName.equals("EpisodeOf")){
			String crid=attributes.getValue("crid");
			eventDetail.seasonId=md5hash16bit(crid);
			eventDetail.contentId=md5hash16bit(eventDetail.TMSId);
		}else if(qName.equals("mpeg7:MediaUri")){
			poster=true;
		}


	}
	private int md5hash16bit(String s){
		try {
			digest.update(s.getBytes("UTF-8"));
		} catch (UnsupportedEncodingException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
		byte[] hash = digest.digest();
		BigInteger b= new BigInteger(hash);
		return b.shortValue();


	}
	public void endElement(String uri, String localName,
			String qName) throws SAXException {

		//System.out.println("End Element :" + qName);
		if (qName.equals("ProgramInformation")){
			xmlParserHandler.newRecord((Record)eventDetail);
		}

	}
	public void characters(char ch[], int start, int length) throws SAXException {
		String txt=new String(ch, start, length);
		//System.out.println("characters ch " + txt);
		//System.out.println("s " + start + " l " + length);
		if(title){
			eventDetail.titles.put(0,txt);
			title=false;
		}else if(synopsis){

			if(txt.contains("Stars:")){
				String s1=txt.substring(txt.indexOf("Stars:")+7);
				//System.out.println(s1);
				for (String sp:s1.split(",")){
					eventDetail.actors.add(sp.trim());
				}
				eventDetail.synopsis.put(0,txt.substring(0,txt.indexOf("Stars:")));
			}
			else if(txt.contains("Starring:")){
				String s2=txt.substring(txt.indexOf("Starring:")+9);
				String pattern = "\\d+";

				// Create a Pattern object
				Pattern r = Pattern.compile(pattern);

				// Now create matcher object.
				Matcher m = r.matcher(s2);
				if(m.find()) {
					String s3=s2.substring(0,m.start()-2);
					for (String sp:s3.split(",")){
						eventDetail.actors.add(sp.trim());
					}
					eventDetail.yearOfProduction=Integer.parseInt(s2.substring(m.start(),m.end()));
				}
				else{

					for (String sp:s2.split(",")){
						eventDetail.actors.add(sp.trim());
					}
				}


				eventDetail.synopsis.put(0,txt.substring(0,txt.indexOf("Starring:")));
			}
			else{
				String p="S\\d+ Ep\\d+";
				Pattern r1 = Pattern.compile(p);
				Matcher m1 = r1.matcher(txt);
				if(m1.find()){
					//System.out.println(txt.substring(m1.start(),m1.end()));
					String s1=txt.substring(m1.start(),m1.end());
					String p1="S\\d+";
					Pattern r2 = Pattern.compile(p1);
					Matcher m2 = r2.matcher(s1);
					if(m2.find()){
						int sN= Integer.parseInt(s1.substring(m2.start()+1,m2.end()));
						int ePN=Integer.parseInt(s1.substring(m2.end()+3));
						eventDetail.seasonNumber=sN;
						eventDetail.episodeNumber=ePN;
					}
					
					eventDetail.synopsis.put(0,txt.substring(0,m1.start()));
				}else{
					//at start of string
					String sp="S\\d+";
					Pattern sr = Pattern.compile(sp);
					Matcher sm = r1.matcher(txt);
					int synopsisStart=0;
					if(sm.find()){

						int sN= Integer.parseInt(txt.substring(sm.start()+1,sm.end()));
						
						eventDetail.seasonNumber=sN;
						synopsisStart=sm.end()+1;
						
					}
					sp="E\\d+";
					sr = Pattern.compile(sp);
					sm = r1.matcher(txt);
					if(sm.find()){

						int ePN= Integer.parseInt(txt.substring(sm.start()+1,sm.end()));
						
						eventDetail.episodeNumber=ePN;
						synopsisStart=sm.end()+1;
						
					}
				eventDetail.synopsis.put(0,txt.substring(synopsisStart));
				}
			}




			synopsis=false;
		}else if(episodeTitle){
			eventDetail.episodeTitles.put(0,new String(ch, start, length));
			episodeTitle=false;
		}else if(poster){
			EventDetail.ImageInfo imageInfo = eventDetail.new ImageInfo();
			imageInfo.URI=txt;
			eventDetail.images.add(imageInfo);
			poster=false;
		}


	}
	public void endDocument ()
			throws SAXException{
		//xmlParserHandler.finalise();
	}

}


