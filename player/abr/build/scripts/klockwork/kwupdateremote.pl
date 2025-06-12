#!/usr/bin/perl -w
use strict;
use Getopt::Long;
use File::Copy;
use Data::Dumper;

# Iterates through a directory to get the folder lists
sub GetDirList($)
{
   my @folders;
   my $path = $_[0];

   opendir(DIR, $path) or die "cant find $path: $!";
   while (defined(my $file = readdir(DIR))) 
   {
   	next if $file =~ /^\.\.?$/;
   	if (-d "$path$file")
   	{
   		push @folders,"$path$file";
   	}
   }
   closedir(DIR);

   return(@folders);
}

sub GetFileContents($)
{
   my $str;

   if(-e $_[0])
   {
      open (MYFILE, $_[0]);
      my $le = $/;
      undef $/;
      $str = <MYFILE>;
      $/ = $le;
      close (MYFILE);
   }
   else
   {
      print "File not found: ".$_[0]."\n";
   }

   return($str)
}


#### MAIN EXECUTION ####

# Add the servers here as per the hash list
my @UPDATE_LIST = (
# Netapp snap mirror for CF (ukstore1) and ST (ukstore4) - RW to ukstore1
# Note has to be file level copy with no permissions ownership and group changes
{
   server   => "ukstore1.uk.nds.com", # uk filestore net mount
   copypath     => "/vol/shared_nfs/klocwork",
   runpath     => "/srv/klocwork/",
   strategy => ["user", "script", "data"],
   type => "FILE",
   options => "--omit-dir-times"
},
{
   server   => "innpfiler02.in.nds.com", # india filestore net mount
   copypath     => "/vol/klocwork/application",
   runpath     => "/srv/klocwork/",
   strategy => ["user", "script", "data"],
   type => "FILE",
   options => "--omit-dir-times"
},
{
   server   => "ukklocwork1.uk.nds.com", # our favourite server
   copypath     => "/srv/klocwork",
   runpath     => "/srv/klocwork/",
   strategy => ["user", "server", "script", "data"],
   type => "SSH"
},
{
   server   => "incmtools.in.nds.com", #old Evo server about to be decomissioned
   copypath     => "/srv/klocwork",
   runpath     => "/srv/klocwork/",
   strategy => ["user", "server", "script", "data"],
   type => "SSH"
},
{
   server   => "inklocwork.in.nds.com", #Evo server
   copypath     => "/srv/klocwork",
   runpath     => "/srv/klocwork/",
   strategy => ["user", "server", "script", "data", "templates"],
   type => "SSH"
},
{
   server   => "ice.uk.nds.com", #occasional test machine
   copypath     => "/srv/klocwork",
   runpath     => "/srv/klocwork/",
   strategy => ["user", "server", "script", "data", "templates"],
   type => "SSH"
},
{
   server   => "jennifer.il.nds.com", # Israel net mounted
   copypath     => "/users/softlib/LINUX/3rdparty/kw",
   runpath     => "/users/softlib/LINUX/3rdparty/kw/",
   strategy => ["user", "script"],
   type => "SSH"
},
{
   server   => "nuxccbld.fr.nds.com", #klocwork v9.6 machine
   copypath     => "/local2/klocwork",
   runpath     => "/local2/klocwork/",
   strategy => ["user", "script"],
   type => "SSH"
},
{
   server   => "nuxatlas2.fr.nds.com",  #klocwork v9.2 machine
   copypath     => "/local2/klocwork",
   runpath     => "/local2/klocwork/",
   strategy => ["user", "script"],
   type => "SSH"
},
{
   server   => "10.210.12.32", #korea server
   copypath     => "/srv/klocwork",
   runpath     => "/srv/klocwork/",
   strategy => ["user", "server", "script", "data"],
   type => "SSH"
},
{
   server   => "ilklocwork01.il.nds.com", #Isreal server 01
   copypath     => "/srv/klocwork",
   runpath     => "/srv/klocwork/",
   strategy => ["user", "server", "script", "data", "templates"],
   type => "SSH"
},
{
   server   => "ilklocwork02.il.nds.com", #Isreal server 02
   copypath     => "/srv/klocwork",
   runpath     => "/srv/klocwork/",
   strategy => ["user", "server", "script", "data", "templates"],
   type => "SSH"
},
{
   server   => "ilklocwork03.il.nds.com", #Isreal server 03
   copypath     => "/srv/klocwork",
   runpath     => "/srv/klocwork/",
   strategy => ["user", "server", "script", "data", "templates"],
   type => "SSH"
},
{
   server   => "ilklocwork04.il.nds.com", #Isreal server 04
   copypath     => "/srv/klocwork",
   runpath     => "/srv/klocwork/",
   strategy => ["user", "server", "script", "data", "templates"],
   type => "SSH"
},
{
   server   => "ilklocwork05.il.nds.com", #Isreal server 05
   copypath     => "/srv/klocwork",
   runpath     => "/srv/klocwork/",
   strategy => ["user", "server", "script", "data", "templates"],
   type => "SSH"
},
{
   server   => "cruisec-klocwork2.uk.nds.com", #cruisec-klocwork2 uk server
   copypath     => "/srv/klocwork",
   runpath     => "/srv/klocwork/",
   strategy => ["user", "server", "script", "data", "templates"],
   type => "SSH"
},
{
   server   => "cruisec-klocwork3.uk.nds.com", #cruisec-klocwork3 uk server
   copypath     => "/srv/klocwork",
   runpath     => "/srv/klocwork/",
   strategy => ["user", "server", "script", "data", "templates"],
   type => "SSH"
},
{
   server   => "cruisec-klocwork4.uk.nds.com", #cruisec-klocwork4 uk server
   copypath     => "/srv/klocwork",
   runpath     => "/srv/klocwork/",
   strategy => ["user", "server", "script", "data", "templates"],
   type => "SSH"
},
{
   server   => "cruisec-klocwork5.uk.nds.com", #cruisec-klocwork5 uk server
   copypath     => "/srv/klocwork",
   runpath     => "/srv/klocwork/",
   strategy => ["user", "server", "script", "data", "templates"],
   type => "SSH"
},
{
   server   => "cruisec-klocwork6.uk.nds.com", #cruisec-klocwork6 uk server
   copypath     => "/srv/klocwork",
   runpath     => "/srv/klocwork/",
   strategy => ["user", "server", "script", "data", "templates"],
   type => "SSH"
});


my %KLOCWORK = (
   login => "klocwork",
   configpath => "/config/ix86-pc-linux",
   configname => "/config_3rdparty.ini",
   rootpath => "/data/srv/klocwork/",
   server => {
      symlink => "server",
      subfolder => "kwserver"},
   user => {
      symlink => "user",
      subfolder => "kwuser"},
   script => {
      symlink => "script",
      subfolder => "kwscript"},
   data => {
      symlink => "data",
      subfolder => "kwdata"}, 
	templates => {
      symlink => "templateslnk",
      subfolder => "templates"}
);


# Grab the strategy from the command line or drop dead..
my ($strategy, $site);

GetOptions('update=s' => \$strategy, 'site:s' => \$site);

if (!defined $strategy)
{
   print "Please supply a correct update strategy!\n";
   print "--update [server|user|script|data|templates] [--site server_name]\n";
   exit();
}

print "Running update strategy: $strategy\n";
print "To server: $site\n" if defined $site;

# Now loop through the UPDATE_LIST and rsync the relevant servers - easy :-)
foreach (@UPDATE_LIST)
{
   my %server = %{$_};
   my $localapp = $KLOCWORK{rootpath}.$KLOCWORK{$strategy}{subfolder};
   my $localsym = $KLOCWORK{rootpath}.$KLOCWORK{$strategy}{symlink};
   my $configfile = $localapp.$KLOCWORK{configname};
   my $cmd = "";

   if ((grep /$strategy/, @{$server{strategy}}) && (!defined $site || ($site eq $server{server})))
   {
      print "Starting RSYNC job to ".$KLOCWORK{login}."@".$server{server}.":".$server{copypath}."\n";

      # All the folders etc and build path tree - trailing slash to not create root folder
      # switch on 'type'
      if($server{type} eq "FILE")
      {
         # Copy the files first...
         $cmd = "rsync -azrhv ".($server{options}||"")." ".$localapp." /net/".$server{server}.$server{copypath};
         print "FILE based RSYNC [".$cmd."]\n";
         if(system($cmd))
         {
            print "FAILED: rsync of exe file failed\n";
         }

         # and then the approriate GA symlink
         $cmd = "rsync -azhv ".($server{options}||"")." ".$localsym." /net/".$server{server}.$server{copypath};
         if(system($cmd))
         {
            print "FAILED: rsync of link file failed\n";
         }
      }
      elsif($server{type} eq "SSH")
      {
         # First the files....
         $cmd = "rsync -azrhv ".($server{options}||"")." ".$localapp." ".$KLOCWORK{login}."\@".$server{server}.":".$server{copypath};
         print "RSH based RSYNC [".$cmd."]\n";
         if(system($cmd))
         {
            print "FAILED: rsync of exe file failed\n";
         }

         # and then the approriate GA symlink
         $cmd = "rsync -azh ".($server{options}||"")." ".$localsym." ".$KLOCWORK{login}."\@".$server{server}.":".$server{copypath};
         if(system($cmd))
         {
            print "FAILED: rsync of link file failed\n";
         }
      }

      if (($strategy eq 'server') || ($strategy eq 'user'))
      {
	      # Build the config file ahead of copying it to the
	      # Need to:
	      #   Catalogue the available folders in the user|server folder
	      #   Copy the file <PATH>/config/ix86-pc-linux/config-3rdparty.ini
	      #   Remap the paths to the rsync to server (as per their config settings)
	      #   SCP the file across
	      #   Delete the temporary file
	      #   Repeat per installation

	      # Get folder list and then loop through it
	      foreach my $folder (GetDirList($localapp."/"))
	      {
	         my $srcfile = $folder.$KLOCWORK{configpath}.$KLOCWORK{configname};

	         # Read it and then modify it
	         my $configstr = GetFileContents($srcfile);
	         $configstr =~ s/$KLOCWORK{rootpath}/$server{runpath}/g;

	         open(CONFIG, ">".$configfile);
	         print CONFIG $configstr;
	         close(CONFIG);

	         # Copy the file
	         if($server{type} eq "FILE")
	         {
	            my @folders = split(/\//,$folder);
	            my $remotepath = "/net/".$server{server}.$server{copypath}."/".$KLOCWORK{$strategy}{subfolder}."/".$folders[$#folders].$KLOCWORK{configpath}.$KLOCWORK{configname};
	            copy($configfile, $remotepath);
	            print "COPIED updated config file from [$configfile] to sync'd server [$remotepath]\n";
	         }
	         elsif($server{type} eq "SSH")
	         {
	            my @folders = split(/\//,$folder);
	            $cmd = "scp ".$configfile." ".$KLOCWORK{login}."\@".$server{server}.":".$server{runpath}.$KLOCWORK{$strategy}{subfolder}."/".$folders[$#folders].$KLOCWORK{configpath}.$KLOCWORK{configname};
	            system($cmd);
	            print "SCP'd updated config file from [".$configfile."] to sync'd server [".$KLOCWORK{login}."@".$server{server}."]\n";
	         }

	         # Now delete it
	         unlink($configfile);
	      }
      }
   }
}

