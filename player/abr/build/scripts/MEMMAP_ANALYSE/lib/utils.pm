use strict;
use Getopt::Long qw(GetOptions);
use lib::constants;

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

sub IdentifyCompilerFromMap($)
{
   my ($fname) = @_;
   my $compiler = COMPILER_UNDEFINED;
   my $lineno = 0;
   my $fh;
   
   # Need to perform a crude grep to identify the file type, it's in the first few lines of the file
   open $fh, '<', $fname;
   
   while ((my $line = <$fh>) && ($compiler == COMPILER_UNDEFINED) && ($lineno <=5)) 
   {
      $lineno = $.;
      
      if($lineno == 1)
      {
         if($line =~ m/MAP OUTPUT FILE/)
         {
            $compiler = COMPILER_ST20;
         }
         elsif($line =~ m/Archive member included/)
         {
            $compiler = COMPILER_GCC;
         }
      }
      elsif($lineno == 2)
      {
         if($line =~ m/Host OS:\wGHS_WIN32/)
         {
            $compiler = COMPILER_GREENHILLS;
         }
      }
      elsif($lineno == 5)
      {
         if($line =~ m/Section Cross References/)
         {
            $compiler = COMPILER_ARM;
         }
      }
   }
   
   close $fh;
   
   print "Compiler found [".$compiler."] => ".(COMPHANDLER)[$compiler]."\n";
   
   return($compiler);
}

1;