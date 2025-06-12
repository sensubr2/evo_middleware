#!/usr/bin/env python
# coding: utf-8

import xml.etree.ElementTree as ET
import copy
import datetime
from urlparse import urljoin
import re

XmlDurationRE = re.compile('P(?:(?P<years>\d+)Y)?(?:(?P<months>\d+)M)?(?:(?P<days>\d+)D)?(?:T(?:(?P<hours>\d+)H)?(?:(?P<minutes>\d+)M)?(?:(?P<seconds>\d+(?:\.\d+)?)S)?)?')
# Helper function. Pass in a PT HoursMinutesSeconds format audio, and return a value in seconds
def parseXmlDurationToSeconds(unhelpfulDuration):
    durationInSeconds = 0
    durationResult=XmlDurationRE.match(unhelpfulDuration)
    if durationResult:
        val = durationResult.group('seconds')
        if val is not None:
            durationInSeconds += float(val)
        val = durationResult.group('minutes')
        if val is not None:
            durationInSeconds += int(val) * 60
        val = durationResult.group('hours')
        if val is not None:
            durationInSeconds += int(val) * 60 * 60
        val = durationResult.group('days')
        if val is not None:
            durationInSeconds += int(val) * 60 * 60 * 24
        val = durationResult.group('months')
        if val is not None:
            durationInSeconds += int(val) * 60 * 60 * 24 * 30 # not quite right?
        val = durationResult.group('years')
        if val is not None:
            durationInSeconds += int(val) * 60 * 60 * 24 * 365
    return durationInSeconds

# Generate a PT HoursMinutesSeconds duration from the amount of seconds passed in
def createXmlDurationFromSeconds(seconds):
    myStr = 'PT'
    hours = int(seconds // 3600)
    minutes = int((seconds % 3600) // 60)
    remainingSeconds = seconds % 60
    myStr += str(hours)
    myStr += 'H'
    myStr += str(minutes)
    myStr += 'M'
    myStr += str(remainingSeconds)
    myStr +='S'
    return myStr
    
class MPD(object):
    ns = {'dash': 'urn:mpeg:dash:schema:mpd:2011'}
    
    def __init__(self, path, initialTime, numberOfSegments = 10):
        self.mpd = ET.parse(path)
        self.initialTime = initialTime
        self.numberOfSegments = numberOfSegments

    # generate a live DASH playlist from a DASH VOD manifest and the time since the start
    def generatePlaylistLiveDash(self, currentTime):
        lookup_table = []
        segDur = 0.0
        totalDuration = 0.0
        #this is a playlist mpd build lookup accordingly
        mpdNode = self.mpd.getroot()
        segOffset = 0.0
        periodNodesCollection = mpdNode.findall('dash:Period', MPD.ns)
        for period in periodNodesCollection:
            # we dont need to check all adaptationSets since we confirmed on our validation stage that they are all equal
            adaptationSet = period.find('dash:AdaptationSet', MPD.ns)
            representation = adaptationSet.find('dash:Representation', MPD.ns)
            # there are no templates, this period is made up of playlists
            segList = representation.find('dash:SegmentList', MPD.ns)
            #check for duration field on segmentList, if not each segmentUrl will have one
            segDur = float(segList.get('duration', 0))
            if segDur != 0:
                #duration can be in any old crazy tick speed...
                timescale = segList.get('timescale', 1)
                segDur /= float(timescale)
            segmentUrls = segList.findall('dash:SegmentURL', MPD.ns)
            for segmentUrl in segmentUrls:
                segOffset += segDur;
                store = [segOffset, segDur, segmentUrl.get('media')]
                lookup_table.append(store)
                totalDuration += segDur

        # map time onto range in playlist
        t = currentTime % totalDuration

        numberOfLoops = currentTime // totalDuration
        periodId = 0
        if numberOfLoops != 0:
            periodId = numberOfLoops * len(periodNodesCollection)
        
         # find starting segment in playlist
        firstSeg = -1
        for i in range(len(lookup_table)):
            if t < lookup_table[i][0]:
                firstSeg = i
                break

        newMpd = mpdNode
        # detect loop point early and re-add first period if required. Deep copy needed as python trys to be helpful with references
        if t + (self.numberOfSegments * segDur) > totalDuration:
            newPeriod = copy.deepcopy(mpdNode.find('dash:Period', MPD.ns))
            newMpd.append(newPeriod)
        liveDuration = segDur * self.numberOfSegments
        allPeriods = newMpd.findall('dash:Period', MPD.ns)
        segmentsAdded = 0
        newTotalDuration=0
        for period in allPeriods:
            timeInPeriod = 0
            counter = segmentsAdded
            periodDuration = period.get('duration')
            duration = parseXmlDurationToSeconds(mpdNode.get('mediaPresentationDuration'))
            if periodDuration != None: # If this is none, then this means that there is only one period, so use the duration of the mpd node
                duration = parseXmlDurationToSeconds(periodDuration)
            if t > duration:
                urlsInPeriod = period.find('dash:AdaptationSet', MPD.ns).find('dash:Representation', MPD.ns).find('dash:SegmentList', MPD.ns).findall('dash:SegmentURL', MPD.ns)
                firstSeg -= len(urlsInPeriod)
                newMpd.remove(period)
                periodId += 1
                t -= duration
                continue
            else:
                #the new mpd should at least start inside this period
                allAdaptationSets = period.findall('dash:AdaptationSet', MPD.ns)
                for set in allAdaptationSets:
                    allReps = set.findall('dash:Representation', MPD.ns)
                    for rep in allReps:
                        counter = 0
                        timeAdded = 0
                        segList = rep.find('dash:SegmentList', MPD.ns)
                        segUrls = segList.findall('dash:SegmentURL', MPD.ns)
                        for segurl in segUrls:
                            if counter < firstSeg + (self.numberOfSegments - segmentsAdded):
                                #if counter >= firstSeg:
                                    # these are the segments that are required
                                timeAdded += lookup_table[counter][1]
                            else :
                                segList.remove(segurl)
                            counter +=1
                    timeInPeriod = timeAdded
                segmentsAdded = counter - firstSeg
                period.set('id', str(int(periodId)))
                periodId += 1
                period.set('start', createXmlDurationFromSeconds(newTotalDuration))
                period.set('duration', createXmlDurationFromSeconds(timeInPeriod))
                newTotalDuration += timeInPeriod
                firstSeg = 0 # we have already started adding, start from the beginning on the next period
        newMpd.set('mediaPresentationDuration', createXmlDurationFromSeconds(newTotalDuration))
        newMpd.set('type', 'dynamic')
        newMpd.set('minimumUpdatePeriod', createXmlDurationFromSeconds(segDur))
        startTime = datetime.datetime.utcfromtimestamp(self.initialTime).isoformat()
        newMpd.set('availabilityStartTime', startTime)
        return ET.tostring(newMpd, encoding="UTF-8")

    # Generate a tempatised live dash playlist from ta templatised VOD dash playlist
    def generateTemplatisedLiveDash(self, currentTime):
        mpdNode = self.mpd.getroot()
        mpdNode.set('type', 'dynamic')
        duration = parseXmlDurationToSeconds(mpdNode.get('mediaPresentationDuration'))
        t = currentTime % duration # find position is asset
        newPeriod = copy.deepcopy(mpdNode.find('dash:Period', MPD.ns))
        mpdNode.append(newPeriod)
        newStartTime = 0
        segmentsAdded = 0
        segmentDuration = 0
        periodId = 0
        periodNodesCollection = mpdNode.findall('dash:Period', MPD.ns)
        numberOfLoops = currentTime // duration
        if numberOfLoops != 0:
            periodId = numberOfLoops * (len(periodNodesCollection)-1) # dont include the one we deep copied for wrap scenario!
        for period in periodNodesCollection:
            perDuration = period.get('duration')
            if perDuration != None: # If this is none, then this means that there is only one period, so use the duration of the mpd node
                duration = parseXmlDurationToSeconds(perDuration)
            if t > duration or segmentsAdded >= self.numberOfSegments:
                #the whole period can be removed
                mpdNode.remove(period)
                periodId += 1
                t -= duration
                continue

            segsAddedForPeriod = 0
            period.set('start', createXmlDurationFromSeconds(newStartTime))
            for adapSet in period.findall('dash:AdaptationSet', MPD.ns):
                segTemplate = adapSet.find('dash:SegmentTemplate', MPD.ns)
                segmentDuration = int(segTemplate.get('duration')) / int(segTemplate.get('timescale', 1))
                adapSegCount = duration / segmentDuration
                startSegment = segTemplate.get('startNumber', 1) # 1 is assumed if none is provided (dash spec)
                segsAddedForPeriod = 0
                endSegment = 0
                if segmentsAdded == 0:

                    reviewBufferStartSegment = int(startSegment) + (t // segmentDuration)
                    endSegment = reviewBufferStartSegment + self.numberOfSegments
                    if endSegment < int(startSegment) + adapSegCount:
                        
                        segsAddedForPeriod = endSegment - reviewBufferStartSegment
                    else:
                        #segsAddedForPeriod = min(adapSegCount - int(reviewBufferStartSegment), self.numberOfSegments)
                        endSegment = int(startSegment) + adapSegCount
                        segsAddedForPeriod = (endSegment - reviewBufferStartSegment) + 1
                else:
                    segsAddedForPeriod = (self.numberOfSegments - segmentsAdded)
                    endSegment = int(startSegment) + segsAddedForPeriod
                newDuration = (endSegment - int(startSegment)) * segmentDuration
            period.set('id', str(periodId))
            periodId += 1
            if segsAddedForPeriod != 0:
                period.set('duration', createXmlDurationFromSeconds(newDuration))
                newStartTime += newDuration
            else:
                period.set('duration', createXmlDurationFromSeconds(duration))
                newStartTime += duration
            segmentsAdded += segsAddedForPeriod
        mpdNode.set('mediaPresentationDuration', createXmlDurationFromSeconds(newStartTime))
        mpdNode.set('minimumUpdatePeriod', createXmlDurationFromSeconds(segmentDuration))
        startTime = datetime.datetime.utcfromtimestamp(self.initialTime).isoformat()
        mpdNode.set('availabilityStartTime', startTime)
        
        return ET.tostring(mpdNode, encoding="UTF-8")

    # Determine if this mpd is templatised
    def isTemplatised(self):
        mpdNode = self.mpd.getroot()
        segTemplate = mpdNode.find('dash:Period', MPD.ns).find('dash:AdaptationSet', MPD.ns).find('dash:SegmentTemplate', MPD.ns)
        isIt = segTemplate != None
        return isIt

    # Determine whether this mpd is in a format supported
    def validateDash(self):
        returnMessage = ""
        mpdNode = self.mpd.getroot()
        #xml nampespace test: must be all lower case <spec enforced>
        namespaceTag = mpdNode.tag
        namespace = namespaceTag[1: namespaceTag.rfind('}')]
        if namespace != 'urn:mpeg:dash:schema:mpd:2011':
            returnMessage += 'Namespace is not correct, should be urn:mpeg:dash:schema:mpd:2011 (all lower case). Actuality: '
            returnMessage += namespace

        #adaptation sets in the same period must have the same number of segments <enforced to maintain my sanity>
        duration = 0
        presDur = mpdNode.get('mediaPresentationDuration')
        buffDepth = mpdNode.get('timeShiftBufferDepth')
        if presDur != None:
            duration = parseXmlDurationToSeconds(presDur)
        elif buffDepth != None:
            duration = parseXmlDurationToSeconds(buffDepth)
        for period in mpdNode.findall('dash:Period', MPD.ns):
            perDuration = period.get('duration')
            if perDuration != None:
                duration = parseXmlDurationToSeconds(perDuration)
            segCount = 0
            for adapSet in period.findall('dash:AdaptationSet', MPD.ns):
                segTemplate = adapSet.find('dash:SegmentTemplate', MPD.ns)
                adapSegCount = 0
                if (segTemplate != None):
                    adapSegCount = duration/ (int(segTemplate.get('duration')) / int(segTemplate.get('timescale', 1)))
                else:
                    rep = adapSet.find('dash:Representation', MPD.ns)
                    segList = rep.find('dash:SegmentList', MPD.ns)
                    segUrls = segList.findall('dash:SegmentURL', MPD.ns)
                    adapSegCount = len(segUrls)
                    #getSegmentCount, set to adapSegCount
                if segCount == 0:
                    segCount = adapSegCount
                elif adapSegCount != segCount:
                    returnMessage += " Adaptation sets in the same period do not have the same segment count. This content is not suitable for fake live"
                    return returnMessage # effectively double break
        return returnMessage
    
    def generateTemplatedUrl(self, manifestUrl, mediaTemplate, representationId, Bandwidth, Time, Number):
        class segUrl(object):
            def __init__(self, url, filename):
                self.url = url
                self.filename = filename
                
        url = None
        filename = None
        media = mediaTemplate
        media = media.replace("$RepresentationID$", representationId)
        media = media.replace("$Bandwidth$", Bandwidth)
        media = media.replace("$Time$", Time)
        media = media.replace("$Number$", Number)
        media = media.replace("$$", "$")
        url = urljoin(manifestUrl, media)
        filename = url.split('/')[-1]
        return segUrl(url, filename)
    
    def publishTime(self):
        mpdNode = self.mpd.getroot()
        publishTime = mpdNode.get('publishTime')
        if publishTime != None:
            return datetime.datetime.strptime(publishTime,'%Y-%m-%dT%H:%M:%SZ')
        else:
            return None
    
    def getSegmentUrls(self, manifestUrl):
        class segDetails(object):
            def __init__(self, name, period, t, d, availStart, availEnd, wallClock):
                self.name = name
                self.period = period
                self.t = t
                self.d = d
                self.availStart = availStart
                self.availEnd = availEnd
                self.wallClock = wallClock
            
            def isAvailable(self, now):
                return (self.availStart <= now) and (now < self.availEnd)
                            
        segments = []
        #Incomplete segment url extractor - only segment template with a timeline and using $Time$ !
        mpdNode = self.mpd.getroot()
        availabilityStartTime = datetime.datetime.strptime(mpdNode.get('availabilityStartTime','1970-01-01T00:00:00'),'%Y-%m-%dT%H:%M:%SZ')
        timeShiftBufferDepth = datetime.timedelta(seconds=1000000000)
        if mpdNode.get('type','static') == 'dynamic':
            timeShiftBufferDepth = datetime.timedelta(seconds=parseXmlDurationToSeconds(mpdNode.get('timeShiftBufferDepth','PT0S')))
        minimumUpdatePeriod = datetime.timedelta(seconds=parseXmlDurationToSeconds(mpdNode.get('minimumUpdatePeriod','PT0S')))
        suggestedPresentationDelay = datetime.timedelta(seconds=parseXmlDurationToSeconds(mpdNode.get('suggestedPresentationDelay','PT0S')))
        segmentTemplate = None
        periodNodesCollection = mpdNode.findall('dash:Period', MPD.ns)
        for period in periodNodesCollection:
            periodId = period.get('id','')
            start = datetime.timedelta(seconds=parseXmlDurationToSeconds(period.get('start', 'PT0S')))
            periodStartTime = availabilityStartTime + start
            periodSegmentBase = period.find('dash:SegmentBase', MPD.ns)
            defaultPto = 0
            if periodSegmentBase != None:
                timescale = int(periodSegmentBase.get('timescale','1'))
                defaultPto = int(periodSegmentBase.get('presentationTimeOffset','0'))/timescale
            periodSegmentTemplate = period.find('dash:SegmentTemplate', MPD.ns)
            adaptationSetCollection = period.findall('dash:AdaptationSet', MPD.ns)
            for adaptationSet in adaptationSetCollection:
                adaptationSetSegmentTemplate = adaptationSet.find('dash:SegmentTemplate', MPD.ns)
                representationCollection = adaptationSet.findall('dash:Representation', MPD.ns)
                for representation in representationCollection:
                    representationSegmentTemplate = representation.find('dash:SegmentTemplate', MPD.ns)
                    if representationSegmentTemplate != None:
                        segmentTemplate = representationSegmentTemplate
                    elif adaptationSetSegmentTemplate != None:
                        segmentTemplate = adaptationSetSegmentTemplate
                    else:
                        segmentTemplate = periodSegmentTemplate
                    
                    if segmentTemplate != None:
                        media = segmentTemplate.get('media')
                        timeline = segmentTemplate.find('dash:SegmentTimeline', MPD.ns)
                        timescale = int(segmentTemplate.get('timescale','1'))
                        pto = int(segmentTemplate.get('presentationTimeOffset',str(defaultPto * timescale)))
                        if timeline != None:
                            t_str = ''
                            for s in timeline.findall('dash:S', MPD.ns):
                                r = int(s.get('r','0'))
                                if r < 0: # repeat until end of period
                                    raise "negative repeat Not implemented"
                                t_str = s.get('t', t_str)
                                t = int(t_str)
                                d = int(s.get('d'))
                                for i in range(0, r+1):
                                    wallClock = periodStartTime + datetime.timedelta(seconds=(t - pto)/timescale) + suggestedPresentationDelay
                                    avStart = periodStartTime + datetime.timedelta(seconds=(t - pto + d)/timescale)
                                    avEnd = periodStartTime + datetime.timedelta(seconds=(t - pto + 2*d)/timescale) + timeShiftBufferDepth
                                    entry = segDetails(self.generateTemplatedUrl(manifestUrl, media, representation.get('id'), representation.get('bandwidth'), t_str, "0"), periodId, t, d, avStart, avEnd, wallClock)
                                    segments.append(entry)
                                    t += d
                                    t_str = str(t)
        return segments