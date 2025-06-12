#!/usr/bin/perl -w

use strict;
use File::Find;
use FileHandle;
use URI::Escape;
use JSON qw( decode_json );     # From CPAN


our %CONFIG;

# klocwork web API parameters
my $API = "/review/api";


################################################################################
#
# SUB: KW_LoadConfig($url, $project, $file)
#
# Loads the specified config file into the specified project
#
# PARAM:
# $url     URL of server that contains this project
# $project    Name of KW project to load config too
# $cfgfile    Config file name (needs to follow naming convention as specified in
#             http://ukklocwork.uk.nds.com:8090/documentation/help/configuration_files_you_can_edit.htm)
#

sub KW_LoadConfig($$$)
{
   my ($url, $project, $cfgfile) = @_;
   my ($stdout, $rtn);

   if(($rtn = ShellCmd($CONFIG{kwexepath}."/bin/kwadmin", "--url ".$url." import-config ".$project." \"".$cfgfile."\"", \$stdout)) == 0)
   {
      print "Loaded config file: $cfgfile\n" if $CONFIG{verbose};
   }

   # TODO: Use of uninitialised value in print
   print $stdout if $CONFIG{verbose};

   return($rtn==0?1:0);
}

################################################################################
#
# SUB: KW_OpenProject($url, $project)
#
# Creates or verifies that a project exists on the specified KW server
#
# PARAM:
# $url        URL of server that needs to contain this project
# $project    Name of KW project to validate/create
#

sub KW_OpenProject($$)
{
   my ($url, $project) = @_;
   my $stdout;
   my $rtn=-1;

   # Does it already exist?
   # TODO: Use new function KW_GetProjectList() in future
   if(($rtn = ShellCmd($CONFIG{kwexepath}."/bin/kwadmin", "--url ".$url." list-projects", \$stdout)) == 0)
   {
      if($stdout !~ /\b$project\b/)
      {
         # If not create it - and configure?
         $rtn = ShellCmd($CONFIG{kwexepath}."/bin/kwadmin", "--url ".$url." create-project ".$project, undef);
         print "Project [$project] has been created\n" if $CONFIG{verbose};
      }
      else
      {
         print "Project [$project] already exists, doing nothing\n" if $CONFIG{verbose};
      }

      # Need to remove all existing system configuration files
      # KW_ClearConfig($url, $project);
   }

   return($rtn==0?1:0);
}

################################################################################
#
# SUB: KW_GetProjectList($url)
#
# Returns a list of projects on a given server URL
#
# PARAM:
#  $url        URL of server that needs to be queried
#
# RETURN
#  @prjlist     List of projects on server
#

sub KW_GetProjectList($)
{
   my ($url) = @_;
   my $stdout;
   my @prjlist;

   # make the call
   if(ShellCmd($CONFIG{kwexepath}."/bin/kwadmin", "--url ".$url." list-projects", \$stdout) == 0)
   {
      # Create a list from the string stdout string
      # Eliminate any extra branch descriptives from the project name
      # e.g. "DMS_SUPERSUITE (branch of DMS_MASTER:D43_0_85)"
      # regexp: <SPACE> followed by <ANYCHAR> more than one
      $stdout =~ s/\ .+//g;
      @prjlist = split(/\s/, $stdout);
   }
   else
   {
      print "ERROR: Unable to retrive the project list:\n".$stdout."\n";
   }

   return(@prjlist);
}

################################################################################
#
# SUB: KW_GetBuildList($url, $project)
#
# Returns the full list of builds loaded onto the named URL/PROJECT
#
# PARAM:
#   $url        URL of server that needs to be queried
#   $project    The project on the server to be queried
#
# RETURN
#   @buildlist  Text array of all the builds that were found
#

sub KW_GetBuildList($$)
{
   my ($url, $project) = @_;
   my $stdout;
   my @buildlist;

   # make the call
   if(ShellCmd($CONFIG{kwexepath}."/bin/kwadmin", "--url ".$url." list-builds ".$project, \$stdout) == 0)
   {
      # Catch also where the command is succesful, but there are no builds present!
      # It's a string, not a rtncode - just don't name the project "no builds found for project" :-)
      if(!grep(/^no builds found for project/i, $stdout))
      {
         # Create a list from the string stdout string
         @buildlist = split(/\s/, $stdout);
      }
   }

   return(@buildlist);
}

################################################################################
#
# SUB: KW_GetBuildDetails($url, $project, $build)
#
# Returns the full property list associated to the named build
#
# PARAM:
#   $url        URL of server that needs to be queried
#   $project    The project on the server to be queried
#   $build      A valid build name
#
# RETURN
#   %buildprops  Hashs array of the build properties
#
# TODO
#   For some reason, the User LDAP details are returned too - at least in windows testing
#   This does not affect the current operation, but worth remembering for the future
#

sub KW_GetBuildDetails($$$)
{
   my ($url, $project, $build) = @_;
   my $stdout;
   my %buildprops;

   # make the call
   if(ShellCmd($CONFIG{kwexepath}."/bin/kwadmin", "--url ".$url." get-build-properties ".$project." ".$build, \$stdout) == 0)
   {
      # Get rid of first line if it is a comment
      $stdout =~ s/#.*//g;
      # Sure there's a better way to not have to remove the spare new line now...
      $stdout =~ s/^\s+//;
      
      # Split on a new line, then build the hash table
      # Got caught out with equal symbols in the LDAP details 
      foreach(split(/\n/,$stdout))
      {
          $_ =~ /([^=]+)=(.*)/;
          $buildprops{$1} = $2;
      }
   }

   return(%buildprops);
}

################################################################################
#
# SUB: KW_DeleteBuild($url, $project, $build)
#
# Deletes the specified build
#
# PARAM:
#   $url        URL of server that needs to be queried
#   $project    The project on the server to be queried
#   $build      A valid build name
#
# RETURN
#    0 on success
#   !0 on failure (return code of delete-build kwadmin call)
#

sub KW_DeleteBuild($$$)
{
   my ($url, $project, $build) = @_;
   my $stdout;

   # make the call
   my $rtncode = ShellCmd($CONFIG{kwexepath}."/bin/kwadmin", "--url ".$url." delete-build ".$project." ".$build, \$stdout);

   return($rtncode);
}


sub KW_ClearConfig($$;$)
{
   my ($url, $project, $filename) = @_;
   my ($stdout, $rtn);

   if(defined $filename)
   {
      $rtn = ShellCmd($CONFIG{kwexepath}."/bin/kwadmin", "--url ".$url." delete-config ".$project." ".$filename, \$stdout);
      print "Deleting config file ($filename) >> ".$stdout."\n" if $CONFIG{verbose};
   }
   else
   {
      # Get the full list of config files
      ShellCmd($CONFIG{kwexepath}."/bin/kwadmin", "--url ".$url." list-config-files ".$project, \$stdout);
      foreach( split /^/, $stdout)
      {
         # Grab just the file part...
         $_ =~ /\b(.*)\(/;
         $rtn = ShellCmd($CONFIG{kwexepath}."/bin/kwadmin", "--url ".$url." delete-config ".$project." ".$1, undef);
         print "Deleting config file ($1) >> retcode: ".$rtn."\n" if $CONFIG{verbose};
      }
   }
}

################################################################################
#
# SUB: KW_ServerExists ($url)
#
#  Returns true if the server exists and is running a KW server
#
# PARAM:
#  $url  URL of required server to test
#
# RETURN:
#  1 if Server exists or 0 if not
#

sub KW_ServerExists($)
{
   return(ShellCmd($CONFIG{kwexepath}."/bin/kwadmin", "--url ".$_[0]." get-projects-root", undef) == 0?1:0);
}

################################################################################
#
# SUB: KW_UserProjectExists ($url, $project)
#
# Checks to see if a given project exists on the named server (uses user side tools)
#
# PARAM:
#   url        KW server in question
#   project    Name of project to query
#
# RETURN:
#   1 if project exists, 0 if not
#

sub KW_UserProjectExists($$)
{
   my ($url, $project) = @_;
   my $stdout;
   my $rtn = 0;

   if(ShellCmd($CONFIG{kwexepath}."/bin/kwcheck", "list-projects --url ".$url, \$stdout) == 0)
   {
      if($stdout =~ /\b$project\b/)
      {
         # project does exist!
         $rtn = 1;
      }
      else
      {
         print "Project [".$project."] cannot be found on server [".$url."]\n" if $CONFIG{verbose};
      }
   }
   else
   {
      print "Server [".$url."] is inaccesible, doesn't exist or you need to run kwauth\n" if $CONFIG{verbose};
   }

   return($rtn);
}

################################################################################
#
# SUB: KW_CheckBuildName ($url, $project, $buildname)
#
# PARAM:
#
#
sub KW_CheckBuildName ($$$)
{
   my ($url, $project, $buildname) = @_;
   my $stdout;

   $buildname = $buildname||"UNDEF";

   # Trim and check chars in buildname, and replace non-word chars with underscores
   $buildname = rtrim($buildname, '\W', '_');

   # Need to truncate if len(project)+len(buildname) > 64 chars, then truncate to leave space
   # for datetime integer (hours elapsed in current year)
   if ((length($project) + length($buildname)) >= 64)
   {
      $buildname = substr($buildname, 0, (64 - 5 - length($project)));
   }

   # Does it already exist?
   if(ShellCmd($CONFIG{kwexepath}."/bin/kwadmin", "--url ".$url." list-builds ".$project, \$stdout) == 0)
   {
      if($stdout =~ /\b$buildname\b/)
      {
         # Build name does exist or is undefined, so we need to propose a new one - by the hour of year
         $buildname = $buildname."_".(int(time()/3600)%(24*365));
      }
   }

   # Now double check that the new name doesn't exist!
   if($stdout =~ /\b$buildname\b/)
   {
      print "Tried to create unique name, but failed [".$buildname."] - it already exists on the server (".$url.") at the moment\n" if $CONFIG{verbose};
      undef $buildname;
   }

   return($buildname);
}

################################################################################
#
# SUB: KW_BuildProject ($buildspec, $url, $project, $buildroot, $srcroot, $checkers, $compiler, $linker)
#
# PARAM:
#
#

sub KW_BuildProject ($$$$;$$$$)
{
   my ($buildspec, $url, $project, $buildroot, $srcroot,  $knowledgebase, $compiler, $linker) = @_;
   my $args = "";
   my ($stdout, $rtn);

   # Build the command line
   $args .= " --url ".$url."/".$project;
   # General details
   $args .= " --verbose --incremental";
   # License details
   $args .= " --license-host uklicenses.uk.nds.com --license-port 27001";
   # Knowledge base overrides
   $args .= " --use-fbkb ".$knowledgebase if defined $knowledgebase;
   # compiler options
   $args .= " --add-compiler-options \"".GetFileContents($compiler)."\"" if defined $compiler;
   # linker options
   $args .= " --add-linker-options \"".GetFileContents($linker)."\"" if defined $linker;
   # Additional details
   $args .= " --jobs-num auto";
   # Tables location
   $args .= " --tables-directory \"".$buildroot."/tables\"";
   # Build log location
   $args .= " --log-file \"".$buildroot."/builds/build.log"."\"";
   # Build spec location
   $args .= " \"".$buildspec."\"";
   # Replace paths
   $args .= " --replace-path \"".$srcroot."=/"."\"";
   

   if(($rtn = ShellCmd($CONFIG{kwexepath}."/bin/kwbuildproject", $args, \$stdout)) != 0)
   {
      print $args."\n";
      print "KWBUILDPROJECT Failed!!!  Error output:\n" if $CONFIG{verbose};
      print $stdout if $CONFIG{verbose};
   }

   return($rtn==0?1:0);
}

################################################################################
#
# SUB: KW_LoadBuildAnalysis($url, $project, $buildname, $tabledir)
#   Loads the analysed project into the server URL
#
# PARAM:
#  $url        URL and PORT of klocwork server to take this analysis
#  $project    Name of KW project (on server) that analysis will get loaded to
#  $buildname  Unique build name for anlaysis
#  $tabledir   Location of tables directory with the analysis
#
# RETURNS:
#  1 on success
#

sub KW_LoadBuildAnalysis($$$$)
{
   my ($url, $project, $buildname, $tabledir) = @_;
   my $args = undef;
   my ($stdout, $rtn);

   # Build argument list
   $args .= " --url ".$url;
   $args .= " load";
   $args .= " ".$project;
   $args .= " ".$tabledir;
   $args .= " --name ".$buildname;
   $args .= " --copy-sources";

   if(($rtn = ShellCmd($CONFIG{kwexepath}."/bin/kwadmin", $args, \$stdout)) != 0)
   {
      print "Klocwork load failed!!!  Error output:\n" if $CONFIG{verbose};
      print $stdout if $CONFIG{verbose};
   }

   return($rtn==0?1:0);
}

################################################################################
#
# SUB: KW_GetUserName ($kwdatapath)
#
# Gets the fully qualified username for use in web API from the file in data 
#
# PARAM:
# $kwdatapath The path where the /auth/uname file can be found
#
# RETURN:
# $username ; full username like klocwork@uk.nds.com; undef if not found
sub KW_GetUserName($)
{
    my ($kwdatapath) = @_;
	my $username = undef; #will return undef if cannot read it
	open FILE, $kwdatapath."/auth/uname" or print $!;
	while (my $line = <FILE>) {
		 chomp($line);
         # Remove leading and trailing whitespace
         my $line = trim($line);
         # Exclude empty lines and comments
         if ($line && $line !~ /#/)
         {
			$username = $line;
         }
	 }
	close FILE;

	return $username;
}

################################################################################
#
# SUB: KW_GetAuthToken
#
# Gets the auth token from data directory for use in web API  
#
# PARAM:
#   $kwdatapath : The path the ltoken file can be found in
#   $url : url of server....like http://ukklocwork1.uk.nds.com:9999
#
# RETURN:
# $token ; auth token; undef if not found
sub KW_GetAuthToken($$)
{
   my ($kwdatapath, $url) = @_;
	my $token = undef; #will return undef if cannot find a token
	
	#open auth/ltoken file and read contents
	my %alltokens;
	open FILE, $kwdatapath."/auth/ltoken" or print $!;
	while (my $line = <FILE>) {
		 chomp($line);
		 my @fields = split /;/, $line;
		 print "host: $fields[0] port: $fields[1] token: $fields[3] found\n";
		 $alltokens{"http://".$fields[0].":".$fields[1]} = $fields[3];
	 }
	close FILE;
	
	$token = $alltokens{$url};
	print "token selected for use in Web API is:$token\n";

	return $token;
}

################################################################################
#
# SUB: KW_GenerateReports($url, $project, $buildname, $kwdatapath, $path)
#
# Generate a full set of report files against a particular server side KW scan
#
# PARAM:
# $url        HTTP url of KW server location including port number
# $project    The KW project name to generate a report against
# $buildname  The desired build that is to be reported on
# $kwdatapath The path to the klocwork data files
# $path       The folder where the reports are to be generated in
#
# RETURNS:
#  $path that was passed in as $path or undef if command failed
#

sub KW_GenerateReports($$$$$)
{
   my ($url, $project, $buildname, $kwdatapath, $path) = @_;
   my $args = undef;
   my $stdout;

	my $filename = $path."/".STR_KWRESULTSFILETXT;
	my $outputFile = FileHandle->new("> $filename");

	#get the fully qualified username for invoking the web API from the data area
	my $kwusername = KW_GetUserName($kwdatapath);

	print "my username for web api is $kwusername \n";

	#get the auth token for invoking the web API
	my $token = KW_GetAuthToken($kwdatapath, $url);

	print "my token is $token \n";
   
	# Build URL
	$url = $url.$API;
	my $query = "build:$buildname state:new,existing,recurred status:analyze,fix";
	my $encodedquery = uri_escape($query);

	my $kwURL = "--data \"action=search&user=$kwusername&ltoken=$token&project=$project&query=$query \" \"$url\"";
	print "URL is: $kwURL\n";

	my $kwprojectissues = `curl -s $kwURL`;
	#			print "data is: $kwprojectissues\n";
#	print Dumper $kwprojectissues;

	my @projectissues = DecodeJSONIssues($kwprojectissues);
	# Print the contents of the txt file into the relevant output file
	#print $outputFile "@projectissues";

	foreach my $item (@projectissues) {
		print $outputFile $item."\n";
	}

	# Cleanup file handles
	$outputFile->close();

   return($path);
}



################################################################################
#
# SUB: DecodeJSONIssues (rawissues)
#
# Decodes the JSON of the issues and returns the infor required for analysis 
#
# PARAM:
# $rawissues      the raw data from the web API
#
#
# RETURN:
# @issues ; array of data with format of each item: file;code;status;stateLF
sub DecodeJSONIssues()
{
	
   my ($rawissues) = @_;

	# Split into individual lines
	my @issues = split(/\r?\n/, $rawissues);
	foreach my $item (@issues) {
#		print "BEFORE line $item\n";
		# Decode the entire JSON
		my $decoded_json = decode_json( $item );
		# you'll get this (it'll print out); comment this when done.
#		print Dumper $decoded_json;
		$item = $decoded_json->{'file'}.";".$decoded_json->{'code'}.$decoded_json->{'id'}.";".$decoded_json->{'status'}.";".$decoded_json->{'state'}.";".$decoded_json->{'url'};
#		print "AFTER line $item\n";		
	}
	
	return @issues;
}

################################################################################
#
# SUB: KW_CreateUserContainer($;$)
#
# Creates the project and settings directories for the local user KW scan
# Takes an optional URL parameter to identify if the scan run needs to be
# sync'd to an existing server and project
#
# PARAMS:
# $buildroot  The buildroot where the scan container is to be created.  Folder
#             needs to exist
# $url        [OPTIONAL] Full url to KW server and project that is to be used
#             as the sync reference.
#             For example: http://ukklocwork1.uk.nds.com:9999/TIP_RMF_src_fupd_pac0302kw
#
# RETURNS
#            1 on success
#
#
sub KW_CreateUserContainer($;$$)
{
   my ($buildroot, $url, $project) = @_;
   my $args = "";
   my $stdout = "";
   my $rtncode = 0;

   $args .= " create";
   $args .= ((defined $url && defined $project)?(" --url ".$url.'/'.$project):" --license-host uklicenses.uk.nds.com --license-port 27001");
   $args .= " --project-dir ".$buildroot."/.kwlp";
   $args .= " --settings-dir ".$buildroot."/.kwps";

   $rtncode = ShellCmd($CONFIG{kwexepath}."/bin/kwcheck", $args, \$stdout);

   if($rtncode != 0)
   {
      print "Command failed [".$rtncode."] ".$stdout."\n"
   }

   return($rtncode == 0);
}


################################################################################
#
# SUB: KW_RunUserScan($$)
#
# Kicks off the kwcheck "run" on the configured scan container created in an
# existing $buildroot location against a specified $buildspec
#
# PARAMS:
# $buildroot  Existing location of buildroot where the previous scan container
#             was creatd
# $buildspec  Absolute path to the buildspec to use in the scan
#
# RETURNS
# 1 on success
#

sub KW_RunUserScan($$)
{
   my ($buildroot, $buildspec) = @_;
   my $args = "";
   my $stdout = "";
   my $rtncode = 0;

   $args .= " run";
   $args .= " --jobs-num auto";
   $args .= " --system";
   $args .= " -b ".$buildspec;
   $args .= " --project-dir ".$buildroot."/.kwlp";
   $args .= " -F quiet";

   if(ShellCmd($CONFIG{kwexepath}."/bin/kwcheck", $args, \$stdout) != 0)
   {
      print "Command failed [".$rtncode."]\n"
   }

   return($rtncode == 0);
}

################################################################################
#
# SUB: KW_GenerateUserReports($;%)
#
# Creates a scriptable report list (-F scriptable) from the last scan triggered
# in the scan container.
# Optional reference to a hash array can be returned containing the count summaries
#
# PARAMS:
# $buildroot  Existing location of buildroot where the previous scan container
#             was creatd
# \%resultcnt [OPTIONAL] reference to a hash array to store count summary and location
#             of the final report file
#
# RETURN
# 1 on success
#

sub KW_GenerateUserReports($$$;$)
{
   my ($buildroot, $sourceroot, $component, $results) = @_;
   my $args = "";
   my $stdout = "";
   my $rtncode = 0;

   $args .= " list";
   $args .= " --project-dir ".$buildroot."/.kwlp";
   $args .= " --system";
   $args .= " -F scriptable --report ".$buildroot."/".STR_KWRESULTSFILETXT;

   $rtncode = ShellCmd($CONFIG{kwexepath}."/bin/kwcheck", $args, \$stdout);

   print $stdout if $CONFIG{verbose};

   if($rtncode != 0)
   {
      print "Command failed [".$rtncode."]\n"
   }

   return($rtncode == 0);
}


################################################################################
#
# SUB: KW_LoadUserConfig($$)
#
# Loads individual configuration files into the scan container created in $buildroot
# Please refer to kwchck import for details of the file types
#
# PARAMS:
# $buildroot  Existing location of buildroot where the previous scan container
#             was creatd
# $configfile The absoulte path to the config file to load
#
# RETURN
# 1 on success
#

sub KW_LoadUserConfig($$)
{
   my ($buildroot, $configfile) = @_;
   my $args = "";
   my $stdout = "";
   my $rtncode = 0;

   $args .= " import";
   $args .= " --project-dir ".$buildroot."/.kwlp";
   $args .= " ".$configfile;

   $rtncode = ShellCmd($CONFIG{kwexepath}."/bin/kwcheck", $args, \$stdout);

   print $stdout if $CONFIG{verbose};

   if($rtncode != 0)
   {
      print "Command failed [".$rtncode."]\n"
   }

   return($rtncode == 0);
}

################################################################################
#
# Helper functions for SUB: KW_ProcessResultsText()
#
################################################################################

sub find_component_root( $$;$ );


sub find_component_root( $$;$ )
{
    my ($source_root, $component, $search_depth ) = @_;
    my $component_root;

    $search_depth = (defined($search_depth)?$search_depth:0);

    if ($search_depth++ < 2)
    {
        if (!opendir(my $dh, $source_root))
        {
            print "Unable to open $source_root\n";
        }
        else
        {
            while(!defined($component_root) && (my $dirname = readdir $dh))
            {
                if ($dirname eq $component )
                {
                    $component_root = "$source_root/$dirname";
                }
                # Ignore up and down dir anchors
                elsif ( ($dirname ne '.') && (($dirname ne '..')) )
                {
                    $component_root = find_component_root( "$source_root/$dirname", $component, $search_depth);
                }
            };

            closedir $dh;
        }
    }

    return $component_root;
}

sub get_absolute_path( $ )
{
    my ( $filepath ) = @_;

    my $absolute_path = qx/readlink -f $filepath/;
    chomp($absolute_path);

    #If readlink fails, just return input filepath
    if (!$absolute_path)
    {
        $absolute_path = $filepath;
    }

    #Ensure path delimiter is always '/'
    $absolute_path =~ s/\\/\//g;

    return $absolute_path;
}


################################################################################
#
# SUB: ProcessResultsText($resultsfile, $sourceroot, $component, $filepath_index, \%results)
#
#      Make "src" and "test" results files from specified text results file
#      src results file contains results only for files in the component source tree
#      that does not have './test/' in its path
#      test results file contains results only for files in the compoent source tree
#      that does have './test/' in its path
#
# PARAM:
#   $resultsfile - text results file to process
#   $sourceroot - path to source root
#   $component - name of component
#   $filepath_index - index of file path in KW text results file
#   $status_index - index of status in KW text results file
#   $results - (optional) reference to hash of results set
#
# OUTPUT
#   file <resultsfilepath>/src.<resultfilename>
#   file  <resultsfilepath>/test.<resultfilename>
#   results - calulates the number of 'local' & 'system' issues in each KW state.
#
#
# RETURNS:
#  1 on success
#
sub ProcessResultsText($$$$$;$)
{
    my $success = 0;
    my ($resultsfile, $sourceroot, $component, $filepath_index, $status_index, $results_statistics ) = @_;
    my ( @results_list, @result_line_parts, @absolute_source_files );
    my $componentroot;

    #Extract results path
    my($resultsname, $resultspath, $resultssuffix) = fileparse($resultsfile);

    #Construct "src' and 'test result file names"
    my $src_results = $resultspath.'src.'.$resultsname;
    my $test_results = $resultspath.'test.'.$resultsname;
    print "all results: $resultsfile\n" if $CONFIG{verbose};
    print "src results: $src_results\n" if $CONFIG{verbose};
    print "test results: $test_results\n" if $CONFIG{verbose};

    #Ensure source root is an absolute path
    $sourceroot = get_absolute_path( $sourceroot );
    print "absolute sourceroot: $sourceroot\n" if $CONFIG{verbose};

    if (defined $component)
    {
        #Determine component_root from source_root by walking sub-dirs till find COMP dir
        $componentroot = find_component_root( $sourceroot, $component );

        if (defined $componentroot)
        {
            print "componentroot: $componentroot\n" if $CONFIG{verbose};

            #List of component root sub directories to exclude from source scan
            my @excluded_root_subdirectories = qw( build );
            my @file_extensions = qw ( c cpp h hpp );
            #Find all files in component "root" directory tree
            my %componentfiles = GetFileList($componentroot, \@file_extensions, \@excluded_root_subdirectories);

            #Construct list of absolute paths for component source files
            foreach (@{$componentfiles{fnames}})
            {
                my %file = %{$_};
                push (@absolute_source_files, get_absolute_path($componentfiles{abspath}.(substr $file{full}, 1)));
            }
        }
        else
        {
            print "No componentroot found for component: $component" if $CONFIG{verbose};
        }
    }

    if ($success = (open( RESULTS, "+>>$resultsfile" ) && open( SRC, ">$src_results" ) && open( TEST, ">$test_results" )))
    {
        #Read results from start of file
        seek(RESULTS, 0, 0);
        @results_list = <RESULTS>;
        chomp(@results_list);

        my $system_search = ';'.STR_KWISSUESCOPESYSTEM.';';
        my $local_search = ';'.STR_KWISSUESCOPELOCAL.';';

        #Populate 'src' and 'test' results
        foreach my $result_line (@results_list)
        {
            #Split results line by ";"
            @result_line_parts = split( /;/, $result_line );

            #Extract filepath from result line, then determin absolute path of this file.
            my $absolute_result_file = get_absolute_path( $result_line_parts[$filepath_index] );

            foreach my $absolute_source_file (@absolute_source_files)
            {
                if (rindex( $absolute_source_file, $absolute_result_file ) >= 0 )
                {
                    if ( $absolute_result_file =~ m/\/test\// )
                    {
                        print TEST "$result_line\n";
                        $results_statistics->{(STR_KWTESTFILES)}->{(STR_KWISSUESCOPESYSTEM)}->{$result_line_parts[$status_index]} += grep(/$system_search/, $result_line);
                        $results_statistics->{(STR_KWTESTFILES)}->{ (STR_KWISSUESCOPELOCAL)}->{$result_line_parts[$status_index]} += grep(/$local_search/,  $result_line);
                        last;
                    }
                    else
                    {
                        print SRC "$result_line\n";
                        $results_statistics->{(STR_KWSOURCEFILES)}->{(STR_KWISSUESCOPESYSTEM)}->{$result_line_parts[$status_index]} += grep(/$system_search/, $result_line);
                        $results_statistics->{(STR_KWSOURCEFILES)}->{ (STR_KWISSUESCOPELOCAL)}->{$result_line_parts[$status_index]} += grep(/$local_search/,  $result_line);
                        last;
                    }
                }
            }
        }
    }
    else
    {
        print "Unable to open results files: $resultsfile, $src_results or $test_results\n" if $CONFIG{verbose};
    }

    close(RESULTS);
    close(SRC);
    close(TEST);

    if (defined $results_statistics)
    {
        for my $issue_source ( (STR_KWSOURCEFILES), (STR_KWTESTFILES) )
        {
            my $grand_total = 0;

            for my $issue_scope ( (STR_KWISSUESCOPESYSTEM), (STR_KWISSUESCOPELOCAL) )
            {
                for my $issue_state ( keys %{ $results_statistics->{$issue_source}->{$issue_scope} } )
                {
                    if ($issue_state ne STR_KWREPORTTOTAL)
                    {
                        $results_statistics->{$issue_source}->{$issue_scope}->{(STR_KWREPORTTOTAL)} += $results_statistics->{$issue_source}->{$issue_scope}->{$issue_state};
                    }
                }

                $grand_total += $results_statistics->{$issue_source}->{$issue_scope}->{(STR_KWREPORTTOTAL)};
            }

            $results_statistics->{$issue_source}->{(STR_KWREPORTTOTAL)} = $grand_total;
        }

        $results_statistics->{(STR_KWSOURCEFILES)}->{(STR_KWREPORTNAME)} = $src_results;
        $results_statistics->{(STR_KWTESTFILES)}->{(STR_KWREPORTNAME)} = $test_results;
    }

    return $success;
}

sub ProcessDMSResultsText($$$$$;$)
{
    my $success = 0;
    my ($resultsfile, $sourceroot, $component, $filepath_index, $status_index, $results_statistics ) = @_;
    my ( @results_list, @result_line_parts, @absolute_source_files );
    my $componentroot;

    #Extract results path
    my($resultsname, $resultspath, $resultssuffix) = fileparse($resultsfile);

    #Construct "src' and 'test result file names"
    my $src_results = $resultspath.'src.'.$resultsname;
    my $test_results = $resultspath.'test.'.$resultsname;
    print "all results: $resultsfile\n" if $CONFIG{verbose};
    print "src results: $src_results\n" if $CONFIG{verbose};
    print "test results: $test_results\n" if $CONFIG{verbose};

    #Ensure source root is an absolute path
    $sourceroot = get_absolute_path( $sourceroot );
    print "absolute sourceroot: $sourceroot\n" if $CONFIG{verbose};

    if (defined $component)
    {
        #Determine component_root from source_root by walking sub-dirs till find COMP dir
        $componentroot = find_component_root( $sourceroot, $component );

        if (defined $componentroot)
        {
            print "componentroot: $componentroot\n" if $CONFIG{verbose};

            #List of component root sub directories to exclude from source scan
            my @excluded_root_subdirectories = qw( build );
            my @file_extensions = qw ( c cpp h hpp );
            #Find all files in component "root" directory tree
            my %componentfiles = GetFileList($componentroot, \@file_extensions, \@excluded_root_subdirectories);

            #Construct list of absolute paths for component source files
            foreach (@{$componentfiles{fnames}})
            {
                my %file = %{$_};
                push (@absolute_source_files, get_absolute_path($componentfiles{abspath}.(substr $file{full}, 1)));
            }
        }
        else
        {
            print "No componentroot found for component: $component" if $CONFIG{verbose};
        }
    }

    if ($success = (open( RESULTS, "+>>$resultsfile" ) && open( SRC, ">$src_results" ) && open( TEST, ">$test_results" )))
    {
        #Read results from start of file
        seek(RESULTS, 0, 0);
        @results_list = <RESULTS>;
        chomp(@results_list);

        my $system_search = ';'.STR_KWISSUESCOPESYSTEM.';';
        my $local_search = ';'.STR_KWISSUESCOPELOCAL.';';
        #Populate 'src' and 'test' results
        foreach my $result_line (@results_list)
        {
            #Split results line by ";"
            @result_line_parts = split( /;/, $result_line );

            #Extract filepath from result line, then determin absolute path of this file.
            my $absolute_result_file = get_absolute_path( $result_line_parts[$filepath_index] );

            foreach my $absolute_source_file (@absolute_source_files)
            {
	            if ( $absolute_result_file =~ m/$sourceroot\/services\// || $absolute_result_file =~ m/\/$component\// ) #DMS services and components specific
	            {
	            	print SRC "$result_line\n";
	                $results_statistics->{(STR_KWSOURCEFILES)}->{(STR_KWISSUESCOPESYSTEM)}->{$result_line_parts[$status_index]} += grep(/$system_search/, $result_line);
	                $results_statistics->{(STR_KWSOURCEFILES)}->{ (STR_KWISSUESCOPELOCAL)}->{$result_line_parts[$status_index]} += grep(/$local_search/,  $result_line);
	                last;
	            }
            }
        }
    }
    else
    {
        print "Unable to open results files: $resultsfile, $src_results or $test_results\n" if $CONFIG{verbose};
    }

    close(RESULTS);
    close(SRC);
    close(TEST);

    if (defined $results_statistics)
    {
        for my $issue_source ( (STR_KWSOURCEFILES), (STR_KWTESTFILES) )
        {
            my $grand_total = 0;

            for my $issue_scope ( (STR_KWISSUESCOPESYSTEM), (STR_KWISSUESCOPELOCAL) )
            {
                for my $issue_state ( keys %{ $results_statistics->{$issue_source}->{$issue_scope} } )
                {
                    if ($issue_state ne STR_KWREPORTTOTAL)
                    {
                        $results_statistics->{$issue_source}->{$issue_scope}->{(STR_KWREPORTTOTAL)} += $results_statistics->{$issue_source}->{$issue_scope}->{$issue_state};
                    }
                }

                $grand_total += $results_statistics->{$issue_source}->{$issue_scope}->{(STR_KWREPORTTOTAL)};
            }

            $results_statistics->{$issue_source}->{(STR_KWREPORTTOTAL)} = $grand_total;
        }

        $results_statistics->{(STR_KWSOURCEFILES)}->{(STR_KWREPORTNAME)} = $src_results;
        $results_statistics->{(STR_KWTESTFILES)}->{(STR_KWREPORTNAME)} = $test_results;
    }

    return $success;
}
################################################################################
#
# SUB: KW_ProcessResultsText($resultsfile, $sourceroot, $component)
#
#      Make "src" and "test" results files from specified text results file
#
# PARAM:
#   $resultsfile - text format results file to process
#   $sourceroot - path to source root
#   $component - name of component
#
# OUTPUT
#   file <resultsfilepath>/src.<resultfilename>
#   file  <resultsfilepath>/test.<resultfilename>
#
# RETURNS:
#  1 on success
#

sub KW_ProcessResultsText($$$)
{
    my ($resultsfile, $sourceroot, $component ) = @_;
    if($component =~ m/^DMS_([a-zA-Z_])+_Suite$/)
    {
    	return( ProcessDMSResultsText($resultsfile, $sourceroot, $component, 0, 3)); 
    }
    else
    {
    	return( ProcessResultsText($resultsfile, $sourceroot, $component, 0, 3));    	
    }
}

################################################################################
#
# SUB: KW_ProcessUserResults($resultsfile, $sourceroot, $component, \%results)
#
#      Make "src" and "test" results files from specified text results file
#
# PARAM:
#   $resultsfile - text format results file to process
#   $sourceroot - path to source root
#   $component - name of component
#   \%results - reference to hash of results set
#
# OUTPUT
#   file <resultsfilepath>/src.<resultfilename>
#   file  <resultsfilepath>/test.<resultfilename>
#   results - populates results table hash
#
# RETURNS:
#  1 on success
#

sub KW_ProcessUserResultsText($$$$)
{
    my ($resultsfile, $sourceroot, $component, $results ) = @_;

    if($component =~ m/^DMS_([a-zA-Z_])+_Suite$/)
    {  
    	return( ProcessDMSResultsText($resultsfile, $sourceroot, $component, 1, 13, $results) );
    }
    else
    {
    	return( ProcessResultsText($resultsfile, $sourceroot, $component, 1, 13, $results) );
    }
}


################################################################################
#
# SUB: KW_SyncProjectList($url, $component, $kwprjs, $dryrun)
#
#      Synchronise the listed KW projects and write a sync report to $component.txt 
#
# PARAM:
#   $url - FQDN URL path of KW server (e.g. http://ukklocwork1.uk.nds.com:9999)
#   $component - name of component
#   $kwprjs - Array list of the KW projects that are to be sync'd
#   $dryrun - optional, if defined will perform a dryrun
#
# OUTPUT
#   file <resultsfilepath>/src.<resultfilename>
#   file  <resultsfilepath>/test.<resultfilename>
#   results - populates results table hash
#
# RETURNS:
#  1 on success
#

sub KW_SyncProjectList($$$;$)
{
   my ($url, $component, $kwprjs, $dryrun) = @_;
   my $args = "";
   my $stdout = "";
   my $rtncode = 0;

   foreach my $kwprj (@$kwprjs)
   {
      $args .= " ".$url."/".$kwprj;
   }
   $args .= (defined $dryrun)?" --dry":"";
   $args .= (defined $CONFIG{verbose})?"":" -q";

   $rtncode = ShellCmd($CONFIG{kwexepath}."/bin/kwxsync", $args, \$stdout);
   
   print $stdout if $CONFIG{verbose};

   if($rtncode != 0)
   {
      print "Command failed [".$rtncode."] ".$stdout."\n"
   }

   return($rtncode == 0);
}

################################################################################
#
# SUB: KW_SyncServerProject($urlfrom, $urlto, $project, $dryrun)
#
#      Synchronise the listed KW projects and write a sync report to $component.txt 
#
# PARAM:
#   $urlfrom - FQDN URL path of "from" KW server (e.g. http://ukklocwork1.uk.nds.com:9999)
#   $urlto - FQDN URL path of "to" KW server (e.g. http://ukklocwork1.uk.nds.com:9995)
#   $project - KW project that is to be sync'd
#   $dryrun - optional, if defined will perform a dryrun
#
# OUTPUT
#   file <resultsfilepath>/src.<resultfilename>
#   file  <resultsfilepath>/test.<resultfilename>
#   results - populates results table hash
#
# RETURNS:
#  1 on success
#

sub KW_SyncServerProject($$$;$)
{
   my ($urlfrom, $urlto, $project, $dryrun) = @_;
   my $args = "";
   my $stdout = "";
   my $rtncode = 0;


   $args .= " ".$urlfrom."/".$project;
   $args .= " ".$urlto."/".$project;

   $args .= (defined $dryrun)?" --dry":"";
   $args .= (defined $CONFIG{verbose})?"":" -q";

   $rtncode = ShellCmd($CONFIG{kwexepath}."/bin/kwxsync", $args, \$stdout);
   
   print $stdout if $CONFIG{verbose};

   if($rtncode != 0)
   {
      print "Command failed [".$rtncode."] ".$stdout."\n"
   }

   return($rtncode == 0);
}

################################################################################
#
# SUB: KW_CreateBuildSpec($buildtrace, $buildspec)
#
#      Generate a buildspec from the buildtrace
#
# PARAM:
#   $buildtrace
#   $buildspec
#
# RETURNS:
#  1 on success
#

sub KW_CreateBuildSpec($$)
{
   my ($buildtrace, $buildspec) = @_;
   my $args = "";
   my $stdout = "";
   my $rtncode = 0;
   
   $args .= " --trace-in ".$buildtrace;
   $args .= " --output ".$buildspec;

   if(($rtncode = ShellCmd($CONFIG{kwexepath}."/bin/kwinject", $args, \$stdout)) != 0)
   {
      print "Unable to create the buildspec [".$buildspec."] from the buildtrace [".$buildtrace."]\n";
   }
   
   print ($stdout||"") if $CONFIG{verbose};

   return($rtncode==0?1:0);
}

###############################################################################
1;
