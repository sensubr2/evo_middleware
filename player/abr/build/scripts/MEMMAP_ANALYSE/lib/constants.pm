#!/usr/bin/perl -w

use constant {

   #Return codes
   RTN_ALLOK => 0,
   RTN_REQUESTEDHELP => 1,
   RTN_ERROR => 2,
   RTN_FILEERRORSTDOUT => 3,
   RTN_FILEERRORSTDERR => 4,
   RTN_NOMAPFILEDEFINED => 5,
   RTN_NOCONFIGFILEDEFINED => 6,
   
   # Compiler definitions
   COMPILER_UNDEFINED => 0,
   COMPILER_ST20 => 1,
   COMPILER_GCC => 2,
   COMPILER_ARM => 3,
   COMPILER_GREENHILLS => 4
};

use constant COMPHANDLER => qw(undefined st20 gcc arm greenhills);



###############################################################################
1;