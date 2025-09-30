@echo off
rem *****************************************************************************
rem *  Copyright (c) 2003  : NDS
rem *
rem *  P R O P R I E T A R Y        C O N F I D E N T I A L
rem *
rem *  The copyright of this document is vested in NDS Ltd. without
rem *  whose prior written permission its contents must not be published,adapted
rem *  or reproduced in any form or disclosed or issued to any third party.
rem ******************************************************************************
rem *
rem *  Project Name        :  CASM 
rem *  Task/Module Name    :  
rem *  File Name           :  build.bat
rem *  Author              :  Andy Boden
rem *  Originated          :  09 Jan 2003
rem *
rem *  Description         :  build file for verifier configuration
rem *                      
rem *  Note: This script currently only builds for TP3 and 5512 compilers.
rem *        The intention is that the ver_conf.c file is not compiled routinely;
rem *        only when a new broadcaster or chipset needs to be supported.
rem *        Normal development and production builds will link in the compiled
rem *        object files produced by this build script.
rem *
rem *        Run this batch program from the command line with the
rem *        3-letter acronym for the broadcaster as parameter 1.
rem *
rem ******************************************************************************
rem *
rem *  Last Modification  (Ref. PVCS for Modification History)
rem *  -------------------------------------------------------
rem *  $Revision:   1.0  $$Author:   ANDERSA  $$Date:   Jan 10 2003 10:37:42  $
rem *
rem ******************************************************************************

rem setup the compiler paths 
SET ISEARCH=K:\st20swc\libs;K:\st20swc\tools;W:\hdi3\inc
SET ST20ROOT=K:\dcu_tp3\current
SET ST20CCARG=-IW:\hdi3\inc -fdisable-device -c -g -p c2
 
echo "Building %1"
REM build for TP3 compiler
icc -st20 -D%1 -o%1vconf.o ver_conf.c
REM build for DCU (5512) compiler
st20cc -D%1 -o%1vconf.lib ver_conf.c

