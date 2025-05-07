#!/bin/sh

# Default to UNIX-style pathing
CLPATHSEP=:
# if we're on a Windows box make it ;
uname | grep WIN > /dev/null && CLPATHSEP=\;

 _CLASSPATH=bin/schemaCompilerApp.jar${CLPATHSEP}../Libraries/EwSchemaCompiler.jar${CLPATHSEP}../Libraries/gnu-regexp-1.1.3.jar${CLPATHSEP}../Libraries/xercesImpl.jar${CLPATHSEP}../Libraries/xml-apis.jar${CLPATHSEP}classes

echo generating schemaLight ...
java -classpath $_CLASSPATH SchemaLightCompiler ./data/schema/mySchema.xsd data/config/schemaLight.xml
echo ... done

echo generating pbd ...
java -classpath $_CLASSPATH PBDCompiler data/config/schemaLight.xml data/config/schema.pbd data/config/CompatibilityConfig.xml
echo ... done

unset _CLASSPATH
