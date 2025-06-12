#!/bin/bash

APT_SOURCE=/etc/apt/sources.list

# Check if we have already updated the source list
# The perl change is idempotent but apt-mark crashes if we have already marked the packages (on Ubuntu Precise only)
CISCO_SOURCE=$( grep 'cisco.com' $APT_SOURCE | wc -l )
if [ "$CISCO_SOURCE" == "0" ]; then
  # Configures Ubuntu APT to use internal Cisco mirror (faster)
  perl -pi.bak -e 's|http://(security\|.*\.archive)\.ubuntu\.com|http://rdg-linux.cisco.com|g' $APT_SOURCE

  # refresh package list
  apt-get update -y
  echo "Updated $APT_SOURCE to point to cisco.com servers"

  # Update everything (except the kernel to prevent VirtualBox Guest Additions problems)
  apt-mark hold linux-firmware
  apt-mark hold linux-generic-*
else
  echo "Skipping $APT_SOURCE update, already lists cisco.com servers ($CISCO_SOURCE entries)"
fi

# removeUnnecessaryApps.sh will upgrade installed components after deleting some we don't need
#echo "Updating..."
#apt-get upgrade -y
