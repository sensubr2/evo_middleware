package com.cisco;

import java.io.File;
import java.io.IOException;

import javax.xml.parsers.ParserConfigurationException;
import javax.xml.parsers.SAXParser;
import javax.xml.parsers.SAXParserFactory;

import org.xml.sax.SAXException;

public class EventDetailParser {
	 
	XMLParserHandler xmlParserHandler;
	public EventDetailParser(XMLParserHandler xmlParserHandler)
	{
		
		this.xmlParserHandler=xmlParserHandler;
		xmlParserHandler.setParseFile("EventDetail");
		xmlParserHandler.initialize();
	}
	public void parse(String file)
	{
		SAXParserFactory factory;
		SAXParser saxParser = null;
		File fXmlFile;
		
		EventDetailSaxParserHandler eventDetailSaxParserHandler=new EventDetailSaxParserHandler(xmlParserHandler);
		fXmlFile = new File(file);
		factory = SAXParserFactory.newInstance();
		try {
			saxParser = factory.newSAXParser();
		} catch (ParserConfigurationException | SAXException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}

		

		try {
			saxParser.parse(fXmlFile,eventDetailSaxParserHandler );
		} catch (SAXException | IOException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
	}
	public void SaveDB() {
		// TODO Auto-generated method stub
		xmlParserHandler.finalise();
	}
}
