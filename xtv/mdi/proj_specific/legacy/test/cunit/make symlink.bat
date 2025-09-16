cls
set mdiDir=C:\NWNP_tree_for_CUnit\NWNP\nds\xtvser\mdi
rmdir /s /q %mdiDir%
mkdir %mdiDir%
xcopy %CD%\..\..\..\legacy %mdiDir%\ /E

set rhlDir=C:\NWNP_tree_for_CUnit\NWNP\nds\xtvser\rhl
rmdir /s /q %rhlDir%
mkdir %rhlDir%
xcopy %CD%\..\..\..\..\..\RASP_High\proj_specific\legacy %rhlDir%\ /E

set includeDir=C:\NWNP_tree_for_CUnit\NWNP\nds\include
copy %CD%\..\..\export\meta_rpl.h %includeDir%\meta_rpl.h /A /Y
copy %CD%\..\..\export\meta_def.h %includeDir%\meta_def.h /A /Y

copy %CD%\xtvtypes.h %includeDir%\xtvtypes.h /A /Y

copy %CD%\makefile_orchid C:\NWNP_tree_for_CUnit\projects\orchid\makefile /A /Y

rem xdebug??
set incDir=C:\NWNP_tree_for_CUnit\NWNP\nds\xtvser\inc
for %%d in (meta_def_nds.h  meta_mst.h meta_pdl.h meta_pdl_proj.h meta_srv.h) do ( 
 copy %CD%\..\..\export\%%d %incDir%\%%d /Y 
)
copy %CD%\..\..\..\..\..\rasp_high\proj_specific\legacy\export\rasp_com.h %incDir%\rasp_com.h /Y 
copy %CD%\..\..\..\..\..\rasp_high\proj_specific\legacy\export\rasp_hil.h %incDir%\rasp_hil.h /Y 
pause