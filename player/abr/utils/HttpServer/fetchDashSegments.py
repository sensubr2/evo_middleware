#!/usr/bin/env python
# coding: utf-8
import argparse
import logging
import sys
import time
import urllib
import datetime

import DASHUtils

def fetchMpdAndSegments(url, allSegments, timeNow, timePublish):
    print("Fetching MPD from {}".format(url))
    mpdName = "manifest_{0}.mpd".format(time.time())
    urllib.urlretrieve(url, mpdName)
    mpd = DASHUtils.MPD(mpdName, 0)
    now = None
    if timePublish:
        now = mpd.publishTime()
    if timeNow is not None:
        now = datetime.datetime.strptime(timeNow, '%Y-%m-%dT%H:%M:%S')
    if now is None:
        now = datetime.datetime.now()
    segments = mpd.getSegmentUrls(url)
    print("Got {} segments from mpd".format(len(segments)))
    print("Using {} as current time in availability calculations".format(now))
    if not allSegments:
        segments = segments[:1]
    for seg in segments:
        if seg.isAvailable(now):
            print("Fetching {} and saving as {}".format(seg.name.url, seg.name.filename))
            sys.stdout.flush()
            urllib.urlretrieve(seg.name.url, seg.name.filename)
        else:
            print("Not fetching {} as unavailable".format(seg.name.url))
            sys.stdout.flush()

def fetchMpdAndList(url, allSegments, timeNow, timePublish):
    print("Fetching MPD from {}".format(url))
    mpdName = "manifest_{0}.mpd".format(time.time())
    urllib.urlretrieve(url, mpdName)
    mpd = DASHUtils.MPD(mpdName, 0)
    now = None
    if timePublish:
        now = mpd.publishTime()
    if timeNow is not None:
        now = datetime.datetime.strptime(timeNow, '%Y-%m-%dT%H:%M:%S')
    if now is None:
        now = datetime.datetime.now()
    segments = mpd.getSegmentUrls(url)
    print("Got {} segments from mpd".format(len(segments)))
    print("Using {} as current time in availability calculations".format(now))
    if not allSegments:
        segments = segments[:1]
    print("Url, Period, WallClock, AvailStart, AvailEnd, IsAvailable")
    for seg in segments:
        print("{}, {}, {}, {}, {}, {}".format(seg.name.url, seg.period, seg.wallClock, seg.availStart, seg.availEnd, seg.isAvailable(now)))

if __name__ == '__main__':
    import traceback
    exit_code = None
    parser = argparse.ArgumentParser(description='Utility for extracting information and/or downloading segments from live MPD')
    parser.add_argument("-a", "--all", default=False, action='store_true', help="Download all segments from all bitrates")
    parser.add_argument("-r", "--repeat", default=False, action='store_true', help="Redownload after period elapses")
    parser.add_argument("-l", "--list", default=False, action='store_true', help="Just list segments and availability details")
    parser.add_argument("-t", "--timeNow", default=None, help="Timestamp to use instead of current time for availability calculations")
    parser.add_argument("--timePublish", default=False, action='store_true', help="Use publishTime for availability calculations")
    parser.add_argument("--period", default=60, type=int, help="Rate to refetch MPD")
    parser.add_argument("url", help="Specify target MPD")
    args = parser.parse_args()
    
    if len(args.url) > 0:
        try:
            while(True):
                if args.list:
                    fetchMpdAndList(args.url, args.all, args.timeNow, args.timePublish)
                else:
                    fetchMpdAndSegments(args.url, args.all, args.timeNow, args.timePublish)
                sys.stdout.flush()
                if not args.repeat:
                   break
                time.sleep(args.period)
        except KeyboardInterrupt:
            pass
        except Exception as e:
            traceback.print_exc(file=sys.stdout)
            exit_code = 2
    else:
        exit_code = 1
        parser.print_help()

    if exit_code is not None:
        sys.exit(exit_code)
    else:
        sys.exit(0)
