#!/bin/sh

# Default to UNIX-style pathing
CLPATHSEP=:
# if we're on a Windows box make it ;
uname | grep WIN > /dev/null && CLPATHSEP=\;

_CLASSPATH=bin/encoderDir.jar${CLPATHSEP}../Libraries/EwEncoder.jar${CLPATHSEP}../Libraries/xercesImpl.jar${CLPATHSEP}../Libraries/xml-apis.jar

echo encoding ./data/xml ...
java -classpath $_CLASSPATH -Djavax.xml.parsers.SAXParserFactory=org.apache.xerces.jaxp.SAXParserFactoryImpl base.BinXMLEncoderDirectory ./data/xml ./data/encoded ./data/config/EwManagerConfig.xml
echo ... done

unset _CLASSPATH
