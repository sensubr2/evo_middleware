#!/usr/bin/perl -w

use constant {

   #Return codes
   RTN_ALLOK => 0,
   RTN_ERROR => 1,
   RTN_INCORRECTUSAGE => 2,
   RTN_FILEERRORSTDERR => 3,
   RTN_FILEERRORSTDOUT => 4,
   RTN_NOSERVERAVAILABLE => 5,
   RTN_KWBUILDPROJECTFAILED => 6,
   RTN_KWLOADANALYSISFAILED => 7,
   RTN_KWREPORTGENERATIONFAILED => 8,
   RTN_KWPROJECTCREATEFAILED => 9,
   RTN_INVALIDPATHS => 10,
   RTN_KWBUILDEXISTS => 11,
   RTN_KWCHECKCREATEFAIL => 12,
   RTN_KWCHECKLISTFAIL => 13,
   RTN_KWCHECKSCANFAIL => 14,
   RTN_KWCONFIGLOADFAIL => 15,
   RTN_KWPROCESSREPORTSFAILED => 16,
   RTN_SRCROOTDOESNOTEXIST => 17,
   RTN_BUILDROOTDOESNOTEXIST => 18,
   RTN_BUILDSPECDOESNOTEXIST => 19,
   RTN_COMPONENTDOESNOTEXIST => 20,
   RTN_INVALIDCOMPONENTDETAILS => 21,

   #Results Files
   STR_KWRESULTSFILETXT => 'kwresults.txt',
   STR_KWRESULTSFILECSV => 'kwresults.csv',
   STR_KWRESULTSFILEXML => 'kwresults.xml',

   #Issue scope
   STR_KWISSUESCOPESYSTEM => 'System',
   STR_KWISSUESCOPELOCAL => 'Local',

   #Report Categories
   STR_KWREPORTTOTAL => 'Total',
   STR_KWREPORTNAME => 'Report',

   #File Categories
   STR_KWSOURCEFILES => 'Source',
   STR_KWTESTFILES => 'Test',
   
   # kwproject string for ALL projects
   STR_PRUNEALLPROJECTS => 'ALL_PROJECTS',
   
   # Default "empty" string names for kwproject creation
   STR_NCOMPONENT => "ncomponent",
   STR_NPLATFORM => "nplatform",
   STR_NPROFILE => "nprofile"
   
};

###############################################################################
1;