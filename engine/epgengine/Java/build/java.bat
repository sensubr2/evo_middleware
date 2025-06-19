set JAVA_BUILD_ROOT=w:\components\EpgEngine\Build

set JAVA_APP_BUILD_ROOT=W:\components\IPG_JAVA\TestApp\Java\build

set BUILD_TOOL_PATH=C:\Program Files\NDS\Build Tool

IF DEFINED FEATURE_ALL (set JAVA_FEATURE_ALL=%FEATURE_ALL%) ELSE (set JAVA_FEATURE_ALL=off )

call ant -buildfile  W:\components\EpgEngine\Java\build\build.xml >> output.txt

