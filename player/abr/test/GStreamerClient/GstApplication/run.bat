

if [%1]==[] echo Target executable is missing
if [%2]==[] echo URL is missing

setlocal

set Target=%~1
set URL=%2
set TargetDir=%~dp1

REM Setup environment for GStreamer
set GST_PLUGIN_PATH=%TargetDir%
REM set GST_REGISTRY_UPDATE=no
REM set GST_REGISTRY_FORK=no
set PATH=%PATH%;%GSTREAMER_1_0_ROOT_X86%bin
set GST_DEBUG=*:5,ndsabrsrc:7

REM start playback
"%Target%" -d -vv -s "%URL%" 2> output.log