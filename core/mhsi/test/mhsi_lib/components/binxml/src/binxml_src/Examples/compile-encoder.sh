#!/bin/sh

# Default to UNIX-style pathing
CLPATHSEP=:
# if we're on a Windows box make it ;
uname | grep WIN > /dev/null && CLPATHSEP=\;

_CLASSPATH=../Libraries/EwEncoder.jar${CLPATHSEP}../Libraries/xercesImpl.jar${CLPATHSEP}../Libraries/xml-apis.jar

echo compiling...
mkdir -p encoder-java/classes
javac -classpath $_CLASSPATH -d ./encoder-java/classes ./encoder-java/src/base/*.java
echo ... done

unset _CLASSPATH
