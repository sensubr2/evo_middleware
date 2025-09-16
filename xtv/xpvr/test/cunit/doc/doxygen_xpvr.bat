set DOXIGEN_LOCATION=%1
if "%1"=="" set DOXIGEN_LOCATION=C:\build_root_comp_new\NWNP\nds\xtvser\xpvr\test\cunit\doc
%DOXIGEN_LOCATION%\doxygen.exe doxygen_xpvr
