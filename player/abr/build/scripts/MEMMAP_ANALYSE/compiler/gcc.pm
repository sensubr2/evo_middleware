package Compiler;

use Data::Dumper;
use POSIX qw(strftime);
use XML::Simple;

use constant {
   STATE_INIT => 0,
   STATE_START => 1,
   STATE_END => 2
};

use constant {
   LINE_DONE => 0,
   LINE_SINGLE => 1,
   LINE_DOUBLE => 2,
   LINE_IGNORE => 3
};

use constant {
   STR_IGNOREITEM => "_IGNORE_",
   STR_UNMAPPEDITEM => "UNKNOWN"
};




#constructor
sub new 
{
    my ($class) = shift;
    my ($fname) = @_;
    my $self = {_config => undef};
    bless $self, $class;
    return $self;
}

# COMMON
sub setMapFileName($)
{
    my ($self) = shift;
    $self->{_MapFileName} = $_[0];
}
# COMMON
sub getMapFileName()
{
    my ($self) = shift;
    return($self->{_MapFileName});
}
# COMMON
sub setConfigFileName($)
{
    my ($self) = shift;
    $self->{_ConfigFileName} = $_[0];
    # Do some processing of the file to make it useful to me!
    $self->{_config} = XMLin($self->{_ConfigFileName}, ForceArray=>1);
}

# COMMON
sub getConfigData()
{
    my ($self) = shift;
    return($self->{_config});
}


# COMMON
sub getConfigFileName()
{
    my ($self) = shift;
    return($self->{_ConfigFileName});
}

# COMMON
sub getResultSet()
{
    my ($self) = shift;
    return($self->{result});
}
# COMMON
sub getCompilerName
{
    my ($self) = shift;
    return("gcc");
}
# COMMON
sub getMemoryDetails()
{
   my ($self) = shift;
   my $state = STATE_INIT;
   my $line = undef;
   my $lastline = ""; 
   
   $self->{result} = undef;
   
   # Iterate line by line through the map file
   # Find a START anchor
   # Process each line UNTIL....
   # An END anchor is reached
   # Need to perform a crude grep to identify the file type, it's in the first few lines of the file
   open my $fh, '<', $self->{_MapFileName};

   foreach $line (<$fh>)
   {
      chomp($line);
      
      # Find a start marker
      if($state == STATE_INIT)
      {
         if($self->isStartMarker($line))
         {
            $state = STATE_START;   
         }
      }
      else
      {
         # Check I do not have an end marker
         if($self->isEndMarker($line))
         {
            $state = STATE_END;
            last;
         }
         else
         {
            if($self->getDataLine($lastline.$line) == LINE_DOUBLE)
            {
               # Need to handle continuation lines, so set last line to something
               $lastline = $line;
            }
            else
            {
               # Clear the continuation line as it is not needed
               $lastline = "";
            }
         }
      }
   }
   
   close $fh;  
   
   return($self->{result});
}
# NOT COMMON
sub isStartMarker($)
{
   my ($self) = shift;
   return($_[0] =~ m/Linker script and memory map/);
}
# NOT COMMON
sub isEndMarker($)
{
   my ($self) = shift;
   # Does nothing as the EOF is the END marker
   return(0);
}
# NOT COMMON
sub getDataLine($$)
{
   my ($self) = shift;
   my ($line) = @_;
   my $rtn = LINE_IGNORE;
   
   # Try a double line match
   if($line =~ m/^\s([\w\.]+)\s+([0-9a-fxA-FX]+)\s+([0-9a-fxA-FX]+)\s+(\S+)$/m)
   {
      # Assign the values to variables for ease of debugging etc
      my $section = $1;
      my $size = hex($3);
      my $fullpath = $4;
      # Need to get the library name from the full path
      $fullpath =~ m/.*\/([^\(\s]+)/;
      my $library = $1;
      $self->{result}->{$library}->{fullpath} = $fullpath;
      
      if(!defined $self->{result}->{$library}->{memvar}->{$section})
      {
         $self->{result}->{$library}->{memvar}->{$section} = 0;
      }
      
      $self->{result}->{$library}->{memvar}->{$section} += $size;
      
      $rtn = LINE_DONE;   
   }
   elsif($line =~ m/^\s([\w\.]+)$/m)
   {
      $rtn = LINE_DOUBLE; 
   }
   
   return($rtn);
}

# COMMON
sub toXMLFile($$)
{
   my ($self) = shift;
   my ($fname, $unmapped) = @_;
   my $component = "GENERAL";
   my $SegmentMap = "";
   my %watchsegment;
   my $towatchsegment = 0;
   my %watchlibrary;
   my $towatchlibrary = 0;
   my $str = "";
   my %xmlstore;
   
   # Do some preprocessing
   my $cfg = $self->getConfigData();
   if(defined $cfg)
   {
      # Flag up any sections that need special processing
      foreach my $segmentmap (@{$cfg->{SegmentMap}})
      {
         foreach my $segment (@{$segmentmap->{Segment}})
         {
            push(@{$watchsegment{$segment->{content}}}, $segment->{Type});
            $towatchsegment = 1;
         }
      }
      
      # Flag up any libraries that need special processing
      foreach my $component (@{$cfg->{Component}})
      {
         foreach my $library (@{$component->{Object}})
         {
            push(@{$watchlibrary{$library->{Name}}}, $component->{Name});
            $towatchlibrary = 1;   
         }
      }
   }
   
   open my $fh, "+>", $fname;
   
   # Write the header
   print $fh "<?xml version=\"1.0\" encoding=\"ISO-8859-1\"?>\n";
   print $fh "<MemoryAnalysis Date=\"".strftime("%Y-%m-%d %H:%M:%S", gmtime)."\">\n";
   
   foreach my $library (keys %{$self->{result}})
   {
      $str  = "\t\t<Object Name=\"".$library."\">\n";
      $str .= "\t\t\t<PathFilter>".$self->{result}->{$library}->{'fullpath'}."</PathFilter>\n";
      
      foreach my $segment (keys %{$self->{result}->{$library}->{'memvar'}})
      {
         # Config file processing if present
         if($towatchsegment)
         {
            my $isamatch = 0;
            
            # Add regexp stuff (only supports * and remaps them to ".*")
            # Escape original dots
            # Map "*" to ".*"
            # Iterate through the keys to find a match
            # Going to do this crudely to prevent to much code change at this stage
            # keys($watchsegment), segment s/\./\\\\./g and s/\*/\.\*/ 
            foreach my $tomatch ( keys %watchsegment )
            {
               my $unmodsegment = $tomatch;
               
               # Escape existing '.'
               $tomatch =~ s/\./\\./g;
               # Modify wildcard 
               $tomatch =~ s/\*/\.\*/g;   
               
               # Does it match the incoming segment
               if($segment =~ m/^$tomatch$/)
               {
                  foreach my $type (@{$watchsegment{$unmodsegment}}) 
                  {
                     if($type ne STR_IGNOREITEM)
                     {
                        # Handle SegmentMap mappings
                        $str .= "\t\t\t<MemVar SegmentName=\"".$segment."\" Type=\"".$type."\" Value=\"".$self->{result}->{$library}->{'memvar'}->{$segment}."\"/>\n";
                     }
                  }

                  $isamatch = 1;
               }
            }
            
            # Hmm, didn't find a match 
            if(!$isamatch && defined $unmapped)
            {
               # Handle undefined sections
               $str .= "\t\t\t<MemVar SegmentName=\"".$segment."\" Type=\"".STR_UNMAPPEDITEM."\" Value=\"".$self->{result}->{$library}->{'memvar'}->{$segment}."\"/>\n";
            }
         }  
         else
         {
            $str .= "\t\t\t<MemVar SegmentName=\"".$segment."\" Type=\"".$segment."\" Value=\"".$self->{result}->{$library}->{'memvar'}->{$segment}."\"/>\n";
         }
      }
      
      $str .= "\t\t</Object>\n";
      
      # Now decide where and how store this
      if($towatchlibrary)
      {
         # Need to stash this optionally against a "component"
         if((defined $watchlibrary{$library}) && (@{$watchlibrary{$library}} > 0))
         {
            foreach my $component (@{$watchlibrary{$library}})
            {
               if($component ne STR_IGNOREITEM)
               {
                  push(@{$xmlstore{$component}}, $str);
               }
            }
         }
         else
         {
            if(defined $unmapped)
            {
               # Catch UNDEFINED libraries
               push(@{$xmlstore{(STR_UNMAPPEDITEM)}}, $str);
            }
         }
      }
      else
      {
         push(@{$xmlstore{$component}}, $str);
      }
   }
   
   # Now output the content of $xmlstore
   foreach my $componentitem (keys %xmlstore)
   {
      print $fh "\t<Component Name=\"".$componentitem."\">\n";   
      
      foreach my $libraryitem (@{$xmlstore{$componentitem}})
      {
         print $fh $libraryitem;
      }
      print $fh "\t</Component>\n";
   }
   
   
   # Now create the SegmentMap section (TODO)
   print $fh "\n\t<SegmentMap></SegmentMap>\n";
   
   # Write the footer
   print $fh "\n</MemoryAnalysis>\n";
   
   close $fh;
}

# COMMON
sub toCSVFile($$)
{
   my ($self) = shift;
   my ($fname, $unmapped) = @_;
   my $component = "GENERAL";
   my %watchsegment;
   my $towatchsegment = 0;
   my %watchlibrary;
   my $towatchlibrary = 0;
   my @lines = ();
   my %csvstore;
   
   
   # Do some preprocessing
   my $cfg = $self->getConfigData();
   if(defined $cfg)
   {
      # Flag up any sections that need special processing
      foreach my $segmentmap (@{$cfg->{SegmentMap}})
      {
         foreach my $segment (@{$segmentmap->{Segment}})
         {
            push(@{$watchsegment{$segment->{content}}}, $segment->{Type});
            $towatchsegment = 1;
         }
      }
      
      # Flag up any libraries that need special processing
      foreach my $component (@{$cfg->{Component}})
      {
         foreach my $library (@{$component->{Object}})
         {
            push(@{$watchlibrary{$library->{Name}}}, $component->{Name});
            $towatchlibrary = 1;   
         }
      }
   }
  
   open my $fh, "+>", $fname;
   
   # Write the header
   print $fh "Component,Object,Section,Type,Size\n";
   
   foreach my $library (keys %{$self->{result}})
   {
      @lines = ();
      
      foreach my $segment (keys %{$self->{result}->{$library}->{'memvar'}})
      {
         # Config file processing if present
         if($towatchsegment)
         {
            my $isamatch = 0;
            
            # Add regexp stuff (only supports * and remaps them to ".*")
            # Escape original dots
            # Map "*" to ".*"
            # Iterate through the keys to find a match
            # Going to do this crudely to prevent to much code change at this stage
            # keys($watchsegment), segment s/\./\\\\./g and s/\*/\.\*/ 
            foreach my $tomatch ( keys %watchsegment )
            {
               my $unmodsegment = $tomatch;
               
               # Escape existing '.'
               $tomatch =~ s/\./\\./g;
               # Modify wildcard 
               $tomatch =~ s/\*/\.\*/g;   
               
               # Does it match the incoming segment
               if($segment =~ m/^$tomatch$/)
               {
                  foreach my $type (@{$watchsegment{$unmodsegment}}) 
                  {
                     if($type ne STR_IGNOREITEM)
                     {
                        # Handle SegmentMap mappings
                        push(@lines, $library.",".$segment.",".$type.",".$self->{result}->{$library}->{'memvar'}->{$segment}."\n");
                     }
                  }

                  $isamatch = 1;
               }
            }
            
            # Hmm, didn't find a match 
            if(!$isamatch  && defined $unmapped)
            {
               # Handle undefined sections
               push(@lines, $library.",".$segment.",".STR_UNMAPPEDITEM.",".$self->{result}->{$library}->{'memvar'}->{$segment}."\n");
            }
         }  
         else
         {
            push(@lines, $library.",".$segment.",".$segment.",".$self->{result}->{$library}->{'memvar'}->{$segment}."\n");
         }
      }
      
      # Now decide where and how store this
      if($towatchlibrary)
      {
         # Need to stash this optionally against a "component"
         if((defined $watchlibrary{$library}) && (@{$watchlibrary{$library}} > 0))
         {
            foreach my $component (@{$watchlibrary{$library}})
            {
               if($component ne STR_IGNOREITEM)
               {
                  push(@{$csvstore{$component}}, @lines);
               }
            }
         }
         else
         {
            if(defined $unmapped)
            {
               # Catch UNDEFINED libraries
               push(@{$csvstore{(STR_UNMAPPEDITEM)}}, @lines);
            }
         }
      }
      else
      {
         push(@{$csvstore{$component}}, @lines);
      }
   }
   
   # Now output the content of $xmlstore
   foreach my $componentitem (keys %csvstore)
   {
      foreach my $libraryitem (@{$csvstore{$componentitem}})
      {
         print $fh $componentitem.",".$libraryitem;   
      }
   }
   
   # Write the footer
   print $fh "\n\nSessionDate: ".strftime("%Y-%m-%d %H:%M:%S", gmtime)."\n\n";
   
   close $fh;
}

# COMMON
sub toString($)
{
   
}

1;