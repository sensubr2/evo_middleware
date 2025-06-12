
# TODO: Put this into an object with a few get methods....
# Perl snippet that creates the CLI options list for GetOptions::Long
our %OPTIONS;

# Setout the CLI options
%OPTIONS = ('kwconfig' => ':s',
            'kwprofile' => ':s',
            'platform' => ':s',
            'component' => ':s',
            'kwf' => ':s',
            'verbose' => undef,
            'usage' => undef,
            'nnice' => undef,
            'output' => ':s',
            'kwdtagent' => undef,
            'kwbuildspec' => ':s',
            'clean' => undef,
            'buildroot' => ':s',
            'srcroot' => ':s',
            'kwproject' => ':s',
            'kwurl' => ':s',
            'kwbuild' => ':s',
            'kwexepath' => ':s',
            'dryrun' => undef,
            'kwdatapath' => ':s',
            # DEPRECATED options...
            'kwpath' => ':s',  # => kwexepath
            'root' => ':s',  # => srcroot
            );
               
foreach (qw(checker compiler linker override legacy uconf kb))
{
   $OPTIONS{$_.'-system'} = ':s';
   $OPTIONS{$_.'-nds'} = ':s';
   $OPTIONS{$_.'-project'} = ':s';
   $OPTIONS{$_.'-profile'} = ':s';
   $OPTIONS{$_.'-component'} = ':s';
   $OPTIONS{$_.'-private'} = ':s';
}  

1;