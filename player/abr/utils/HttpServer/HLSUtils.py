#!/usr/bin/env python
# coding: utf-8

import m3u8
import datetime

from twisted.python import log
import logging

class hls(object):

    def __init__(self, path, initialTime, numberOfSegments = 10, licenseDeliveryRate = 0, includePtsAndLicenseQuery = False):
        self.playlist = m3u8.load(path)    
        self.is_variant = self.playlist.is_variant
        self.initialTime = initialTime
        self.numberOfSegments = numberOfSegments
        self.licenseDeliveryRate = licenseDeliveryRate
        self.includePtsAndLicenseQuery = includePtsAndLicenseQuery
        self.addTimestampToSegmentName = False
    
    def createPlaylistHeader(self, mediaSequence):
        result = "#EXTM3U\n"
        result += "#EXT-X-TARGETDURATION:{0}\n".format((int)(self.playlist.target_duration))
        if self.playlist.version <> None:
            result += "#EXT-X-VERSION:{0}\n".format((int)(self.playlist.version))
        result += "#EXT-X-MEDIA-SEQUENCE:{0}\n".format((int)(mediaSequence))
        return result
    
    def getKeyTag(self, key, previousKey):
        keyTag = None
        nextKey = previousKey
        if key is not None:
            insertKey = False
            if previousKey is not None:
                if (key.method != previousKey.method) or (key.uri != previousKey.uri) or (key.iv != previousKey.iv):
                    # change in key
                    insertKey = True
            else:
                # switch from no key to having a key
                insertKey = True
            if insertKey:
                if key.iv is not None:
                    keyTag = '#EXT-X-KEY:METHOD={0},URI="{1}",IV={2}'.format(key.method, key.uri, key.iv)
                else:
                    keyTag = '#EXT-X-KEY:METHOD={0},URI="{1}"'.format(key.method, key.uri)
            nextKey = key
        else:
            if previousKey is not None:
                nextKey = None
                keyTag = '#EXT-X-KEY:METHOD=NONE'
            else:
                # repeated segments with no key
                pass
        return (keyTag, nextKey)
    
    # generate a growing VOD HLS playlist from an HLS VOD media playlist and the current time;
    def generateEventHls(self, currentTime, request):
        # find total duration and build lookup table for time to segment
        total_duration = 0.0
        lookup_table = []
        for seg in self.playlist.segments:
            total_duration += seg.duration
            local_duration = total_duration
            key = None
            if hasattr(seg, 'key'):
                key = seg.key
            store = [local_duration, seg.duration, seg.uri, seg.byterange, key]
            lookup_table += [store]

        firstSeg = 0;
        lastSeg = -1
        for i in range(len(lookup_table)):
            if currentTime < lookup_table[i][0]:
                lastSeg = i
                break

        # check for completion of playlist
        playlistType = "EVENT"
        if lastSeg < 0:
            lastSeg = len(lookup_table) - 1
            playlistType = "VOD"

        # generate a growing VOD playlist
        result = self.createPlaylistHeader(firstSeg)
        # this is an Event (growing VOD) playlist
        result += "#EXT-X-PLAYLIST-TYPE:{0}\n".format(str(playlistType))

        segments_needed = True
        pts = 0

        currentSeg = firstSeg;
        lastKey = None
        while segments_needed:
            # insert key tags if they have changed
            keyTag, lastKey = self.getKeyTag(lookup_table[firstSeg][4], lastKey)
            if keyTag:
                result += '{0}\n'.format(keyTag)
            # Different versions of the M3U8 have integer or floating-point durations
            if self.playlist.version > 2:
                result += "#EXTINF:{0}, seq {1}\n".format(lookup_table[currentSeg][1], currentSeg)
            else:
                result += "#EXTINF:{0}, seq {1}\n".format((int)(lookup_table[currentSeg][1]), currentSeg)
            # Pass-through byte-range information
            if lookup_table[currentSeg][3] != None:
                result += "#EXT-X-BYTERANGE:{0}\n".format(lookup_table[currentSeg][3])
            # Write URL of segment, adding query string so that segment delivery function can provide extra HTTP headers
            if (currentSeg) % self.licenseDeliveryRate == 0:
                result += "{0}?pts={1}&license={2}\n".format(lookup_table[currentSeg][2], (int)(90000 * pts),
                                                             "TestLicense" + str(currentSeg))
            else:
                result += "{0}?pts={1}\n".format(lookup_table[currentSeg][2], (int)(90000 * pts))

            pts += lookup_table[currentSeg][1]

            currentSeg += 1

            if currentSeg >= lastSeg:
                segments_needed = False

        if lastSeg == len(lookup_table) - 1:
            result += "# EXT-X-ENDLIST"

        request.responseHeaders.addRawHeader("Content-Type", "application/vnd.apple.mpegurl")
        return result
        
    # generate a sliding window HLS playlist from a HLS VOD media playlist and the current time;
    def generateLiveHls(self, currentTime, request):
        # find total duration and build lookup table for time to segment
        total_duration = 0.0
        lookup_table = []
        for seg in self.playlist.segments:
            total_duration += seg.duration
            local_duration = total_duration
            key = None
            if hasattr(seg, 'key'):
                key = seg.key
            store = [local_duration, seg.duration, seg.uri, seg.byterange, key]
            lookup_table += [store]

        # map time onto range in playlist
        t = currentTime % total_duration
        seq = ((int)(currentTime / total_duration)) * len(lookup_table)

        # find starting segment in playlist
        firstSeg = -1
        for i in range(len(lookup_table)):
            if t < lookup_table[i][0]:
                firstSeg = i
                break

        if firstSeg < 0:
            log.msg("[%s] time %f (%f) firstSeg %d" % (self.path, t, currentTime, firstSeg), logLevel=logging.CRITICAL)
            raise Exception('Invalid seq num', firstSeg)

        # generate sliding window playlist
        result = self.createPlaylistHeader(seq + firstSeg)
        
        timeToFirstSegmentSinceStart = total_duration * (seq / len(lookup_table)) + lookup_table[firstSeg][0] - lookup_table[firstSeg][1]
        result += "# start time: {0}\n".format(datetime.datetime.utcfromtimestamp(self.initialTime).isoformat())
        result += "# time until first segment: {0}\n".format(timeToFirstSegmentSinceStart)
        result += "#EXT-X-PROGRAM-DATE-TIME:{0}Z\n".format(datetime.datetime.utcfromtimestamp(self.initialTime + timeToFirstSegmentSinceStart).isoformat())
      
        #log.msg("[%s] time %f (%f) seq %d firstSeg %d" % (self.path, t, currentTime, seq + firstSeg, firstSeg))
        segments_needed = self.numberOfSegments
        loopCount = seq // len(lookup_table)
        pts = loopCount * total_duration
        if firstSeg > 0:
            pts += lookup_table[firstSeg-1][0]
        
        segmentTimestamp = self.initialTime + timeToFirstSegmentSinceStart
        discontinuityFlag = False
        lastKey = None
        while segments_needed > 0:
            # insert key tags if they have changed
            keyTag, lastKey = self.getKeyTag(lookup_table[firstSeg][4], lastKey)
            if keyTag:
                result += '{0}\n'.format(keyTag)
            
            # Mark discontinuity from previous segment - wrap point
            if discontinuityFlag:
                result += "#EXT-X-DISCONTINUITY\n"
                discontinuityFlag = False
             
            # Different versions of the M3U8 have integer or floating-point durations
            if self.playlist.version > 2:
                result += "#EXTINF:{0}, seq {1}\n".format(lookup_table[firstSeg][1], seq + firstSeg)
            else:
                result += "#EXTINF:{0}, seq {1}\n".format((int)(lookup_table[firstSeg][1]), seq + firstSeg)
                
            # Pass-through byte-range information
            if lookup_table[firstSeg][3] != None:
                result += "#EXT-X-BYTERANGE:{0}\n".format(lookup_table[firstSeg][3])
            
            urlBase = ""
            urlExtra = ""
            urlExt = ""
            fileExt = lookup_table[firstSeg][2].rfind('.')
            if fileExt == -1:
                urlBase = lookup_table[firstSeg][2]
            else:
                urlBase = lookup_table[firstSeg][2][0:fileExt]
                urlExt = lookup_table[firstSeg][2][fileExt:]
                
            if self.addTimestampToSegmentName:
                urlExtra = "-{0}".format(datetime.datetime.utcfromtimestamp(segmentTimestamp).strftime("%Y%m%dT%H%M%S"))
                segmentTimestamp += lookup_table[firstSeg][1]
                
            if self.includePtsAndLicenseQuery:
                # Write URL of segment, adding query string so that segment delivery function can provide extra HTTP headers
                if (seq + firstSeg) % self.licenseDeliveryRate == 0:
                    result += "{0}{1}{2}?pts={3}&license={4}\n".format(urlBase, urlExtra, urlExt, (int)(90000 * pts), "TestLicense" + str(seq + firstSeg))
                else:
                    result += "{0}{1}{2}?pts={3}\n".format(urlBase, urlExtra, urlExt, (int)(90000 * pts))
            else:
                # Write URL of segment
                result += "{0}{1}{2}\n".format(urlBase, urlExtra, urlExt)
                
            pts += lookup_table[firstSeg][1]
            firstSeg += 1
            if firstSeg >= len(lookup_table):
                discontinuityFlag = True
                firstSeg = 0
                seq += len(lookup_table)
            segments_needed -= 1
            
        request.responseHeaders.addRawHeader("Content-Type", "application/vnd.apple.mpegurl")
        request.responseHeaders.addRawHeader("Cache-Control", "max-age={0}".format((int)(1 + self.playlist.target_duration / 2)))
        
        return result