#!/usr/bin/env bash

echo "Provisioning GStreamer 1.0"

# Ubuntu-12.04 setup for gstreamer
add-apt-repository -y ppa:elementary-os/stable
apt-get update -y
apt-get install -y gstreamer1.0* gir1.2-gst-plugins-base-1.0 libgstreamer-plugins-base1.0*

echo "Provisioning GStreamer 1.0 Complete"
