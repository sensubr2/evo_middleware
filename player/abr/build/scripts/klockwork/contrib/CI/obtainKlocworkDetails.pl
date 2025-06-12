#!/usr/bin/perl
# Perl script to obtain details for a Server side klocwork project to sync against
# This script speaks to CI to obtain details of the official project name and server on which it resides.

## http://localhost/~ste/jobserver/api/?api=klocwork_server&cmd=obtainReadOnlyServer&p_component=aem&p_platform=fupd-pac0302kw&p_profile=CRITICAL&p_mode=release&p_variant=TIP&format=text

# We need to know:
#   component
#   platform
#   profile  (MISRA, CRITICAL, SECURE)
#   mode     (release, debug, release_dbg)
#   variant  (usually 'TIP' - but could be project specific - e.g. COGECO

# The variant will normally be 'TIP' - but can be overridden on the server side to force a particular stream to sync against a particular project


use strict;
use LWP::Simple;
use Switch;
use FindBin;
use lib "$FindBin::Bin/.";
use PHP::Serialization qw(serialize unserialize);
use Data::Dumper;

# Obtain parameters
my %params = getParameters();


# Query the CI API.  Request the output in a PHP formatted serialised structure
my $server = "ci";
my $query = "http://$server/jobserver/api/?api=klocwork_server&cmd=obtainReadOnlyServer&p_component=$params{component}&p_platform=$params{platform}&p_profile=$params{profile}&p_mode=$params{mode}&p_variant=$params{variant}&format=phpserial";
my $outputPHP = get($query);

# Sanity check what we got from CI
if (!defined($outputPHP))
{
    die ("KLOCWORK ERROR - Unable to communicate with CI\n");
}


# Unserialise the PHP structure to Perl
my $pOutput = unserialize($outputPHP);
my %output = %{$pOutput};

#print (Dumper(\%output));

if ($output{"status"}{"overall"} ne "OK")
{
    print ("ERROR\n\n");
    print (Dumper (\%output));
    exit(1);
}

my $baseUrl = $output{"data"}{"baseUrl"};
my $kwProject = $output{"data"}{"kwProject"};
my $kwoutput = "--component=$params{component} --kwurl=http://$baseUrl --kwprofile=$params{profile} --platform=$params{platform} --kwproject=$kwProject --verbose";
print ("$kwoutput\n");

exit(0);




sub getParameters
{
    my $ptr=0;
    my %ret;
    $ret{"variant"} = "TIP";

    while ($ptr < @ARGV)
    {
        my $param = $ARGV[$ptr];

        switch($param)
        {
            # Component
            case "-c"   {
                $ret{"component"} = $ARGV[++$ptr];
            }

            # Platform
            case "-p"   {
                $ret{"platform"} = $ARGV[++$ptr];
            }

            # Profile  
            case "-o"   {
                $ret{"profile"} = $ARGV[++$ptr];
            }

            # Mode
            case "-m"   {
                $ret{"mode"} = $ARGV[++$ptr];
            }

            # Variant
            case "-v"   {
                $ret{"variant"} = $ARGV[++$ptr];
            }

            else        { print ("Unknown parameter $param\n"); }
        }

        $ptr++;
    }

    if (!defined($ret{"component"}) ||
        !defined($ret{"platform"}) ||
        !defined($ret{"profile"}) ||
        !defined($ret{"mode"}))
    {
        my $usage = "\n\nObtains Klocwork parameters from CI\n\n";
        $usage .= "Usage: obtainKlocworkDetails.pl \n\t-c <component>\n\t-p <platform>\n\t-o <profile>\n\t-m <mode>\n\t-v <variant>  (optional)\n";
        $usage .= "e.g. ./obtainKlocworkDetails.pl -c SIM -p fupd-pac0302 -o MISRA -m release\n\n";
        die ($usage);

    }



    return %ret;
}

