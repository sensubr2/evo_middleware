#!/usr/bin/perl -w
use strict;

# Do not include ANYTHING that requires non-default @INC paths and core modules
# this file is loaded in the BEGIN block ahead of any other @INC and load steps
# however in the main, ./nds is corectly setup ahead of this file being loaded

################################################################################
#
# SUB: ValidatePerl ()
#
# Very crude check to see if the required perl modules are installed.  List of
# missing modules goes to STDOUT.
# TODO: Look at the module list returned into the array to extend for all required
# modules.
#
# RETURN:
# 1 on success, script termination on failure
#

sub ValidatePerl()
{
   #my @scriptmodules = split(/\n/, join("\n", map { s|/|::|g; s|\.pm$||; $_ } keys %INC));
   my @scriptmodules = ("XML::Simple");
   my $FAIL = 0;

   foreach my $modulename (@scriptmodules)
   {
      if(my $rtn = system("\"".$^X."\" -M".$modulename." -e 1") != 0)
      {
         print "FATAL ERROR: Need to install perl module: ".$modulename." into perl installation '".$^X."'\n";
         $FAIL = 1;
      }
   }

   if($FAIL == 1)
   {
      # Analogous to RTN_ERROR - generic error...
      exit(1);
   }

   return ($FAIL == 0);
}

###############################################################################
1;