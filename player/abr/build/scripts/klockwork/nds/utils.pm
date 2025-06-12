use Getopt::Long qw(GetOptions);
use File::Find;
use File::Basename;
use File::Copy;
use XML::Simple qw(XMLin XMLout);
use nds::constants;

# Global, setup in root/main perl file
our %CONFIG;
my $SRCROOTSTR = quotemeta("\$(SRCROOT)");

################################################################################
#
# SUB: GetConfig(\%options)
#
# Retrieves a correctly formatted configuration set
#
# PARAMS:
# \%options   The hash of the options format control line (See GetOpts::Long)
#

sub GetConfig($)
{
   # Processing guidelines
   #
   # 1. Read in the default config file and setup the default values (format is exactly the same as the user contributed file)
   # 2. Parse the command line and override the defaults with values contained in a user config file (--kwf) if supplied
   # 3. Parse the command line and override the options as set by the previsou two steps
   #
   # Functions are:
   # 1. Read and process config from a file
   # 2. Read and process config from command line
   #
   # The parsing should be the same for both? Yes - GetOptions() and GetOptionsFromString/Array() - cool
   # GetOptions::Euclid might have been even nicer :-)
   #
   # All default files are called <FILENAME>.conf and stored alongside the perl script
   #

   my (%cfg, %default, %cli, %env, %config) = ();
   my $options = $_[0];

   # Get the CLI parameters first
   GetConfigFromSpec(undef, \%cli, $options);

   # Gets the default parameters from a conf/<MODULE>.conf file
   # TODO: Move the paths to a global visible location - not hardcoded here!
   GetConfigFromSpec("conf/scripts.d/".($cli{kwconfig}||"default").".conf", \%config, $options);

   # The ENV variable params (overrides defaults)
   GetConfigFromEnv(\%config, $options);

   # The KWF parameters from an env variable (if provided)
   if (defined $config{kwf})
   {
      GetConfigFromSpec($config{kwf}, \%config, $options);
   }

   # The KWF parameters from CLI overrides next (if provided)
   if (defined $cli{kwf})
   {
      GetConfigFromSpec($cli{kwf}, \%config, $options);
   }

   # Finally remerge in the CLI values as the trump input form (if defined)
   foreach my $key (keys(%cli))
   {
      if(defined $cli{$key})
      {
         $config{$key} = $cli{$key};
      }
   }

   # Finally (more!), create the kwproject name, if kwproject has not been defined
   if(!defined($config{kwproject}))
   {
      $config{kwproject} = uc($config{component}||STR_NCOMPONENT)."_".
                           lc($config{platform}||STR_NPLATFORM)."_".
                           uc($config{kwprofile}||STR_NPROFILE);
   }

   # Make sure that only underscores are represented for non word characters
   # Weird why \W doesn't work... oh well
   $config{kwproject} =~ s/[^a-zA-Z_0-9]/_/g;
   
   # Oh and setup the nice command if requested and present in the OS
   # nnice is NOT nice :-)
   $config{nicecmd} = "";
   if(!defined $config{nnice})
   {
      $config{nicecmd} = GetNiceCommand();
   } 
   
   # All done...
   # Now write to the environment
   SetConfigToEnv(\%config);

   return(%config);
}

################################################################################
#
# SUB: GetNiceCommand()
#
# Queries and then returns the full (quoted) command to execute 'nice'
#
sub GetNiceCommand()
{
    my $stdout = "";
    my $rtn = "";
    
    # Only bother with Linux...
    if (ShellCmd('whereis', '-b nice 2>/dev/null', \$stdout) == 0)
    {
        my @items = split(':',$stdout);
        
        if ($items[1] =~ /nice/ )
        {
           $rtn = "\"".trim($items[1])."\"";
        }
    }
    
    return($rtn);
}

################################################################################
#
# SUB: SetConfigToEnv(\%config)
#
# Writes the config to the process environment
#

sub SetConfigToEnv($)
{
   my ($c) = @_;

   foreach my $key (keys(%$c))
   {
      if (defined $c->{$key})
      {
         $ENV{'NDS_KW_'.uc $key} = $c->{$key};
      }
   }
}



################################################################################
#
# SUB: Usage()
#
# Prints out usage instructions for CLI script
#

sub Usage()
{
   print "Usage \n";
}

################################################################################
#
# SUB: GetOptionsEx(\%hash, \%options)
#
# Extended GetOptions() fuction to provide auto filling hash functionality.  Something
# that CCPERL does not offer, but ActiveState does.  Basically, pass in a hash
# array as %hash, and a hash array of the options (and format), and the function
# will query the @ARGV and return a filled hash in the %hash variable.
#
# PARAM:
# \%hash     Reference to hash container for option values
# \%options   Reference to hash array of option parameters of form:
#              [OPTION_NAME] => [FORMAT_SPEC]
#            where:
#              OPTION_NAME: name of long form of option
#                 note: prefix the name with a minus char and it will be extended with the
#                 kwoutput type.  E.g. "-nds" => "checker-nds"
#              FORMAT_SPEC: as defined in GetOptions::Long perldoc
#
## RETURN:
# \%c  Reference to filled hash of options
#
# For example:
#     use nds::utils;
#     my %o = ('test1'=>':s', 'test2'=>'=s', 'test3'=>undef);
#     my %c;
#     GetOptionsEx(\%c, \%o);
#     print Dumper(\%c);
#

sub GetOptionsEx($$)
{
   my ($c, $o) = @_;
   my @opt;

   foreach my $k (keys %$o)
   {
      my $str = ($k.($o->{$k}||""));

      # Need to define a container for the ref to exist, if it doesn't already exist
      if(!defined $c->{$k})
      {
         $c->{$k} = undef;
      }

      push  @opt, $str;
      push  @opt, \$c->{$k};
   }

   # Standard GetOptions call...
   GetOptions(@opt);
}


################################################################################
#
# SUB: GetConfigFromSpec($f, \%c, \%o)
#
# Overwrites the config paramters provided in the %c param with the values
# contained within the config file passed in as $f.  Non-matching config values
# are preserved in %c.
#
# PARAM:
# $f  Filename of spec file containing config parameters
# \%c Reference to hash array of existing config params (will be superimposed with new values)
# \%o Reference to hash array of optins see GetOptionsEx()
#
# RETURN:
# \%c  Hash of new super config parameters
#

sub GetConfigFromSpec($$$)
{
   my ($f, $c, $o) = @_;

   # Store the @ARGV for when a file is passed in (it gets overridden)
   # Required to support ccperl.exe as it does not have GetOptionsFromArray()
   my @__ARGV = @ARGV;

   if (defined $f)
   {
      if(-e $f)
      {
         @ARGV = ConfFileToArray($f);
      }
      else
      {
         print "File ".$f." does not exist!\n" if $CONFIG{verbose};
      }
   }

   GetOptionsEx($c, $o) or die "Incorrect parameters - try --usage for help\n";

   # Reset the ARV back to the original....
   @ARGV = @__ARGV;
}

################################################################################
#
# SUB: GetConfigFromEnv(\%c, \%o)
#
# Overwrites the config paramters provided in the %c param with the values
# contained within the CLI @ENV array.  Non-matching config values
# are preserved in %c.
#
# PARAM:
# \%c Reference to hash array of existing config params (will be superimposed with new values)
# \%o Reference to hash array of options see GetOptionsEx()

# RETURN:
# \%c  Hash of new super config parameters
#

sub GetConfigFromEnv($$)
{
   my ($c, $o) = @_;
   my %e = %ENV;

   # Loop though all options to see if defined
   foreach my $key (keys %$o)
   {
      my $ekey = uc "NDS_KW_".uc $key;

      if( defined $e{$ekey})
      {
         $c->{$key} = $e{$ekey};
      }
   }
}

################################################################################
#
# SUB: ConfFileToArray($f)
#
# Reads the contents of file $f and splits them into an array on each line ending
#
# PARAM:
# $f  File to read (must exist)
#
# RETURN:
# @conf  Array of each line item contained within the provided file
#

sub ConfFileToArray($)
{
   my @conf;

   open (MYFILE, $_[0]);
   my $le = $/;
   undef $/;
   @conf = split /$le/, <MYFILE>;
   $/ = $le;
   close (MYFILE);

   return(@conf)
}

################################################################################
#
# SUB: GetFileContents($f)
#
# Reads the contents of file $f directly into a string
#
# PARAM:
# $f  File to read (must exist)
#
# RETURN:
# $str  String value of entire file contents
#

sub GetFileContents($)
{
   my $str;

   if(-e $_[0])
   {
      print "Getting contents for: ".$_[0]."\n" if $CONFIG{verbose};
      open (MYFILE, $_[0]);
      my $le = $/;
      undef $/;
      $str = <MYFILE>;
      $/ = $le;
      close (MYFILE);
   }
   else
   {
      print "File not found: ".$_[0]."\n" if $CONFIG{verbose};
   }

   return($str);
}

################################################################################
#
# SUB: GetFileList($apath, @exts, @exfolders)
#
# Does a recursive search for files of a given array of extensions (@exts) starting from
# the absolute path location ($apath).  The optional @exfolders can be used to specify which
# folders to exclude in the recursive search.
# Returns a hash of the found items, plus a little more useful information too
#
# PARAM:
# $apath      Absolute path to starting point of search
# \@exts  File extension that is to be included (all others excluded)
# \@exfolders  Optional list of folders to exclude
#
# RETURN:
# %cfiles  Hash of count of matches, absolute path anchor, and the found
#          file list (array)
#

sub GetFileList($;$$)
{
   my ($apath, $exts, $exfolders) = @_;
   my %cfiles = ('count' => 0, 'abspath' => $apath, 'fnames' => []);

   find ( { wanted => sub { FindFileFilter($_, $exts, $exfolders, \%cfiles)}, follow => 1, follow_skip => 2}, $apath);

   return(%cfiles);
}


################################################################################
#
# SUB: FindFileFilter($_, \@exts, \@exfolders, \%matches)
#
# Recursive function (callback) to process each file that is found in the Perl
# "find" function
#
# PARAM:
# $_           Output from find function (recurssion)
# \@exts       Reference to array of file extension to search for
# \@exfolders  Refeerence to array of folders to exclude
# \%matches    Storage hash for found items
#
# RETURN:
# NOTHING
#

sub FindFileFilter($$$$)
{
   my $exts = $_[1]||undef;
   my $exfolders = $_[2]||undef;
   my $ffname = $File::Find::name;
   my ($fname, $path, $ext) = fileparse($ffname,'\.\w*$');
   my $matches = $_[3];

   # Checking if the find returned a file first (as there is more likely to be files than folders)
   if(-f $ffname)
   {
      # remove the 'dot' from the filename
      $ext =~ s/\.//;

      if(!defined $exts || ($ext && grep(/$ext/, @$exts)))
      {
         # This is a match
         # Prefix the the full path to the file name
         $ffname =~ s/$matches->{abspath}/\./;
         # Strip starting point from the path
         $path =~ s/$matches->{abspath}//;

         $matches->{fnames}[$matches->{count}] = {'full'=>$ffname,'name'=>$fname,'path'=>$path};
         $matches->{count}++;
      }
   }
   # Then, if a folder, prune it if it is in the exfolders list
   else
   {
      # Compare only the top level folder name
      # i.e.  all characters at the end of the path list (fwd and back slash)
      $ffname =~ m/([^\/\\]*)$/;

      if ($1 && grep(/$1/, @$exfolders))
      {
         $File::Find::prune = 1;
      }
   }
}

################################################################################
#
# SUB: MergeTogether($identifier, $into, $this)
#
# Calls specific handler functions (_merge_$identifier) to intelligently merge
# together two text files
#
# PARAM:
# $identifier  Arbitrary identifier used to locate handler if required.
#              _merge_default() is called if handler does not exist.
# $into        String to merge INTO
# $this        Merge $this string $into here
#
# RETURN:
# $string      Correctly merged string
#

sub MergeTogether($$$)
{
   # Oooh, a dynamic function.  What happens if it does not exist??  throws an error message...
   my $fn = '_merge_'.$_[0];

   if(exists (&{$fn}))
   {
      &{$fn}($_[1], $_[2]);
   }
   else
   {
      _merge_default($_[1], $_[2]);
   }
}

################################################################################
#
# SUB: _merge_checker()
#
# See MergeTogether() for details.  This handles XML files using XML::Simple and
# hash array merging to create the uber XML file
#

sub _merge_checker($$)
{
   # These are XML files and I need to merge them.  Are there any native XML functions in Perl???
   # TODO: catch XML::Simple parse errors!

   # ERROR cases:
   #   Input params may be undefined (handled in XMLin assignment)
   #   XML may be malformed
   #   XML::Simple can throw other errors!
   my ($a, $b) = ($_[0], $_[1]);
   my %ref1 = %{XMLin($_[0]||'<?xml version="1.0" encoding="UTF-8" standalone="yes"?><errors version="1.4"></errors>', ForceArray=>1)};
   my %ref2 = %{XMLin($_[1]||'<?xml version="1.0" encoding="UTF-8" standalone="yes"?><errors version="1.4"></errors>', ForceArray=>1)};

   # merge $ref2 over $ref1
   # TODO: warning - Use of uninitialized value in hash element (remove at some point)
   %{$ref1{error}} = (%{$ref1{error}}, %{$ref2{error}});

   my $xml = XMLout(\%ref1,
                    AttrIndent => 1,
                    KeepRoot => 1,
                    NumericEscape => 2,
                    RootName => 'errors',
                    XMLDecl => '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
                  );

   # For some reason, XML::Simple swallows up my "id" attribute and changes it to "name", lets change it back :-(
   $xml =~ s/ name=/ id=/g;  # Remember the space aheads of the word!

   return($xml);
}

sub _merge_default($$)
{
   return(trim($_[0]||"")."\n".trim($_[1]||""));
}

################################################################################
#
# SUB: trim($string)
#
# Will trim whitespace and newlines from start and end of a string
# PARAM:
# $string   String that requires "trimming"
#
# RETURN:
# $string   Trimmed string
#

sub trim($)
{
   if($_[0])
   {
      $_[0] =~ s/\s*$//g;
      $_[0] =~ s/^\s*//g;
   }

   return($_[0]);
}

################################################################################
#
# SUB: rtrim($string, $regexp, $replacement)
#
# Will trim regexp provided from start and end of a string, and replace any NON-WORD
# '\W' characters with the character passed in as $replacement (optional)
# PARAM:
# $string   String that requires "trimming"
# $regexp   Regexp string of characters to remove.  Will be added regexp as follows:
#           s/[<REGEXP>]*$//g and s/^[<REGEXP>]*//g
# $replacement  Replacement character for non-word characters
#
# RETURN:
# $string   Trimmed string
#

sub rtrim($$;$)
{
   my ($string, $regexp, $replacement) = @_;


   if($string)
   {
      # TODO: Get better baselines from ClearCase and CI!!!
      # Truncate at the first @ character (for dodgy CC baselines)
      $string =~ s/@.*//g;
      $string =~ s/[$regexp]*$//g;
      $string =~ s/^[$regexp]*//g;

      if($replacement)
      {
         $string =~ s/\W/$replacement/g;
      }
   }

   return($string);
}

################################################################################
#
# SUB: in_array($in, $array)
#
# Locate whether a value is contained within the array values
#
# PARAM:
# $in     Search for this value
# @array  ...in this array
#
# RETURN:
# 1 or undefined if no match found
#

sub in_array($@)
{
   return(grep {$_[0] eq $_} @{$_[1]});
}

################################################################################
#
# SUB: GetKwConfigContent($root, $ftype)
#
# Returns a string with the selected Klocwork configuration data
# Assumes global %CONFIG is set
#
# PARAM:
#  $root  Starting location of config files
#  $ftype Name of file type to process, e.g. checker
#

sub GetKwConfigContent($$)
{
   my ($root, $ftype) = @_;
   $ftype = lc $ftype;

   # Validation of allowed file types
   my @allowed = qw(checker compiler linker override legacy kb uconf);
   die "Unknown file type: ".$ftype."\n" if !in_array($ftype, \@allowed);

   ###################################
   # Setup some basic config variables
   ###################################

   # Simple interpretations of the platform etc parameters
   my ($kwprofile, $ndsproject, $ndsprofile, $ndscomponent);
   # To catch execution warnings
   $kwprofile = defined $CONFIG{kwprofile} ? lc $CONFIG{kwprofile} : "";
   $ndsproject = defined $CONFIG{platform} ? lc substr($CONFIG{platform}, 0, 2) : "";
   $ndsprofile = defined $CONFIG{platform} ? lc substr($CONFIG{platform}, 2, 2) : "";
   $ndscomponent = defined $CONFIG{component}?lc $CONFIG{component} : "";

   # List of valid search paths that will be filtered IN from file search
   my %validate = ('/'=>1,
                   '/'.$kwprofile.'/'=>2,
                   '/'.$kwprofile.'/'.$ndsproject.'/'=>3);

   # Holds the correct order of hashes (is there a better way of doing this?)
   my @ftypeorder = qw(system nds profile project component);
   # Container for the actual stored content ahead of collapsing into a single config
   my %ftypes = ('system'=>{}, 'nds'=>{}, 'profile'=>{}, 'project'=>{}, 'component'=>{});

   ###################################
   # The 'meat' of the function now...
   ###################################

   # This function will need to:
   #   Iterate through recursively a folder tree looking for the presence of a set of files with a set extension
   #   Unify them based upon a clear set of rules
   #   Save a single instance back to a temp folder for processing
   #

   # Lexical note: converting a scalar into an array here... (required for extension list)
   my @tmpftype = ($ftype);
   my %cfiles = GetFileList($root, \@tmpftype);

   # Have all the files now, now to sort through them based upon the api document
   # Inputs are:
   #  * KW profile
   #  * Platform
   #  * Component name
   #
   # Files are processed in the following order:
   #   system >> nds >> [KWPROFILE] >> project >> profile >> component
   #

   foreach (@{$cfiles{fnames}})
   {
      my %file = %{$_};
      my $depth = $file{path} =~ tr/\///;

      # Eliminate all files outside of the relevant paths
      if(exists $validate{$file{path}})
      {
         # Get file content and put into the correct "box"
         if (exists $ftypes{$file{name}})
         {
            # Check to see if we overwrite with a lower level default config....
            # TODO: warning - Use of uninitialized value in numeric lt (<)
            if($ftypes{$file{name}}{depth} < $depth)
            {
               # Note that higher order 'default' files replace lower order 'defaults'
               $ftypes{$file{name}}{content} = GetFileContents($cfiles{abspath}."/".$file{full});
               $ftypes{$file{name}}{depth} = $depth;
            }
         }
         else
         {
            # This handles the non-default files.....
            # Eliminate any pretenders...
            # !Profile, !Project and !Component
            if ($file{name} eq $ndsproject || # project
                $file{name} eq $ndsprofile || # profile
                $file{name} eq $ndscomponent) # component
            {
               # Check to see if we overwrite with a lower level default config....
               # TODO: Use of uninitialized value in numeric lt (<)
               if($ftypes{$file{name}}{depth} < $depth)
               {
                  # Note that higher order 'default' files replace lower order 'defaults'
                  $ftypes{$file{name}}{content} = GetFileContents($cfiles{abspath}."/".$file{full});
                  $ftypes{$file{name}}{depth} = $depth;
               }
            }
         }
      }
   }

   # Apply any user driven overrides now...
   foreach my $fitem (@ftypeorder)
   {
      my $ofileid = $ftype.'-'.$fitem;
      
      if (defined $CONFIG{$ofileid})
      {
         print "Performing [".$ftype."-".$fitem."] override with file: ".$CONFIG{$ofileid}."\n";
         $ftypes{$fitem}{content} = GetFileContents($CONFIG{$ofileid});
      }
   }
   # And the private files
   if (defined $CONFIG{$ftype.'-private'})
   {
      # Clear the string array
      $ftypes{private} = undef;
      # Loop through each of the comma delimited file items
      foreach my $fitem (split /,/,$CONFIG{$ftype.'-private'})
      {
         # Override success sequential files
         print "Performing [".$ftype.'-private'."] override with file: ".$CONFIG{$ftype.'-private'}."\n";
         $ftypes{private}{content} = MergeTogether($ftype, $ftypes{private}{content}, GetFileContents($fitem));
      }
   }


   # Create the uber file from this long list now... loop through each file in turn...
   my $result = undef;
   foreach my $fitem (@ftypeorder)
   {
      # Rules state that project, profile and component ~can~ be overridden
      my %overrides = ('project'=>$ndsproject, 'profile'=>$ndsprofile, 'component'=>$ndscomponent);

      # Note this processes the specific override files if available
      # TODO: warning - Use of uninitialized value in hash element (remove at some point)
      $result = MergeTogether($ftype, $result, $ftypes{$overrides{$fitem}}{content} || $ftypes{$fitem}{content});
   }

   # Lastly do the private config files
   if (defined $ftypes{private})
   {
      $result = MergeTogether($ftype, $result, $ftypes{private}{content});
   }

   return($result);
}

################################################################################
#
# SUB: GetComponentFromBuildSpec($buildspec)
#
# Reads buildspec file for nds custom component comment (if present)
#
# PARAM:
#  $buildspec     The buildspec file
#

sub GetComponentFromBuildSpec($)
{
   my ($buildspec) = @_;
}

################################################################################
#
# SUB: GenerateBuildSpec($buildspec, $workfolder, $legacy, $srcroot)
#
# Performs build spec manipulation:
#   Copies them across to specified folder
#   Validates content - does it have correct lines in it?
#   Removes legacy files from legacy list
#   Remaps SRCROOT variable if present
#   Crudely validates if source files can be read
#
# PARAM:
#  $buildspec     The buildspec file
#  $workfolder    The folder where working is to occur
#  $legacy        The absolute path to a legacy file list file
#  $srcroot       The translation path for the srcroot variable if present
#
# RETURN:
#  $filepath      The path of new buildspec
#

sub GenerateBuildSpec($$$$)
{
   my ($buildspec, $workfolder, $legacy, $srcroot) = @_;
   my $opfilename;
   my (@newbs, $newbs);

   # Double check to see if the buildspec can be stat'd before returning
   unless (-e $buildspec)
   {
      print "The buildspec here: ".$buildspec." does not resolve to anything that can be accessed!\n";
      undef $opfilename;
   }
   else
   {
      # Set the output file names
      $opfilename = $workfolder.'/'.fileparse($buildspec).'.proc';
      # Get and copy the original build spec if it exists....
      copy($buildspec, $workfolder.'/'.fileparse($buildspec).'.orig') or print "Invalid buildspec path supplied! ".$buildspec."\n";
      # Copy a few other useful files to this folder (for debugging and to provide a working dir of all artefacts
      copy($legacy, $workfolder.'/'.fileparse($legacy)) or print "Invalid legacy list path supplied! ".$legacy."\n";
      # now remove legacy code
      # This is the regexp to find the matching line:
      # Note the fwd and back slashes for windows/linux compatibility, the belt and braces with file name
      # "compile;[\\/\.\s\w:]*(CMS_SYSTEM_RESOURCE[\\/]RMF[\\/]src[\\/]client);.*(rmf_quota\.o);(rmf_quota\.c);"

      # Acquire the original buildspec file as a starting point (before stripping lines)
      @newbs = split /^/,GetFileContents($workfolder.'/'.fileparse($buildspec).'.orig');
      #foreach my $line (split /^/,GetFileContents($legacy))
      foreach (split /^/,GetFileContents($legacy))
      {
         # Remove leading and trailing whitespace
         my $line = trim($_);
         # Exclude empty lines and comments
         if ($line && $line !~ /#/)
         {
            my ($path, $file, $ext);

            # Match up the path, filename and extension
            if($line =~ /(.*)\/(.*)\.(.*)/)
            {
               $path = quotemeta($1);
               $file = quotemeta($2);
               $ext  = quotemeta($3);
               @newbs = grep(!/\s*compile;$SRCROOTSTR[\/\w]*$path\/?;.*$file\.\w?;$file\.\w?;.*/, @newbs);
            }
            else
            {
               # No files, only folder offered - exclude all subfolders etc
               $path = quotemeta($line);
               @newbs = grep(!/\s*compile;$SRCROOTSTR[\/\w]*$path\/.*;.*/, @newbs);
            }
         }
      }

      # rebuild the array to a string
      $newbs = join('',@newbs);

      # and then remap SRCROOT (if SRCROOT is provided)
      if (defined $srcroot)
      {
         #$srcroot = quotemeta($srcroot);
         $newbs =~ s/$SRCROOTSTR/$srcroot/g;
      }

      # Now write back the build spec
      open BUILDSPEC, '>', $opfilename;
      print BUILDSPEC $newbs;
      close BUILDSPEC;

      # Double check to see if a file can be stat'd before returning
      unless (-d $srcroot)
      {
         print "The path ".$srcroot." does not resolve to anything that can be accessed!\n";
         undef $opfilename;
      }
   }

   # All done!
   return($opfilename);
}

################################################################################
#
# SUB: ShellCmd ($cmd, $args, \$stdout)
#
# Execute a "cmd" with the "args" string, stdout will be captured in the "stdout"
# reference variable and the function returns the cmd return code
#
# PARAM:
# $cmd       The command to execute - function will quote the full path for windows
# $args      The argument string to apply after the command.  Can be an empty string ""
# \$stdout   The STDOUT response string in its entirety.  Can be "undef" if not required
#
# RETURN:
# The return code of the cmd executed
#

sub ShellCmd($$$)
{
   my ($cmd, $args, $stdout) = @_;
   my ($fp);
   
   # Catch undefined use cases
   $args = $args||"";
   $CONFIG{nicecmd} = $CONFIG{nicecmd} || "";

   print "EXEC: ".$CONFIG{nicecmd}." \"".$cmd."\" ".$args."\n" if $CONFIG{verbose};

   # Build command - exe needs to be quoted to handle paths with spaces
   # Pipe stdout to $fp and read
   open($fp, $CONFIG{nicecmd}." \"".$cmd."\" ".$args." |");
   while ( <$fp> )
   {
      if (defined $stdout)
      {
         # TODO: Use of uninitialized concatentaion
         $$stdout = $$stdout.$_;
      }
   }
   close ($fp);

   # $? is the retcode of the call
   return($?);
}

###############################################################################
1;

