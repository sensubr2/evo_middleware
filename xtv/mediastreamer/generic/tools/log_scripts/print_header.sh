#!/bin/sh


echo
echo Welcome to MS Log Analyzer
echo 
grep "XTVSer: MediaStreamer version:" $1 | sed "s|.*MediaStreamer version: \(.*\)"PROJECT:".*|Media Streamer Version (in log): \1|" | sort -u
echo
echo