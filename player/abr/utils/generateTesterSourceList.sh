#!/bin/bash

# Tester can distinguish between log messages from the HTTP Client code and Tester code and log messages from the ABR Client Library itself
# Only log messages from ABR Client Library will also be seen in PCShow or STB systems
# Different log levels can be applied based on the detected level - but this relies on our code files having unique names!
# Since hard-coding a list of filenames is a maintenance nightmare, this script generates the filename lists Tester needs during the build
# The source code file ABR/Tester/LogFilenames.cpp is created by this script, if you need to alter it then edit this script

#echo off
# set up directory names
DestFile=LogFilenames.cpp
ABRDir="$(dirname "$0")"
HttpClientDir=$ABRDir/../test/HttpClient/
TesterDir=$ABRDir/../test/Tester/
TargetFile=$TesterDir$DestFile
# create files
echo "Generating $DestFile in $TesterDir directory"
echo "// Auto-generated list of files to separate ABR Client library code from Tester code" > "$TargetFile"
echo "// Do NOT edit manually" >> "$TargetFile"
echo "#include \"PortableObjects.h\"" >> "$TargetFile"
echo "#include \"LogFilenames.h\"" >> "$TargetFile"
echo "#include \"MatchCaseInsensitive.h\"" >> "$TargetFile"
echo "// list of files in Tester, used to mark log messages from tester code differently" >> "$TargetFile"
echo "const abr::porting::list<abr::porting::string> hostFiles = abr::porting::list_of<abr::porting::string>" >> "$TargetFile"
find "$TesterDir" \( -name "*.cpp" -or -name "*.h" -or -name "*.c" -or -name "*.cc" -or -name "*.hpp" \) -and -printf "    (\"%f\")\n" >> "$TargetFile"
echo ";" >> "$TargetFile"
echo "// list of files in HttpClient, used to mark log messages from http code differently" >> "$TargetFile"
echo "const abr::porting::list<abr::porting::string> httpFiles = abr::porting::list_of<abr::porting::string>" >> "$TargetFile"
find "$HttpClientDir" \( -name "*.cpp" -or -name "*.h" -or -name "*.c" -or -name "*.cc" -or -name "*.hpp" \) -and -printf "    (\"%f\")\n" >> "$TargetFile"
echo ";" >> "$TargetFile"
echo "// functions that use these lists" >> "$TargetFile"
echo "bool isHostFile(const char * const file) {" >> "$TargetFile"
echo "    MatchCaseInsensitive matcher(file);" >> "$TargetFile"
echo "    return abr::porting::find_if(hostFiles.begin(), hostFiles.end(), matcher) != hostFiles.end();" >> "$TargetFile"
echo "}" >> "$TargetFile"
echo "bool isHTTPFile(const char * const file) {" >> "$TargetFile"
echo "    MatchCaseInsensitive matcher(file);" >> "$TargetFile"
echo "    return abr::porting::find_if(httpFiles.begin(), httpFiles.end(), matcher) != httpFiles.end();" >> "$TargetFile"
echo "}" >> "$TargetFile"
