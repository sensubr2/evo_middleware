CMAF PRIVILEGE SERVICE
======================


                             |  |
                             |  |
         +---------+         |  |        +---------+
         |         |         |  |        |         |
         | CMAF    |         |  +------->| priv_svc|
         |         +-------->|DBUS       |         |
         |         |         |  |        |         |
         +---------+         |  |        +---------+
                             |  |
                             |  |
                             |  |
                             |  |

CMAF would make use of systemd (systemctl) to start / stop services.
This requires the process to be run as root / sudo user. To address security
concerns, it's recomended to use privilege saperation mechanism, where in a
new lightweight service (cmaf_priv_svc) runs as a sudo user. CMAF would make
use of this service to start / stop apps.

PREREQUISITE
============
suid    : File permission bit in to allow process to change UID dynamically.
          All commands to be run as sudo should have suid bit set.
sudo    : sudo command allows users to run programs with the security privileges
          of another user, by default the superuser (root), efective uid = 0.
          http://man7.org/linux/man-pages/man2/seteuid.2.html
sudoers : a configuration file present at /etc/suoders
          have a list of sudo users and connd list allowed to be executed with
          sudo permissions.

Security
========
DBus end point / interface "com.cisco.privSvc"

DBus policy changes
1. Allow only cmaf user to seend to "com.cisco.privSvc"
2. Allow only NDS_U1 to receive on "com.cisco.privSvc"

https://bgl-apl-grt6.cisco.com:8081/#/c/54987/5/AstroIVP/aophysb2_IVP/dbus-1/session-local.conf

/etc/sudoers file will have only systemctl and ln commands allowed to be executed as
sudo user.

cmaf_priv_svc, will he allowed a max of 15sec to execute per command
