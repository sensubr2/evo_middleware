@set LINT_BUILD_ROOT=%1
for /f %%i in ('type .\filelist.txt') do T:\PCLINT\lint8\lint-nt.exe -w2 %2 %%i >> %3