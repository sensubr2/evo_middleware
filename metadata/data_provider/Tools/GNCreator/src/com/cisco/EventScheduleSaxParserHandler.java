package com.cisco;

import java.util.Calendar;
import java.util.TimeZone;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

import org.xml.sax.Attributes;
import org.xml.sax.SAXException;
import org.xml.sax.helpers.DefaultHandler;

public class EventScheduleSaxParserHandler extends DefaultHandler{
	private XMLParserHandler xmlParserHandler;
	private EventSchedule eventSchedule=null;
	private int sourceId;
	private int prgSvcId;
	private boolean time;
	private boolean dur;
	private static int tempSourceID=1;



	public EventScheduleSaxParserHandler(XMLParserHandler xmlParserHandler) {
		this.xmlParserHandler=xmlParserHandler;
	}
	public void startElement(String uri, String localName,String qName,
			Attributes attributes) throws SAXException {
		//System.out.println("Start : uri " + uri + " localName " + localName + " qName " + qName);
		if (qName.equals("Schedule")){

			/* try{
			sourceId=Integer.parseInt(attributes.getValue("serviceIDRef"));
           }
			catch(NumberFormatException e){
				sourceId=tempSourceID++;
				System.out.println(attributes.getValue("serviceIDRef"));
			}*/
			sourceId=tempSourceID++;
			prgSvcId=sourceId;		

		}
		if(qName.equals("ScheduleEvent")){
			eventSchedule= new EventSchedule();
			eventSchedule.sourceId=sourceId;
			eventSchedule.prgSvcId=prgSvcId;
		}
		if(qName.equals("Program")){


			eventSchedule.TMSId=attributes.getValue("crid");
			//startDate=attributes.getValue("date");
		}
		if(qName.equals("ActualStartTime")){
			time=true;
		}
		if(qName.equals("ActualDuration")){
			dur=true;
		}

	}

	public void endElement(String uri, String localName,
			String qName) throws SAXException {

		//System.out.println("End Element :" + qName);
		if (qName.equals("ScheduleEvent")){
			xmlParserHandler.newRecord((Record)eventSchedule);
		}


	}
	public void characters(char ch[], int start, int length) throws SAXException {

		//System.out.println("characters ch " + txt);
		//System.out.println("s " + start + " l " + length);
		if(time){
			String StartDateTimeTemp=new String(ch, start, length).substring(0, 19);
			//System.out.println(StartDateTimeTemp);
			Calendar cal= Calendar.getInstance();
			TimeZone tz = TimeZone.getTimeZone("GMT");


			cal.setTimeZone(tz);
			cal.set(Calendar.YEAR, Integer.parseInt(StartDateTimeTemp.substring(0,4)));
			cal.set(Calendar.MONTH, Integer.parseInt(StartDateTimeTemp.substring(5,7))-1);
			cal.set(Calendar.DATE, Integer.parseInt(StartDateTimeTemp.substring(8,10)));
			cal.set(Calendar.HOUR_OF_DAY, Integer.parseInt(StartDateTimeTemp.substring(11,13)));
			cal.set(Calendar.MINUTE, Integer.parseInt(StartDateTimeTemp.substring(14,16)));
			cal.set(Calendar.SECOND, Integer.parseInt(StartDateTimeTemp.substring(17,19)));

			eventSchedule.StartDateTime=StartDateTimeTemp;
			long utcDayTime= cal.getTimeInMillis()/1000;

			//System.out.println(utcDayTime);
			//System.out.println(eventSchedule.StartDateTime);

			eventSchedule.utcTime= utcDayTime %(24*3600);
			eventSchedule.utcDay= utcDayTime-eventSchedule.utcTime;
			eventSchedule.pk_utcDay_source_id_utcTime=(eventSchedule.utcDay<<32)|(eventSchedule.sourceId<<17)|eventSchedule.utcTime;
			//System.out.println(utcTime);
			//System.out.println(utcDay);
			//System.out.println( simpleDateTimeFormat.format(eventSchedule.StartDateTime));
			time=false;
		}
		else if(dur){
			String durationTemp=new String(ch, start, length);
			int duration=0;
			int []mulFact= new int []{3600,60,1};
			int mulFactIndex=0;
			String pattern = "\\d+";

			// Create a Pattern object
			Pattern r = Pattern.compile(pattern);

			// Now create matcher object.
			Matcher m = r.matcher(durationTemp);
			while(m.find()) {

				int s=m.start();
				int e=m.end();
				duration+= mulFact[mulFactIndex] * Integer.parseInt(durationTemp.substring(s, e));
				mulFactIndex++;

			}
			eventSchedule.duration= duration;
			//System.out.println(eventSchedule.duration);
			dur=false;
		}
	}
	public void endDocument ()
			throws SAXException{
		//xmlParserHandler.finalise();
	}


}
