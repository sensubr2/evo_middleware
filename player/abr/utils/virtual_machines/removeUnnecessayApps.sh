#!/bin/bash

# Uninstalls applications we know are not needed for test VM

apt-get remove -y ubuntuone-* libreoffice-* thunderbird-* transmission-*
apt-get upgrade -y