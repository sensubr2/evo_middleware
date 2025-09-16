Thanks for using BusXpert!

***
BusXpert requires Sun's Java6 runtime.
For RedHat/RPM, download and install it from http://java.sun.com. For Ubuntu, use "sudo apt-get install sun-java6-bin" and then run "sudo update-alternatives --config java" to choose the Sun version.
***

***
This step is optional if you only need a trace viewer, but required if you want to use a real device across the network.
BusXpert uses UDP port 57344 to talk to BusXpert and BusMod devices--make sure that port is open in your firewall--click "System->Administration->Firewall" and then click the "Other Ports" section. Click "Add" and select 57344 UDP and click "Apply" in the toolbar.
***

INSTALL:
Use a package manager to install the deb package (double-click the deb file and package manager will open). Or use "sudo rpm -ivh busxpert-xxx.rpm".
The shortcut is at "Applications->Programming->BusXpert".

If you use a different Linux distro (not rpm or deb), unzip busxpert-xxx.tar.gz and run busxpert from there (in usr/bin).

Sample files and Help can be found at /usr/share/doc/busxpert.

Right now, BusXpert supports 32-bit Ubuntu 9.10, RedHat/CentOS 5.4, and Fedora Core 12 (maybe others--try it). More to come...(contact support@serialtek.com)

PCIe is not supported in Linux (yet)...

Enjoy!

*****************************
***  TROUBLE INSTALLING?  ***
*****************************
Try installing from a local, non-read-only location (i.e. not a CD-ROM or network share).

BusXpert requires Sun's Java6 Runtime Environment.

*****************************
If all else fails, contact SerialTek at "support@serialtek.com"
