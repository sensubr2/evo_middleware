set DOXIGEN_LOCATION=%1
if "%1"=="" set DOXIGEN_LOCATION=\\Ilstore6\xtv_releases\releases\CM\doxygen\XTV_Tools_VOB\Doxygen_Comp\bin
%DOXIGEN_LOCATION%\doxygen.exe doxygen_atmlib_mpl_profile_storage
%DOXIGEN_LOCATION%\doxygen.exe doxygen_atmlib_mpl_profile_message
%DOXIGEN_LOCATION%\doxygen.exe doxygen_atmlib_mpl_content
%DOXIGEN_LOCATION%\doxygen.exe doxygen_atmlib_mpl_cat
