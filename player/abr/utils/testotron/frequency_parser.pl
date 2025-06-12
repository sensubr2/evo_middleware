#!/usr/bin/perl
$|++;

## frequency_parser.py is a lot more efficient than this script

my @usage = (
"frequency_parser.py is a lot more efficient than this script"
"This script will show the frequency of failing component tests\n",
"First run the soak_test.sh script on a box continuously over night or for several days\n",
"the soak test will continue to 1000 tests if not interrupted (might take a week!)\n",
"\n",
"then run this script with all the resulting output files as follows from the build server directory:\n",
"NOTE: it runs a lot quicker on a build server ...\n",
"\n",
"Usage:\n",
"perl frequency_parser.pl -basename <name> -last_num <number> [-testsuite_filter <filter_text>] [-testcase_filter <filter_text>] > out.txt\n",
"\n",
"basename - The base file name of the xml test files: this will be xml_log if the soak_test.sh script was run\n",
"last_num - The last number of the set of files to parse\n",
"testsuite_filter - optional filter term on testsuites to parse: uses regular expressions\n",
"testcase_filter - optional filter term on testcases to parse: uses regular expressions\n",
"\n",
"example filter expressions:\n",
"\n",
"-testsuite_filter ComponentTestsMSSSContent/ComponentTestsMSSSContent = show all results in the ComponentTestsMSSSContent test suite only\n",
"\n",
"-testsuite_filter ComponentTestsMSSSContent/ComponentTestsMSSSContent\n",
"-testcase_filter StartStreamABitAndStop = show all results in the StartStreamABitAndStop /1 and /0 test cases only\n",
"\n",
"see http://perldoc.perl.org/perlrequick.html for more information\n",
"\n");

# use module
use XML::Simple;
use Class::Struct;
use Error;
use Getopt::Long;

my %args;

GetOptions(\%args,
           "basename=s",
           "last_num=s",
           "testsuite_filter=s",
           "testcase_filter=s",
) or die "\nInvalid arguments!\n\n @usage";

die "\nMissing -basename!\n\n @usage" unless $args{basename};
die "\nMissing -last_num!\n\n @usage" unless $args{last_num};

# my ($basename) = @ARGV;

my ($basename) = $args{basename};
my ($last_num) = $args{last_num};
my ($testsuite_filter)   = $args{testsuite_filter};
my ($testcase_filter)   = $args{testcase_filter};

# create object
$xml = new XML::Simple;

# access XML data
my $tests = XMLin($basename.'0', KeyAttr => {}, ForceArray=>['testcase']);

my @crashed_array = ('Missing (crashed) test results:');
my %crashes;

foreach my $testsuite (@{$tests->{testsuite}}) {

   # only do this loop if it matches the testsuite filter expression
   if ($testsuite->{name} =~ /$testsuite_filter/) {

      # print out some header text for this test suite
      $testsuite_name = sprintf("%146s", $testsuite->{name});
      print "\n$testsuite_name ***\n";

      foreach my $testcase (@{$testsuite->{testcase}}) {
         my @failure_array = ('failures');
         $testcase{failure_log} = { @failure_array };
      
         # now check all other test xml files for failures of this specific test case
         
         # only do this loop if it matches the testcase filter expression
	 if ($testcase->{name} =~ /$testcase_filter/) {

            my $fails = 0;
            for ($count = 0; $count<=$last_num; $count++) {
               $postfix = sprintf("%d", $count);
               
               my $thisTest;
               
               eval {
                  # parse each output log for instances of this test case failing
                  $thisTest = XMLin($basename.$postfix, KeyAttr => {}, ForceArray=>['testcase']);
               };
               
               # add a crash marker if the file didn't exist - because the test crashed before it could complete
               if (($@) && (!(exists $crashes{$count}))) {
                  my $marker = sprintf("%d", $count);
                  push (@crashed_array, $marker);
                  $crashes{$count} = 1;
               } else {
                  foreach my $this_testsuite (@{$thisTest->{testsuite}}) {
                     if ($this_testsuite->{name} eq $testsuite->{name}) {
                        foreach my $this_testcase (@{$this_testsuite->{testcase}}) {
                           if ($this_testcase->{name} eq $testcase->{name}) {
                              if (exists $this_testcase->{failure}) {
                                 ## add a failure marker to the original xml test log ready for printing out at the end
                                 my $marker = sprintf("%d", $count);
                                 push (@{$testcase->{failure_log}}, $marker);
                                 $fails++;
                              } 
                           }
                        }
                     }
                  }
               };
            }
            
            # add the total number of fails to this log marker
            my $marker = sprintf(" %3d / %3d *** ", $fails, $count);
            unshift (@{$testcase->{failure_log}}, $marker);
            
            # now print out the test results for this testcase
            $testcase_name = sprintf("%150s", $testcase->{name});
            print "$testcase_name @{$testcase->{failure_log}}\n";
         } else {
            # now print out a SKIPPED message for this testcase
            $testcase_name = sprintf("%150s", $testcase->{name});
            print "$testcase_name *** SKIPPED\n";
         }
      }
   } else {
      # print out a SKIPPED header text for this test suite
      $testsuite_name = sprintf("%146s", $testsuite->{name});
      print "\n$testsuite_name *** SKIPPED\n";
   }
}

# now print out any missing files (test crashes)
print "\n @crashed_array\n\n";
