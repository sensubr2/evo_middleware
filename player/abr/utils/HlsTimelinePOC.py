#!/usr/bin/env python
# coding: utf-8
from optparse import OptionParser
import re

class Accuracy:
    Unknown = 1
    Estimate = 2
    Proscribed = 3
    Perfect = 4

class ValueWithAccuracy:
    def __init__(self, value = None, accuracy = Accuracy.Unknown):
        self.value = value
        self.accuracy = accuracy

    def refine(self, value, accuracy):
        if accuracy >= self.accuracy :
            self.value = value
            self.accuracy = accuracy

    def __repr__(self):
        if self.value == None:
            return "ValueWithAccuracy()"
        return "ValueWithAccuracy({0}, {1})".format(self.value, self.accuracy)

    def __str__(self):
        if self.value == None:
            return "None"
        return "({0}, {1})".format(self.value, 
           {Accuracy.Unknown:'Unknown', Accuracy.Estimate:'Estimate', Accuracy.Proscribed:'Proscribed', Accuracy.Perfect:'Perfect'}[self.accuracy])

class MediaSegment:
    def __init__(self, seqNum):
        self.seqNum = seqNum
        self.pts = ValueWithAccuracy()
        self.duration = ValueWithAccuracy()

    def setPts(self, value, accuracy):
        self.pts.refine(value, accuracy)

    def setDuration(self, value, accuracy):
        self.duration.refine(value, accuracy)

    def __str__(self):
        return "[Pts:{0} Duration:{1}]".format(self.pts, self.duration)

class Timeline:
    def __init__(self):
        self.timeline = {}

    def addSegment(self, seqNum, duration = None):
        if seqNum not in self.timeline:
            self.timeline[seqNum] = MediaSegment(seqNum)
        if duration != None:
            self.timeline[seqNum].setDuration(duration, Accuracy.Proscribed)

    def removeSegment(self, seqNum):
        if seqNum in self.timeline:
            del self.timeline[seqNum]

    def setPts(self, seqNum, value, accuracy):
        self.timeline[seqNum].setPts(value, accuracy)
        if self.timeline[seqNum].duration.accuracy != Accuracy.Unknown:
            next = seqNum + 1
            duration = self.timeline[seqNum].duration.value
            pts = value
            while next in self.timeline:
                self.timeline[next].setPts(pts + duration, Accuracy.Estimate)
                duration = self.timeline[next].duration.value
                pts = self.timeline[next].pts.value
                if self.timeline[next].duration.accuracy == Accuracy.Unknown:
                    break
                if self.timeline[next].pts.accuracy > Accuracy.Estimate:
                    break
                next += 1
            prev = seqNum - 1
            pts = value
            while prev in self.timeline:
                if self.timeline[prev].pts.accuracy > Accuracy.Estimate:
                    break
                if self.timeline[prev].duration.accuracy == Accuracy.Unknown:
                    break
                duration = self.timeline[prev].duration.value
                self.timeline[prev].setPts(pts - duration, Accuracy.Estimate)
                pts = self.timeline[prev].pts.value
                prev -= 1

    def setDuration(self, seqNum, value, accuracy):
        self.timeline[seqNum].setDuration(value, accuracy)

    def __str__(self):
        output = "{"
        for k,v in sorted(self.timeline.iteritems()):
            output += " {0}:{1}".format(k, v)
        output += "}"
        return output

def makeLabel(type, name):
    return "{0}/{1}".format(type, name)

class TimelineGroup:
    def __init__(self):
        self.timelines = {}

    def addStream(self, type, name):
        key = makeLabel(type, name)
        if key not in self.timelines:
            self.timelines[key] = Timeline()

    def removeStream(self, type, name):
        key = makeLabel(type, name)
        if key in self.timelines:
            del self.timelines[key]

    def addSegment(self, type, name, seqNum, duration = None):
        key = makeLabel(type, name)
        self.timelines[key].addSegment(seqNum, duration)

    def removeSegment(self, type, name, seqNum):
        key = makeLabel(type, name)
        self.timelines[key].removeSegment(seqNum)

    def setPts(self, type, name, seqNum, value, accuracy):
        key = makeLabel(type, name)
        self.timelines[key].setPts(seqNum, value, accuracy)

    def setDuration(self, type, name, seqNum, value, accuracy):
        key = makeLabel(type, name)
        self.timelines[key].setDuration(seqNum, value, accuracy)
    
    def ingestPlaylist(self, type, name, playlist):
        for k,v in playlist.iteritems():
            self.addSegment(type, name, k, v)

    def __str__(self):
        output = "TimelineGroup: "
        for k,v in sorted(self.timelines.iteritems()):
            output += "\n  [{0}] = {1}".format(k, v)
        return output



class TimelineController(TimelineGroup):
    def __init__(self):
        self.activeVid = None
        self.activeAud = None

    def makeActive(self, type, name):
        if type == 'Vid':
            self.activeVid = makeLabel(type, name)
        else:
            self.activeAud = makeLabel(type, name)

    def getNextDownload(self):
        pass

    def findMatchingAudio(self, type1, name1, seg1, type2, name2):
        key1 = makeLabel(type1, name1)
        key2 = makeLabel(type2, name2)
        # match on PTS values if known on both sides
        # match on duration from start if VOD
        # if total duration is similar, and sequence id range is similar, match sequence ids
        # else match on duration from start with offset for different download times
        return (False, -1)

    def __str__(self):
        output = "TimelineController: \n"
        output += "  activeVid = {0}\n".format(self.activeVid)
        output += "  activeAud = {0}\n".format(self.activeAud)
        output += "  {0}".format(self.timelines)
        return output

def timelineSim():
    tc = TimelineController()
    tc.addStream('Vid', '1000')
    tc.addStream('Vid', '2000')
    tc.addStream('Aud', 'eng')
    tc.ingestPlaylist('Vid', '1000', { 15: 10.01, 16: 10.01, 17: 10.01, 18: 10.01 })
    #tc.ingestPlaylist('Vid', '2000', { 15: 10.01, 16: 10.01, 17: 10.01, 18: 10.01 })
    tc.ingestPlaylist('Aud', 'eng', { 16: 10.0053, 17: 10.0237, 18: 10.0053, 19: 10.0053 })
    tc.makeActive('Vid', '1000')

    print tc

    vidSegDownload = 16
    tc.setPts('Vid', '1000', vidSegDownload, 67.0125, Accuracy.Perfect)

    match, segId = tc.findMatchingAudio('Vid', '1000', vidSegDownload, 'Aud', 'eng')
    print "Matching audio for video {0} : {1} {2}".format(vidSegDownload, match, segId)

    print tc

if __name__ == "__main__":
    timelineSim()
