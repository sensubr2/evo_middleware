@goto skip1
#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  cygwinbuild.bat
#  Type of file :  dos batch file
#  Description  :  
# This windows batch file is used to set the PATH so that the required
# cygwin utilities are picked up, and the cygwin mount table is set
# appropriately. A bash shell is started, requiring the user to enter
# the required call to make (with parameters) to start the build.
#
# A file, called cygwinbuild_restore.bat, is generated the first time a user
# runs this file. This batch file is used to restore the mount table
# if another cygwin has changed it.
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.10 $$Author: jerrardm $$Date: 2005/11/01 21:56:07 $
# $Revision: 1.20 $$Author: jhourque $$Date: 2007/01/03 11:47:00 $
# $Revision: 1.21 $$Author: jhourque $$Date: 2007/01/05 11:18:00 $
# $Revision: 1.22 $$Author: jhourque $$Date: 2007/01/22 10:57:00 $
#
##############################################################################
:skip1

@title CYGWINBUILD
@cd %~dp0
@echo current directory = %CD%
@set PATH=/usr/bin;/bin;/nds/sky_delivery/bin;%PATH%
@set USER=CYGWINBUILD
@set HOME=/user/CYGWINBUILD
@set NDS_ROOT=%CD%
@set PS1=\[\e]0;\w\a\]\n\[\e[36m\]\u@\h \[\e[32m\]\w\[\e[0m\]\n\$ 

@set NDS_HOST=win32
@set DOXY_CONF=doxyfile_config

@set restore_mount="%CD%\cygwinbuild_restore.bat"

@%CD%\tools\cots\cygwin_win32\usr\bin\umount -A

@if %ERRORLEVEL% LEQ 1 goto ok
@echo ****************************************************************
@echo An error has occured while setting up the mount table. 
@echo The umount and mount commands have failed for some reason.
@echo If you also get an error message complaining about conflicting DLLs
@echo try closing down any cygwin-based applications first.
@echo ****************************************************************
@goto exit

:ok

@goto skip3
# 'user' entries prevent "entry in use" errors if cygwin-based
# processes are running. If the mount table has 'system' entries
# and 'dll's' which do not conflict, then the user is not forced to
# close down existing cygwin-based processes during a build.
:skip3

@echo Modifying the user entries in the mount table
@%CD%\tools\cots\cygwin_win32\usr\bin\mount --user --force --binary "%CD%\tools" "/"
@%CD%\tools\cots\cygwin_win32\usr\bin\mount --user --force --binary "%CD%\tools\cots\cygwin_win32\usr\lib" "/lib"
@%CD%\tools\cots\cygwin_win32\usr\bin\mount --user --force --binary "%CD%\tools\cots\cygwin_win32\usr\bin" "/bin"
@%CD%\tools\cots\cygwin_win32\usr\bin\mount --user --force --binary "%CD%\tools\cots\cygwin_win32\usr" "/usr"
@%CD%\tools\cots\cygwin_win32\usr\bin\mount --user --force --binary --no-executable "c:" "/cygdrive/c"
@%CD%\tools\cots\cygwin_win32\usr\bin\mount --user --force --binary "k:" "/cygdrive/k"
@%CD%\tools\cots\cygwin_win32\usr\bin\mount --user --force --binary "t:" "/cygdrive/t"
@%CD%\tools\cots\cygwin_win32\usr\bin\mount --user --force --binary "m:" "/cygdrive/m"

@if not exist %restore_mount% (
@echo @set PATH=%CD%\tools\cots\cygwin_win32\usr\bin > %restore_mount%
@echo PATH >> %restore_mount%
@echo @cd tools\cots\cygwin_win32\usr\bin >> %restore_mount%
@echo umount -A >> %restore_mount%
@%CD%\tools\cots\cygwin_win32\usr\bin\mount -m >> %restore_mount%
@%CD%\tools\cots\cygwin_win32\usr\bin\chmod ugo+x %restore_mount%
)

@echo If another cygwin change the mount table of this cygwin, 
@echo you can use cygwinbuild_restore.bat to restore it.

@if "%*" EQU "" (

   @echo *********************************************************
   @echo "Updated: 22 January 2007                               "
   @echo "usage: make <args>                                     "
   @echo "<args> :                                               "
   @echo "    NDS_BUILD_ROOT (in format like c:/tmp)             "
   @echo "    NDS_PLATFORM                                       "
   @echo "    NDS_PROJECT                                        "
   @echo "    NDS_STB                                            "
   @echo "    NDS_BUILD_TYPE                                     "
   @echo "    NDS_LOCATION                                       "
   @echo "    NDS_DEFINES                                        "
   @echo *********************************************************

   @%CD%\tools\cots\cygwin_win32\usr\bin\bash --noprofile

) ELSE (

   @echo %*
   @%CD%\tools\cots\cygwin_win32\usr\bin\bash --noprofile -c "%*"

)

:exit
