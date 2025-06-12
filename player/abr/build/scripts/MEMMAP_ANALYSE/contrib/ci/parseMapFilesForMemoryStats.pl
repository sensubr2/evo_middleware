#!/usr/bin/perl -w
#parseMapparsePerComponent.pl <path to MAP files>
#•	Process all 4 expected process map files
#•	Produce CSV files as output using the following column formats below
#•	MapparsePerProcess.csv:<Process>, <Code>, <Ram> (including header row)
#•	MapparsePerComponent.csv:<Component>, <Code>, <Ram> (including header row)
#•	Generate a header row to allow manual loading of the .CSV file into excel
#
# Usage:
#        parseMapFilesForMemoryStats.pl <path_to_xml_files> <path_to_script> <path_to_map_files> <path_to_output_files>
#
# Where:
#        path_to_xml_files = path to MapparseComponentLibraryMap.xml and MapparseFusionSegments.xml        
#        path_to_script = path to runnable mapparse binary
#        path_to_map_files = path to search for relevant map files
#        path_to_output_files = path to place all the generated files
#

use Cwd qw(abs_path getcwd);
use XML::Simple;
use File::Basename qw(fileparse);
use File::Find;

use constant {
   FNAME_SEGMENTS  =>  "MapparseFusionSegments.xml",
   FNAME_LIBRARIES =>  "MapparseComponentLibraryMap.xml",
   FNAME_COMBINEDCFG => "MapparseComponentMapped.xml",
   FNAME_MAPPARSESCRIPT => "parsemap.pl",
   FNAME_PROCESSOUTPUT => "MapparsePerProcess.csv",
   FNAME_COMPONENTOUTPUT => "MapparsePerComponent.csv"
};

my @MAPFILES = qw(MW_Process.map APP_Process.map CA_Process.map SCD_Process.map);
my %mapfilepaths;

my @SAVEARGV = @ARGV;
my $path_to_xml_files = abs_path(shift) || die "\$1 must be the location of the XML files"; 
my $path_to_script = abs_path(shift) || die "\$2 must be the location of the mapparse perl scripts"; 
my $path_to_map_files = abs_path(shift) || die "\$3 must be the root of the path to search for MAP files";
my $path_to_output_files = abs_path(shift) || getcwd();

# Output some useful debug stuff
# Get my details so I can call the other scripts...
my($scriptname, $scriptpath, $scriptsuffix) = fileparse($0);

print "---------- START ----------\n";
print "PERL    : ".$^X."\n";
print "SCRIPT  : ".$scriptname." (".abs_path($scriptpath).")\n";
print "CLI     : ".join(" ", @SAVEARGV)."\n";
print "CWD     : ".getcwd()."\n\n";

print "path to XML files is [$path_to_xml_files]\n";
print "path to SCRIPTS is [$path_to_script]\n";
print "path to MAP files is [$path_to_map_files]\n";
print "path to OUTPUT files is [$path_to_output_files]\n";

###----------------------------------------------------------------------------
### STEP 1 IS TO GENERATE OUR XML BASED ON THE SEGMENT MAPPINGS THAT WERE 
### CREATED PRIOR TO EXECUTION
### OUTPUT : MapparseComponentMapped.xml
###----------------------------------------------------------------------------

# UseXML::Simple to load our 2 XML files into hash/array based databases
my $segmentmap = XMLin($path_to_xml_files.'/'.FNAME_SEGMENTS, KeepRoot => 1, KeyAttr=>{});
my $librarymap = XMLin($path_to_xml_files.'/'.FNAME_LIBRARIES, KeepRoot => 1, KeyAttr=>{}, ForceArray=>['PathFilter']);

# Munge the component section from the second hash/array database into the first
$segmentmap->{'MemoryAnalysis'}->{'Component'} = $librarymap->{'MemoryAnalysis'}->{'Component'}; 

# Use XML::Simple to generate a merged XML and write it to a file for us to use with MAPPARSE
open (OUTFILE, ">", $path_to_output_files."/".FNAME_COMBINEDCFG);
print OUTFILE XMLout($segmentmap, RootName=>'');
close OUTFILE; 

print "Combined output of [".$path_to_xml_files.'/'.FNAME_SEGMENTS."] and ".
      "[".$path_to_xml_files.'/'.FNAME_LIBRARIES."] written to ".
      "[".$path_to_output_files."/".FNAME_COMBINEDCFG."]\n";
      
      
###----------------------------------------------------------------------------
### STEP 2 IS TO GENERATE OUR CSV PROCESSED OUTPUT FILES AHEAD OF GROUPING THEM
### OUTPUT : <PROCESS>.[CSV|XML]
###----------------------------------------------------------------------------  

# Iterate through the start folder looking for @MAPFILES until I get all of them
find({wanted => \&wanted_cb, follow_skip => 2, no_chdir => 1, follow => 1}, $path_to_map_files);
sub wanted_cb()
{
   my $file = fileparse($_);
   
   if(grep(/^$file$/, @MAPFILES) && ! defined $mapfilepaths{$file})
   {
      print "Found $file in $_\n";
      $mapfilepaths{$file} = abs_path($_);
   }
}         

# Now go through that list of map files
foreach my $file (%mapfilepaths)
{
   my $mapfile = $mapfilepaths{$file};

   # Does it exist?
   if(-e $mapfile)
   {
      $file =~ /([^\.]+)/;
      my $processname = $1;
      my $csvoutput = $path_to_output_files."/".$processname.".CSV";
      my $xmloutput = $path_to_output_files."/".$processname.".XML";
      
      # If so, delete the old artefact and run the parse script
      unlink $csvoutput, $xmloutput;
       
      my $cmd = "\"".$^X."\" ".$path_to_script."/".FNAME_MAPPARSESCRIPT .
              ' --mapfile '.$mapfile .
              ' --config '.$path_to_output_files."/".FNAME_COMBINEDCFG . 
              ' --workdir '.$path_to_output_files . 
              ' --verbose ' .
              ' --unmapped' .
              ' --csvoutput '.$csvoutput.
              ' --xmloutput '.$xmloutput;
              
      print "EXEC: ".$cmd."\n"; 
      system($cmd);
   }
}     

###----------------------------------------------------------------------------
### STEP 3 IS TO GENERATE OUR GROUPED OUTPUT FILES
### OUTPUT : 
###----------------------------------------------------------------------------  

my %processtotals;
my %componenttotals;

foreach my $file (@MAPFILES)
{
   $file =~ /([^\.]+)/;
   my $processname = $1;
   my $csvoutput = $path_to_output_files."/".$processname.".CSV";

   # Does it exist?
   if(-e $csvoutput)
   {
      # Iterate through each line of each CSV file and create the compiled lists ready for output
      open (CSVFILE, $csvoutput);
      
      my $linenum = 0;

      while(my $line = <CSVFILE>)
      {
         chomp($line);
         my @data = split(/,/, $line);

         if ((@data == 5) && ($linenum++ > 0))
         {
            # Handle the first entry for a componens and then add values
            if (!exists $componenttotals{$data[0]})
            {
               $componenttotals{$data[0]} = {FLASH => 0, RAM => 0, UNKNOWN => 0};
            }
            
            $componenttotals{$data[0]}{$data[3]} = $componenttotals{$data[0]}{$data[3]} + $data[4];
            
            # Handle the first entry for a process and then add values
            if (!exists $processtotals{$processname})
            {
               $processtotals{$processname} = {FLASH => 0, RAM => 0, UNKNOWN => 0};
            }
            
            $processtotals{$processname}{$data[3]} = $processtotals{$processname}{$data[3]} + $data[4];
         }
      }
      
      close CSVFILE;
   }
}     

# Now create the grouped output files; process then component
open (OUTFILE, ">", $path_to_output_files."/".FNAME_COMPONENTOUTPUT);

print OUTFILE "Component, Code, Ram, Unmapped\n";
foreach my $component (keys %componenttotals)
{
  print OUTFILE $component;
  print OUTFILE ",";
  print OUTFILE $componenttotals{$component}{FLASH};
  print OUTFILE ",";
  print OUTFILE $componenttotals{$component}{RAM};
  print OUTFILE ",";
  print OUTFILE $componenttotals{$component}{UNKNOWN};
  print OUTFILE "\n";
}

close OUTFILE;

open (OUTFILE, ">", $path_to_output_files."/".FNAME_PROCESSOUTPUT);

print OUTFILE "Process, Code, Ram, Unmapped\n";
foreach my $process (keys %processtotals)
{
  print OUTFILE $process;
  print OUTFILE ",";
  print OUTFILE $processtotals{$process}{FLASH};
  print OUTFILE ",";
  print OUTFILE $processtotals{$process}{RAM};
  print OUTFILE ",";
  print OUTFILE $processtotals{$process}{UNKNOWN};
  print OUTFILE "\n";
  
}

close OUTFILE;

print "Script completed, output written to:\n";
print " Combined components: [".$path_to_output_files."/".FNAME_COMPONENTOUTPUT."]\n";
print " Combined processes: [".$path_to_output_files."/".FNAME_PROCESSOUTPUT."]\n";

exit(0);