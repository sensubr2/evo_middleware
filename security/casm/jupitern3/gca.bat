@echo off
w:
echo Building GCA version 1.0
cd W:\GCA\N3\BUILD
echo Release=0.0.0 >w:\bldopt.inc
echo Box=ZED03MS >>w:\bldopt.inc
echo Ver=DEBUG >>w:\bldopt.inc
echo HDI=3 >>w:\bldopt.inc
echo API=31 >>w:\bldopt.inc
echo CORE=31 >>w:\bldopt.inc
echo QcBuild= >>w:\bldopt.inc
rem echo ProcessorSpeed=50MHZ >>w:\bldopt.inc
echo NoPvcsGets=NO >>w:\bldopt.inc
echo KeepEditedSrc=YES >>w:\bldopt.inc
echo PathToOptionsInc=W:\GCA\N3\BUILD >>w:\bldopt.inc

rem set xxx below to the broadcaster name. Either NETSAT2 | CNS | DBS
echo Appl=xxx >>w:\bldopt.inc


start /w BUILD.EXE @w:\bldopt.inc -script gca_n3.4BD -DirectAll build.err
echo Build Complete - Check build.err files for errors!!
cd w:\

