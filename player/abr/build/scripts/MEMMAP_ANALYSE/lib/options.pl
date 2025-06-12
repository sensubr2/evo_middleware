# TODO: Put this into an object with a few get methods....
# Perl snippet that creates the CLI options list for GetOptions::Long
our %OPTIONS;

# Setout the CLI options
%OPTIONS = ('mapfile' => ':s',
            'config' => ':s',
            'verbose' => undef,
            'workdir' => ':s',
            'help' => undef,
            'unmapped' => undef,
            'output' => ':s',
            'xmloutput'=>':s',
            'csvoutput'=>':s');
            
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
               
1;