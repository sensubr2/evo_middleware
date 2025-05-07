#!/bin/sh

# Default to UNIX-style pathing
CLPATHSEP=:
# if we're on a Windows box make it ;
uname | grep WIN > /dev/null && CLPATHSEP=\;

_CLASSPATH=../Libraries/EwSchemaCompiler.jar${CLPATHSEP}../Libraries/gnu-regexp-1.1.3.jar${CLPATHSEP}../Libraries/xercesImpl.jar${CLPATHSEP}../Libraries/xml-apis.jar

echo compiling...
mkdir -p schemaCompiler-java/classes
/home/expway/jdk1.6.0_22/bin/javac -classpath $_CLASSPATH -d schemaCompiler-java/classes schemaCompiler-java/src/*.java
echo ... done

unset _CLASSPATH
