#!/usr/bin/env python
# coding: utf-8
from optparse import OptionParser
try:
    from configparser import ConfigParser
except ImportError:
    #python 2 uses different name and function for same feature, try that.
    from ConfigParser import SafeConfigParser as ConfigParser
import re
import os
import logging
import datetime
import glob
import traceback
import isodate

def creation_date(filename):
    t = os.path.getctime(filename)
    return datetime.datetime.fromtimestamp(t)

def modification_date(filename):
    t = os.path.getmtime(filename)
    return datetime.datetime.fromtimestamp(t)

class TimestampReader(object):
    noValidPattern = 0
    useMsPattern = 1
    useDatePattern = 2
    useSecPattern = 3

    def __init__(self, config, logType, startTime, applyStartTime):
        self.logger = logging.getLogger('TimestampReader')
        self.patternType = self.noValidPattern
        self.startTime = startTime
        print(f"startTime = {startTime}")
        self.lastTime = startTime
        self.foundTimestamp = False
        self.applyStartTime = applyStartTime
        msPattern = config.get(logType, 'TimestampMs')
        if len(msPattern) > 0:
            self.patternType = self.useMsPattern
            self.logger.info('Using TimestampMs pattern: %s', msPattern)
            self.pattern = re.compile(msPattern)
            if 'ms' not in self.pattern.groupindex:
                raise Exception('TimestampMs pattern must contain a group named ms - eg (?P<ms>\d+)')
            self.testerProgramStart = re.compile('Tester - Program start at (\d+-\d+-\d+ \d+:\d+:\d+)')
        else:
            datePattern = config.get(logType, 'TimestampDate')
            dateFormat = config.get(logType, 'TimestampDateFormat')
            if len(datePattern) > 0 and len(dateFormat) > 0:
                self.patternType = self.useDatePattern
                self.logger.info('Using TimestampDate pattern: %s With format: %s', datePattern, dateFormat)
                self.pattern = re.compile(datePattern)
                self.dateFormat = dateFormat
                if 'date' not in self.pattern.groupindex:
                    raise Exception('TimestampDate pattern must contain a group named date - eg (?P<date>.+)')
            else:
                secPattern = config.get(logType, 'TimestampSec')
                if len(secPattern) > 0:
                    self.patternType = self.useSecPattern
                    self.logger.info('Using TimestampSec pattern: %s', secPattern)
                    self.pattern = re.compile(secPattern)
                    if 'sec' not in self.pattern.groupindex:
                        raise Exception('TimestampSec pattern must contain a group named sec - eg (?P<sec>\d+)')
                else:
                    raise Exception('No valid timestamp pattern, tried TimestampMs and TimestampDate and TimestampSec')

    def hasMsPattern(self):
        return self.patternType == self.useMsPattern
        
    def getTimestamp(self, line):
        ts = self.lastTime
        if self.patternType != self.noValidPattern:
            t = self.pattern.search(line)
            if t:
                self.foundTimestamp = True
                if self.patternType == self.useMsPattern:
                    timestampMs = float(t.group('ms'))
                    ts = self.startTime + datetime.timedelta(milliseconds=timestampMs)
                elif self.patternType == self.useDatePattern:
                    timestampDate = t.group('date')
                    newTs = datetime.datetime.strptime(timestampDate, self.dateFormat)
                    if newTs.year != datetime.MINYEAR:
                        ts = newTs
                elif self.patternType == self.useSecPattern:
                    timestampSec = float(t.group('sec'))
                    if self.applyStartTime:
                        ts = self.startTime + datetime.timedelta(seconds=timestampSec)
                    else:
                        ts = datetime.datetime.utcfromtimestamp(timestampSec)
        self.lastTime = ts
        return ts
    
    def doTesterLogAlignment(self, line):
        foundTarget = False
        if self.patternType == self.useMsPattern:
            d = self.testerProgramStart.search(line)
            if d:
                timestampDate = d.group(1)
                oldStartTime = self.startTime
                newStartTime = datetime.datetime.strptime(timestampDate, '%d-%m-%Y %H:%M:%S')
                self.logger.info("Could adjust start time from %s to %s", oldStartTime, newStartTime)
                self.logger.info("Enable adjustment with --startTime=%s", newStartTime.strftime("%Y%m%dT%H%M"))
                foundTarget = True
        return foundTarget

class SessionFilter(object):
    def __init__(self, config, logType, filterTarget):
        self.logger = logging.getLogger('SessionFilter')
        self.filterEnabled = False
        pattern = config.get(logType, 'SessionHandle')
        if len(pattern) > 0:
            self.logger.info('Using SessionHandle pattern: %s', pattern)
            self.pattern = re.compile(pattern)
            if 'session' not in self.pattern.groupindex:
                raise Exception('SessionHandle pattern must contain a group named session - eg (?P<session>.*?)')
            if filterTarget != None and len(filterTarget) > 0:
                self.logger.info('Using Session target: %s', filterTarget)
                self.filterTarget = filterTarget
                self.filterEnabled = True
    
    def useLine(self, line):
        if self.filterEnabled:
            match = self.pattern.search(line)
            if match:
                session = match.group('session')
                return (self.filterTarget == session)
            return False
        else:
            return True
        
class Download(object):
    def __init__(self, downloadId, downloadType, content, startTime):
        self.downloadId = downloadId
        self.downloadType = downloadType
        self.content = content
        self.startDownload = startTime
        self.endDownload = None
        self.endPreprocess = None
        self.style = ''
        self.subgroup = ''
        self.handle = ''

    def setHandle(self, handle, style, subgroup):
        self.handle = handle
        self.style = style
        self.subgroup = subgroup

    def generateTextPreprocess(self, overrideStyle = None):
        text = "  {"
        text += " group: '{0}', id: {1}".format(self.downloadType, self.downloadId*2+1)
        text += ", start: '{0}', end: '{1}', type: 'range'".format(self.endDownload.isoformat(), self.endPreprocess.isoformat())
        td = (self.endPreprocess - self.endDownload)
        text += ", title: '{0} (preprocess delay {1})'".format(self.content, td.total_seconds())
        if overrideStyle != None:
            text += ", className: '{0}'".format(overrideStyle)
        else:
            if self.style != '':
                text += ", className: '{0}', style: 'opacity: 0.3'".format(self.style)
        if self.subgroup != '':
            text += ", subgroup: '{0}'".format(self.subgroup)
        text += '},\n'
        return text

    def generateTextDownload(self, overrideStyle = None):
        if self.startDownload == self.endDownload:
            self.endDownload = None
            self.content += ' (instant)'
        text = "  {"
        text += " group: '{0}', id: {1}".format(self.downloadType, self.downloadId*2)
        text += ", start: '{0}'".format(self.startDownload.isoformat())
        if self.endDownload != None:
            text += ", end: '{0}', type: 'range'".format(self.endDownload.isoformat())
        text += ", title: '{0}'".format(self.content)
        if overrideStyle != None:
            text += ", className: '{0}'".format(overrideStyle)
        else:
            if self.style != '':
                text += ", className: '{0}'".format(self.style)
        if self.subgroup != '':
            text += ", subgroup: '{0}'".format(self.subgroup)
        text += '},\n'
        return text

    def generateText(self, overrideStyle = None):
        text = self.generateTextDownload(overrideStyle)
        if (self.endPreprocess != None) and (self.endDownload != None):
            text = text + self.generateTextPreprocess(overrideStyle)
        return text

class PlaylistDownloads(object):
    def __init__(self, config, logType, tsReader):
        self.logger = logging.getLogger('PlaylistDownloads')
        self.tsReader = tsReader
        self.downloadId = 1
        self.textList = []
        self.textList.append('''// Vis dataset for event timeplot
  var eventDataSet = new vis.DataSet([
''')
        self.cssClassList = ['sub', 'audio', 'video']
        self.cssClassError = 'eventerror'

        self.handleCssClasses = dict()
        self.nameList = ['.C', '.B', '.A']
        self.handleNames = dict()
        self.playlistHandles = dict()
        self.segmentHandles = dict()
        self.currentPlaylistDownload = None
        self.currentSegmentDownload = None
        self.StartPlaylistDownload = re.compile(config.get(logType, "StartPlaylistDownload"))
        if len(self.StartPlaylistDownload.pattern) > 0:
            if 'playlist' not in self.StartPlaylistDownload.groupindex:
                raise Exception('StartPlaylistDownload pattern must contain a group named playlist - eg (?P<playlist>\d+)')
        self.CompletedPlaylistDownload = re.compile(config.get(logType, "CompletedPlaylistDownload"))
        if len(self.CompletedPlaylistDownload.pattern) > 0:
            if 'result' not in self.CompletedPlaylistDownload.groupindex:
                raise Exception('CompletedPlaylistDownload pattern must contain a group named result - eg (?P<result>Failed|Compplete)')
        self.StartSegmentDownload = re.compile(config.get(logType, "StartSegmentDownload"))
        if len(self.StartSegmentDownload.pattern) > 0:
            if 'segment' not in self.StartSegmentDownload.groupindex:
                raise Exception('StartSegmentDownload pattern must contain a group named segment - eg (?P<segment>\d+)')
            if 'byterange' not in self.StartSegmentDownload.groupindex:
                self.logger.info('StartSegmentDownload pattern should contain a group named byterange - eg (?P<byterange>\d+) otherwise byte-range requests are incomprehensible')
        self.CompletedSegmentDownload = re.compile(config.get(logType, "CompletedSegmentDownload"))
        if len(self.CompletedSegmentDownload.pattern) > 0:
            # special case, supporting 2 different ways of ending in sync client, can't duplicate named group
            if 'segment' not in self.CompletedSegmentDownload.groupindex:
                self.logger.info('CompletedSegmentDownload pattern should contain a group named segment - eg (?P<segment>\d+) or the first capture group will be used')
        self.ParallelSegmentDownloadStart = re.compile(config.get(logType, "ParallelSegmentDownloadStart"))
        if len(self.ParallelSegmentDownloadStart.pattern) > 0:
            if 'handle' not in self.ParallelSegmentDownloadStart.groupindex:
                raise Exception('ParallelSegmentDownloadStart pattern must contain a group named handle - eg (?P<handle>\d+)')
        self.ParallelPlaylistDownloadStart = re.compile(config.get(logType, "ParallelPlaylistDownloadStart"))
        if len(self.ParallelPlaylistDownloadStart.pattern) > 0:
            if 'handle' not in self.ParallelPlaylistDownloadStart.groupindex:
                raise Exception('ParallelPlaylistDownloadStart pattern must contain a group named handle - eg (?P<handle>\d+)')
        self.ParallelDownloadComplete = re.compile(config.get(logType, "ParallelDownloadComplete"))
        if len(self.ParallelDownloadComplete.pattern) > 0:
            if 'handle' not in self.ParallelDownloadComplete.groupindex:
                raise Exception('ParallelDownloadComplete pattern must contain a group named handle - eg (?P<handle>\d+)')
            if 'result' not in self.ParallelDownloadComplete.groupindex:
                raise Exception('ParallelDownloadComplete pattern must contain a group named result - eg (?P<result>\d+)')
        self.DelayPlaylistDownload = re.compile(config.get(logType, "DelayPlaylistDownload"))
        if len(self.DelayPlaylistDownload.pattern) > 0:
            if 'delay' not in self.DelayPlaylistDownload.groupindex:
                raise Exception('DelayPlaylistDownload pattern must contain a group named delay - eg (?P<delay>\d+)')
            if 'label' not in self.DelayPlaylistDownload.groupindex:
                raise Exception('DelayPlaylistDownload pattern must contain a group named label - eg (?P<label>\d+)')
        self.DelayPlaylistDownloadDash = re.compile(config.get(logType, "DelayPlaylistDownloadDash"))
        if len(self.DelayPlaylistDownloadDash.pattern) > 0:
            if 'delay' not in self.DelayPlaylistDownloadDash.groupindex:
                raise Exception('DelayPlaylistDownloadDash pattern must contain a group named delay - eg (?P<delay>\d+)')
        self.RedirectSegmentDownload = re.compile(config.get(logType, "RedirectSegmentDownload"))
        if len(self.RedirectSegmentDownload.pattern) > 0:
            if 'segment' not in self.RedirectSegmentDownload.groupindex:
                raise Exception('RedirectSegmentDownload pattern must contain a group named segment - eg (?P<segment>\d+)')
            if 'byterange' not in self.RedirectSegmentDownload.groupindex:
                self.logger.info('RedirectSegmentDownload pattern should contain a group named byterange - eg (?P<byterange>\d+) otherwise byte-range requests are incomprehensible')
        self.ByteOffset = re.compile('(\d+@\d+)')
        self.DashPubtimeDelta = re.compile(config.get(logType, "DashPubtimeDelta"))
        if self.DashPubtimeDelta.pattern:
            if 'publishTime' not in self.DashPubtimeDelta.groupindex:
                raise Exception('DashPubtimeDelta pattern must contain a group named publishTime - eg (?P<publishTime>...)')
            if 'delta' not in self.DashPubtimeDelta.groupindex:
                raise Exception('DashPubtimeDelta pattern must contain a group named delta - eg (?P<delta>...)')

        self.logger.info("Patterns are: StartPlaylistDownload=%s, CompletedPlaylistDownload=%s, StartSegmentDownload=%s, CompletedSegmentDownload=%s", 
            self.StartPlaylistDownload.pattern,
            self.CompletedPlaylistDownload.pattern, 
            self.StartSegmentDownload.pattern,
            self.CompletedSegmentDownload.pattern)     
        self.logger.info(f"Extra: DashPubtimeDelta={self.DashPubtimeDelta.pattern}");

    def getCssClassForHandle(self, handle):
        if handle in self.handleCssClasses:
            return self.handleCssClasses[handle]
        else:
            if len(self.cssClassList) > 0:
                cssClass = self.cssClassList.pop()
                self.handleCssClasses[handle] = cssClass
                return self.getCssClassForHandle(handle)
            else:
                return ''

    def getNameForHandle(self, handle):
        if handle in self.handleNames:
            return self.handleNames[handle]
        else:
            if len(self.nameList) > 0:
                name = self.nameList.pop()
                self.handleNames[handle] = name
                return self.getNameForHandle(handle)
            else:
                return ''

    def startPlaylist(self, content, timestamp):
        if self.currentPlaylistDownload != None:
            self.textList.append(self.currentPlaylistDownload.generateText())
            self.currentPlaylistDownload = None
        self.currentPlaylistDownload = Download(+self.downloadId, 'playlist', content, timestamp)
        self.downloadId = self.downloadId + 1

    def parallelPlaylistStart(self, handle, timestamp):
        self.parallelPlaylistEnd(handle, timestamp)
        if self.currentPlaylistDownload != None:
            self.logger.debug("Starting playlist handle {0}".format(handle))
            self.currentPlaylistDownload.setHandle(handle, self.getCssClassForHandle(handle), self.getNameForHandle(handle))
            # self.currentPlaylistDownload.setHandle(handle, 'playlist', '.P')
            self.playlistHandles[handle] = self.currentPlaylistDownload
            self.currentPlaylistDownload = None

    def parallelPlaylistEnd(self, handle, timestamp):
        if handle in self.playlistHandles:
            self.logger.debug("Ending playlist handle {0}". format(handle))
            self.playlistHandles[handle].endDownload = timestamp
            self.textList.append(self.playlistHandles[handle].generateText())
            del self.playlistHandles[handle]

    def findPlaylistDownloads(self, line, num, plindex):
        rc = False
        related_plindex = plindex - 1
        if len(self.StartPlaylistDownload.pattern) > 0:
            m = self.StartPlaylistDownload.search(line)
            if m:
                self.logger.debug("Matched start of playlist download {0}".format(num))
                ts = self.tsReader.getTimestamp(line)
                self.startPlaylist(f"{plindex}: {m.group('playlist')} ({plindex})", ts)

        if len(self.CompletedPlaylistDownload.pattern) > 0:
            m = self.CompletedPlaylistDownload.search(line)
            if m:
                result = m.group('result')
                if result == 'Complete':
                    rc = True
                self.logger.debug("Matched end of playlist download {0}".format(num))
                ts = self.tsReader.getTimestamp(line)
                if self.currentPlaylistDownload != None:
                    self.currentPlaylistDownload.endDownload = ts
                    self.textList.append(self.currentPlaylistDownload.generateText())
                    self.currentPlaylistDownload = None
                    
        if len(self.ParallelPlaylistDownloadStart.pattern) > 0:
            m = self.ParallelPlaylistDownloadStart.search(line)
            if m:
                handle = m.group('handle')
                self.logger.debug("Matched start of playlist handle {1} {0}".format(num, handle))
                ts = self.tsReader.getTimestamp(line)
                self.parallelPlaylistStart(handle, ts)
                
        if len(self.ParallelDownloadComplete.pattern) > 0:
            m = self.ParallelDownloadComplete.search(line)
            if m:
                handle = m.group('handle')
                if handle in self.playlistHandles:
                    self.logger.debug("Matched end of playlist handle {1} {0}".format(num, handle))
                    ts = self.tsReader.getTimestamp(line)
                    self.parallelPlaylistEnd(handle, ts)
        
        if len(self.DelayPlaylistDownload.pattern) > 0:
            m = self.DelayPlaylistDownload.search(line)
            if m:
                delay = m.group('delay')
                label = m.group('label')
                style = "background-color: orange; border: 0"
                self.logger.debug("Found delay of {0}ms for label {1}".format(delay, label))
                ts = self.tsReader.getTimestamp(line)
                tsEnd = ts + datetime.timedelta(milliseconds=int(delay))
                self.textList.append("  {{ group: 'delay', type: 'range', title: '{0} for {1}ms', start: '{2}', end: '{3}', subgroup: '{4}', style: '{5}' }},\n".format(label, delay, ts.isoformat(), tsEnd.isoformat(), label, style))

        if len(self.DelayPlaylistDownloadDash.pattern) > 0:
            m = self.DelayPlaylistDownloadDash.search(line)
            if m:
                delay = m.group('delay')
                self.logger.debug("Found delay of {0}ms".format(delay))
                ts = self.tsReader.getTimestamp(line)
                tsEnd = ts + datetime.timedelta(milliseconds=int(delay))
                self.textList.append(f"  {{ group: 'playlist', type: 'background', title: 'MPD for {delay}ms', start: '{ts.isoformat()}', end: '{tsEnd.isoformat()}', className: 'playlistdelay' }},\n")

        # Experimental.
        if self.DashPubtimeDelta.pattern:
            m = self.DashPubtimeDelta.search(line)
            if m:
                ts = self.tsReader.getTimestamp(line)
                pubTime = isodate.parse_datetime(m.group('publishTime')) # + datetime.timedelta(seconds=int(9000))
                delta = m.group('delta')
                tsStart = pubTime
                tsEnd = pubTime + datetime.timedelta(milliseconds=int(delta))
                self.textList.append(f"  {{ group: 'delay', type: 'point', title: '{related_plindex}', start: '{tsEnd.isoformat()}', subgroup: 'Pubtime', className: 'mpdservertime' }},\n")
                if (int(delta) < 0):
                    self.textList.append(f"  {{ group: 'delay', type: 'range', title: '{related_plindex}: MPD for {delta}ms', start: '{tsEnd.isoformat()}', end: '{tsStart.isoformat()}', subgroup: 'Pubtime', className : 'pubtimedelta'}},\n")
                else:
                    self.textList.append(f"  {{ group: 'delay', type: 'range', title: '{related_plindex}: MPD for {delta}ms', start: '{tsStart.isoformat()}', end: '{tsEnd.isoformat()}', subgroup: 'Pubtime', className : 'pubtimedelta'}},\n")
        return rc

    def startSegment(self, content, timestamp):
        if self.currentSegmentDownload != None:
            self.textList.append(self.currentSegmentDownload.generateText())
            self.currentSegmentDownload = None
        self.currentSegmentDownload = Download(+self.downloadId, 'segment', content, timestamp)
        self.downloadId = self.downloadId + 1

    def parallelSegmentStart(self, handle, timestamp):
        self.parallelSegmentEnd(handle, timestamp, True)
        if self.currentSegmentDownload != None:
            self.logger.debug("Starting segment handle {0}". format(handle))
            self.currentSegmentDownload.setHandle(handle, self.getCssClassForHandle(handle), self.getNameForHandle(handle))
            self.segmentHandles[handle] = self.currentSegmentDownload
            self.currentSegmentDownload = None

    def parallelSegmentEnd(self, handle, timestamp, erase):
        if handle in self.segmentHandles:
            self.logger.debug("Ending segment handle {0}". format(handle))
            self.segmentHandles[handle].endDownload = timestamp
            if erase:
                self.textList.append(self.segmentHandles[handle].generateText())
                del self.segmentHandles[handle]
                
    def parallelSegmentEndFailed(self, handle, timestamp, result):
        if handle in self.segmentHandles:
            self.logger.debug("Ending segment handle {0}". format(handle))
            self.segmentHandles[handle].endDownload = timestamp
            self.segmentHandles[handle].content += " [{0}]".format(result)
            self.textList.append(self.segmentHandles[handle].generateText(self.cssClassError))
            del self.segmentHandles[handle]

    def getMatchWithByteRange(self, line, match):
        offset = None
        if 'byterange' in match.re.groupindex:
            offset = match.group('byterange')
        if offset != None:
            return match.group('segment') + offset
        else:
            return match.group('segment')
    
    def findSegmentDownloads(self, line, num):
        if len(self.StartSegmentDownload.pattern) > 0:
            m = self.StartSegmentDownload.search(line)
            if m:
                self.logger.debug("Matched start of segment download {0}".format(num))
                ts = self.tsReader.getTimestamp(line)
                self.startSegment(self.getMatchWithByteRange(line, m), ts)
        
        if len(self.RedirectSegmentDownload.pattern) > 0:
            m = self.RedirectSegmentDownload.search(line)
            if m:
                self.logger.debug("Matched start of redirected segment download {0}".format(num))
                ts = self.tsReader.getTimestamp(line)
                self.startSegment(self.getMatchWithByteRange(line, m), ts)
                
        if len(self.CompletedSegmentDownload.pattern) > 0: 
            m = self.CompletedSegmentDownload.search(line)
            if m:
                self.logger.debug("Matched end of segment download {0}".format(num))
                ts = self.tsReader.getTimestamp(line)
                if self.currentSegmentDownload != None:
                    self.textList.append(self.currentSegmentDownload.generateText())
                    self.currentSegmentDownload = None
                else:
                    finishedDownload = ''
                    if 'segment' not in self.CompletedSegmentDownload.groupindex:
                        # synchronous client, assume capture will include any byterange information
                        finishedDownload = m.group(1)
                    else:
                        finishedDownload = self.getMatchWithByteRange(line, m)
                    for handle in self.segmentHandles:
                        if self.segmentHandles[handle].content == finishedDownload:
                            self.logger.debug("Ending segment preprocess for handle {0}". format(handle))
                            self.segmentHandles[handle].endPreprocess = ts
                            self.textList.append(self.segmentHandles[handle].generateText())
                            del self.segmentHandles[handle]
                            break
                    
        if len(self.ParallelSegmentDownloadStart.pattern) > 0: 
            m = self.ParallelSegmentDownloadStart.search(line)
            if m:
                handle = m.group('handle')
                self.logger.debug("Matched start of segment handle {1} {0}".format(num, handle))
                ts = self.tsReader.getTimestamp(line)
                self.parallelSegmentStart(handle, ts)
                
        if len(self.ParallelDownloadComplete.pattern) > 0: 
            m = self.ParallelDownloadComplete.search(line)
            if m:
                handle = m.group('handle')
                if handle in self.segmentHandles:
                    result = m.group('result')
                    self.logger.debug("Matched end of segment handle {1} {0} {2}".format(num, handle, result))
                    ts = self.tsReader.getTimestamp(line)
                    if result == "ABR_ASYNC_RESULT_COMPLETE":
                        self.parallelSegmentEnd(handle, ts, False)
                    else:
                        self.parallelSegmentEndFailed(handle, ts, result)

    def writeEvents(self, filename):
        if self.currentPlaylistDownload != None:
            self.textList.append(self.currentPlaylistDownload.generateText())
            self.currentPlaylistDownload = None
        if self.currentSegmentDownload != None:
            self.textList.append(self.currentSegmentDownload.generateText())
            self.currentSegmentDownload = None

        segHandles = list(self.segmentHandles.keys())
        for handle in segHandles:
            self.parallelSegmentEnd(handle, None, True)
            
        playlistHandles = list(self.playlistHandles.keys())
        for handle in playlistHandles:
            self.parallelPlaylistEnd(handle, None)
            
        self.textList.append('''  ]);
''')
        eventText = ''.join(self.textList)
        f = open(filename, 'w')
        f.write(eventText)
        f.close()
 
        self.textList = []
        self.textList.append('''// Vis dataset for event timeplot
  var eventDataSet = new vis.DataSet([
''')

class BufferLevel(object):
    def __init__(self, config, logType, tsReader):
        self.logger = logging.getLogger('BufferLevel')
        self.tsReader = tsReader
        self.lastLine = ''
        self.textList = []
        self.textList.append('''// Dygraph array for graphing
  var bufferLevels = [
''')
        self.ldptsUnset = ((1<<64)-1)
        self.ldptsRange = [1<<33, 0] #Inv
        self.prevLdpts = self.ldptsUnset

        self.haveInternalBufferLevel = False
        self.BufferLevel = re.compile(config.get(logType, "BufferLevel"))
        if len(self.BufferLevel.pattern) > 0:
            if 'level' not in self.BufferLevel.groupindex:
                raise Exception('BufferLevel pattern must contain a group named level - eg (?P<level>\d+)')
            if 'internalLevel' in self.BufferLevel.groupindex:
                self.haveInternalBufferLevel = True
        self.BufferLevel2 = re.compile(config.get(logType, "BufferLevel2"))
        if len(self.BufferLevel2.pattern) > 0:
            if 'level' not in self.BufferLevel2.groupindex:
                raise Exception('BufferLevel2 pattern must contain a group named level - eg (?P<level>\d+)')
        self.BufferLevelAudio = re.compile(config.get(logType, "BufferLevelAudio"))
        if len(self.BufferLevelAudio.pattern) > 0:
            if 'level' not in self.BufferLevelAudio.groupindex:
                raise Exception('BufferLevelAudio pattern must contain a group named level - eg (?P<level>\d+)')
        self.BufferLevelAudio2 = re.compile(config.get(logType, "BufferLevelAudio2"))
        if len(self.BufferLevelAudio2.pattern) > 0:
            if 'level' not in self.BufferLevelAudio2.groupindex:
                raise Exception('BufferLevelAudio2 pattern must contain a group named level - eg (?P<level>\d+)')
        self.logger.info("Patterns are: BufferLevel=%s, BufferLevel2=%s, BufferLevelAudio=%s, BufferLevelAudio2=%s", self.BufferLevel.pattern, self.BufferLevel2.pattern, self.BufferLevelAudio.pattern, self.BufferLevelAudio2.pattern)
        self.Ldpts = re.compile(config.get(logType, "Ldpts"))
        if len(self.Ldpts.pattern) > 0:
            if 'ldpts' not in self.Ldpts.groupindex:
                raise Exception('Ldpts pattern must contain a group named ldpts - eg (?P<ldpts>\d+)')

    def addLine(self, nextLine):
        if self.lastLine != nextLine:
            self.textList.append(nextLine)
            self.lastLine = nextLine

    def storeBufferLevel(self, line, match, withInternalBufferLevel):
        if match:
            ts = self.tsReader.getTimestamp(line)
            ldpts = self.prevLdpts if self.prevLdpts != self.ldptsUnset else 'null'
            if withInternalBufferLevel:
                self.addLine("    [ new Date('{0}'), {1}, null, {2}, {3} ],\n".format(ts.isoformat(), float(match.group('level')) / 1000.0, float(match.group('internalLevel')) / 1000.0, ldpts))
            else:
                self.addLine("    [ new Date('{0}'), {1}, null, null, {2} ],\n".format(ts.isoformat(), float(match.group('level')) / 1000.0, ldpts))

    def storeAudioBufferLevel(self, line, match):
        if match:
            ts = self.tsReader.getTimestamp(line)
            ldpts = str((1<<33) - self.prevLdpts) if self.prevLdpts != self.ldptsUnset else 'null'
            self.addLine("    [ new Date('{0}'), null, {1}, null, {2} ],\n".format(ts.isoformat(), float(match.group('level')) / 1000.0, ldpts))

    def storeLdpts(self, line, match):
        if match:
            ts = self.tsReader.getTimestamp(line)
            try:
                ldpts = int(match.group('ldpts'))
                if (self.prevLdpts != ldpts) and (ldpts != ((1<<64)-1)):
                    if (ldpts >= self.ldptsRange[1]):
                        self.ldptsRange[1] = ldpts
                    if (ldpts <= self.ldptsRange[0]):
                        self.ldptsRange[0] = ldpts
                    self.prevLdpts = ldpts
            except ValueError as e:
                pass

    def findBufferLevel(self, line, num):
        if len(self.BufferLevel.pattern) > 0:
            m = self.BufferLevel.search(line)
            self.storeBufferLevel(line, m, self.haveInternalBufferLevel)
        if len(self.BufferLevel2.pattern) > 0:
            m = self.BufferLevel2.search(line)
            self.storeBufferLevel(line, m, False)
        
        if len(self.BufferLevelAudio.pattern) > 0:
            m2 = self.BufferLevelAudio.search(line)
            self.storeAudioBufferLevel(line, m2)
        if len(self.BufferLevelAudio2.pattern) > 0:
            m2 = self.BufferLevelAudio2.search(line)
            self.storeAudioBufferLevel(line, m2)
        if len(self.Ldpts.pattern) > 0:
            ldpts = self.Ldpts.search(line)
            self.storeLdpts(line, ldpts)

    def writeLevels(self, filename):
        self.textList.append('''  ];
''')
        text = ''.join(self.textList)
        with  open(filename, 'w') as f:
            f.write(text)
            f.write(f'\nconst ldptsMax = {self.ldptsRange[1]}\nconst ldptsMin = {self.ldptsRange[0]}\n');
            f.close()
        
        self.lastLine = ''
        self.textList = []
        self.textList.append('''// Dygraph array for graphing
  var bufferLevels = [
''')

class Bitrates(object):
    def __init__(self, config, logType, tsReader):
        self.logger = logging.getLogger('Bitrates')
        self.tsReader = tsReader
        self.lastLine = ''
        self.lastProfile = None
        self.timeOfLastTransferUpdate = None
        self.textList = []
        self.textList.append('''// Dygraph array for graphing
  var bitrates = [
''')
        self.CurrentProfile = re.compile(config.get(logType, "CurrentProfile"))
        if len(self.CurrentProfile.pattern) > 0:
            if 'bitrate' not in self.CurrentProfile.groupindex:
                raise Exception('CurrentProfile pattern must contain a group named bitrate - eg (?P<bitrate>\d+)')
        self.ObservedTransferRate = re.compile(config.get(logType, "ObservedTransferRate"))
        if len(self.ObservedTransferRate.pattern) > 0:
            if 'observed' not in self.ObservedTransferRate.groupindex:
                raise Exception('ObservedTransferRate pattern must contain a group named observed - eg (?P<observed>\d+)')
            if 'average' not in self.ObservedTransferRate.groupindex:
                raise Exception('ObservedTransferRate pattern must contain a group named average - eg (?P<average>\d+)')
        self.logger.info("Patterns are: CurrentProfile=%s, ObservedTransferRate=%s", self.CurrentProfile.pattern, self.ObservedTransferRate.pattern)

    def addLine(self, nextLine):
        if self.lastLine != nextLine:
            self.textList.append(nextLine)
            self.lastLine = nextLine

    def storeCurrentProfile(self, line, match):
        if match:
            ts = self.tsReader.getTimestamp(line)
            if self.lastProfile != None:
                self.addLine("    [ new Date('{0}'), {1}, null, null ],\n".format(ts.isoformat(), self.lastProfile))
            self.lastProfile = int(match.group('bitrate'))
            self.addLine("    [ new Date('{0}'), {1}, null, null ],\n".format(ts.isoformat(), self.lastProfile))

    def storeTransferRate(self, line, match):
        if match:
            ts = self.tsReader.getTimestamp(line)
            if self.timeOfLastTransferUpdate != None:
                timeSinceLastUpdate = ts - self.timeOfLastTransferUpdate
                # Insert a gap if more than 3 seconds elapsed since the last update
                if timeSinceLastUpdate.seconds > 3:
                    self.addLine("    [ new Date('{0}'), null, NaN, NaN ],\n".format(ts.isoformat()))
            self.timeOfLastTransferUpdate = ts
            self.addLine("    [ new Date('{0}'), null, {1}, {2} ],\n".format(ts.isoformat(), match.group('observed'), match.group('average')))

    def findBitrates(self, line, num):
        if len(self.ObservedTransferRate.pattern) > 0:
            m = self.ObservedTransferRate.search(line)
            self.storeTransferRate(line, m)
        if len(self.CurrentProfile.pattern) > 0:
            m = self.CurrentProfile.search(line)
            self.storeCurrentProfile(line, m)

    def writeRates(self, filename):
        self.textList.append('''  ];
''')
        text = ''.join(self.textList)
        f = open(filename, 'w')
        f.write(text)
        f.close()
        
        self.lastLine = ''
        self.textList = []
        self.textList.append('''// Dygraph array for graphing
  var bitrates = [
''')

class SlotFinder(object):
    def __init__(self, config, logType, tsReader):
        self.logger = logging.getLogger('SlotFinder')
        self.tsReader = tsReader
        self.counter = 0
        self.lastMatchWasDelay = False
        self.textList = []
        self.textList.append('''// Dygraph array for graphing
  var slots = [
''')
        self.SlotStarting = re.compile(config.get(logType, "SlotStarting"))
        self.SlotDelay = re.compile(config.get(logType, "SlotDelay"))
        if len(self.SlotDelay.pattern) > 0:
            if 'delay' not in self.SlotDelay.groupindex:
                raise Exception('SlotDelay pattern must contain a group named delay - eg (?P<delay>\d+)')
        
        self.logger.info("Patterns are: SlotStarting=%s, SlotDelay=%s", self.SlotStarting.pattern, self.SlotDelay.pattern)

    def findSlotStarting(self, line, num):
        if len(self.SlotStarting.pattern) > 0:
            m = self.SlotStarting.search(line)
            if m:
                ts = self.tsReader.getTimestamp(line)
                self.textList.append("    [ new Date('{0}'), {1} ],\n".format(ts.isoformat(), self.counter))
                self.counter = self.counter + 1
                self.lastMatchWasDelay = False
        if len(self.SlotDelay.pattern) > 0:
            m = self.SlotDelay.search(line)
            if m and not self.lastMatchWasDelay:
                ts = self.tsReader.getTimestamp(line)
                delay = m.group('delay')
                self.textList.append("    [ new Date('{0}'), null ], // delay for {1}ms\n".format(ts.isoformat(), delay))
                self.lastMatchWasDelay = True

    def writeSlots(self, filename):
        self.textList.append('''  ];
''')
        text = ''.join(self.textList)
        f = open(filename, 'w')
        f.write(text)
        f.close()
        
        self.counter = 0
        self.textList = []
        self.textList.append('''// Dygraph array for graphing
  var slots = [
''')

class BWPolFinder(object):
    def __init__(self, config, logType, tsReader):
        self.logger = logging.getLogger('BWPolFinder')
        self.curState = 0
        self.bwpolFromTime = tsReader.startTime
        self.bwpolStates = {
            'UNKNOWN' : 0,
            'PRE-FLIGHT' : 1,
            'TRANSITION' : 2,
            'BUFFER-FILL' : 3,
            'LOOKAHEAD' : 4,
            }
        self.tsReader = tsReader
        self.counter = 0
        self.entryList = []
        self.BWPolTransition = re.compile(config.get(logType, "BWPolTransition"))
        self.BWPolAlreadyIn = re.compile(config.get(logType, "BWPolAlreadyIn"))
        if len(self.BWPolAlreadyIn.pattern) > 0:
            if 'toState' not in self.BWPolAlreadyIn.groupindex:
                raise Exception('BWPolAlreadyIn pattern must contain a group named toState - eg (?P<toState>')
        if len(self.BWPolTransition.pattern) > 0:
            if 'toState' not in self.BWPolTransition.groupindex:
                raise Exception('BWPolTransition pattern must contain a group named toState - eg (?P<toState>')
        self.logger.info("Patterns are: BWPolTransition=%s, BWPolAlreadyIn=%s", self.BWPolTransition.pattern, self.BWPolAlreadyIn.pattern)

    def findBWPolEntry(self, line, num):
        m = None
        if len(self.BWPolTransition.pattern) > 0:
            m = self.BWPolTransition.search(line)
        if (not m) and self.BWPolAlreadyIn.pattern:
            m = self.BWPolAlreadyIn.search(line)
        if m:
            ts = self.tsReader.getTimestamp(line)
            nextState = self.bwpolStates.get(m.group('toState'), 0)
            self.entryList.append((self.bwpolFromTime, ts, self.curState, self.counter))
            self.curState = nextState
            self.bwpolFromTime = ts
            self.counter = self.counter + 1

    def writeBWPolEntries(self, filename, append=False):
        endTime = tsReader.lastTime + datetime.timedelta(milliseconds=500)
        if not self.entryList:
            self.entryList = [(tsReader.startTime, tsReader.lastTime, 0, 0)]
        elif self.entryList[-1][1] < endTime:
            self.entryList.append((self.entryList[-1][0], endTime, self.curState, self.counter))
        textList = ['// Dygraph array for graphing BWPolicy state changes','  var bwpol = [']
        textList.extend([f"    [ new Date('{s.isoformat()}'), new Date('{e.isoformat()}'), {state}, {ctr} ]," for (s, e, state, ctr) in self.entryList])
        textList.append('  ];');
        with open(filename, ('a' if append else 'w') ) as f:
            f.write('\n'.join(textList))

def formatHtml(filename, title, eventJs, bufferJs, bitrateJs, slotJs, sourceFile):
    template = open('testVisDyGraphPlot.html.template', 'r')
    destination = open(filename, 'w')
    for line in template:
        line = line.replace('%TITLE%', title)
        line = line.replace('%EVENT_JS%', eventJs)
        line = line.replace('%BUFFER_JS%', bufferJs)
        line = line.replace('%BITRATE_JS%', bitrateJs)
        line = line.replace('%SLOT_JS%', slotJs)
        line = line.replace('%SOURCE_FILE%', sourceFile)
        destination.write(line)
    template.close()
    destination.close()

if __name__ == "__main__":
    logging.basicConfig()
    
    logger = logging.getLogger()
    logger.setLevel(logging.INFO)
    try:
        parser = OptionParser(usage='%prog [options]\n\tGenerates a html page containing a timeline of events and graph of buffer levels and bitrates\n\tSee logFilterPatterns.cfg for default log file types')
        parser.add_option("-c", "--config", dest="configFile", help="Config file", default="logFilterPatterns.cfg")
        parser.add_option("-l", "--log", dest="logFile", help="Log file to process")
        parser.add_option("-t", "--type", dest="logType", help="Type of configuration to use with this log file", default="Tester_Async")
        parser.add_option("-a", "--all", dest="allInOne", action="store_true", help="Combine all input files into a single output", default=False)
        parser.add_option("-s", "--startTime", dest="startTime", help="Date of first timestamp for ms timer")
        parser.add_option("--session", dest="sessionFilter", help="Session ID to use if multiple sessions are present and filterable")
        parser.add_option("--output", dest="output", help="Name to use for the output files, default is the log filename")
        (options, args) = parser.parse_args()
        
        if options.logFile == None or options.configFile == None:
            parser.print_help()
            
            if options.configFile != None:
                print("\nUsing Config file {0}\nAvailable Log Types are:\n".format(options.configFile))
                config = ConfigParser()
                config.read(options.configFile)
                for section in config.sections():
                    print(section)
        else:
            logger.info("Options are: configFile=%s, logType=%s, logFile=%s, allInOne=%s", options.configFile, options.logType, options.logFile, options.allInOne)
            
            config = ConfigParser()
            config.read(options.configFile)
            
            if config.has_section(options.logType):
                num = 1
                filenames = glob.glob(options.logFile)
                filenames.sort()
                if len(filenames) == 0:
                    raise Exception('No files match glob pattern \'{0}\', no files found to process!'.format(options.logFile))
                
                if options.startTime == None:
                    startTime = modification_date(filenames[0])
                else:
                    try:
                        startTime = datetime.datetime.strptime(options.startTime, "%Y%m%dT%H%M%S.%f")
                    except ValueError as e:
                        try:
                            startTime = datetime.datetime.strptime(options.startTime, "%Y%m%dT%H%M%S")
                        except ValueError as e:
                            try:
                                startTime = datetime.datetime.strptime(options.startTime, "%Y%m%dT%H%M")
                            except ValueError as e:
                                logger.error("Could not parse starttime : '%s'", options.startTime)
                                startTime = modification_date(filenames[0])
                    startTime = startTime.replace(tzinfo=datetime.timezone.utc)
                tsReader = TimestampReader(config, options.logType, startTime, options.startTime != None)
                playlistReader = PlaylistDownloads(config, options.logType, tsReader)
                bufferLevel = BufferLevel(config, options.logType, tsReader)
                bitrates = Bitrates(config, options.logType, tsReader)
                slotFinder = SlotFinder(config, options.logType, tsReader)
                sessionFilter = SessionFilter(config, options.logType, options.sessionFilter)
                bwPolFinder = BWPolFinder(config, options.logType, tsReader)

                searchedForTester = True
                if tsReader.hasMsPattern() and options.startTime == None:
                    searchedForTester = False
                
                for filename in filenames:
                    logger.info("Reading file: %s", filename)
                    
                    if not searchedForTester:
                        searchedForTester = True
                        log = open(filename, 'r')
                        maxLinesToSearch = 50
                        for line in log:
                            maxLinesToSearch -= 1
                            if maxLinesToSearch == 0:
                                break
                            if tsReader.doTesterLogAlignment(line):
                                break
                
                    plindex = 1
                    log = open(filename, 'r')
                    for line in log:
                        if sessionFilter.useLine(line):
                            if playlistReader.findPlaylistDownloads(line, num, plindex):
                                plindex = plindex + 1
                            playlistReader.findSegmentDownloads(line, num)
                            bufferLevel.findBufferLevel(line, num)
                            bitrates.findBitrates(line, num)
                            slotFinder.findSlotStarting(line, num)
                            bwPolFinder.findBWPolEntry(line, num)
                        num = num + 1
                        if num % 1000000 == 0:
                            logger.info(".")
                            
                    log.close()
                    
                    if not options.allInOne:
                        basename = os.path.basename(filename)
                        if options.output != None:
                            basename = options.output
                        eventJs = "{0}.event.js".format(basename)
                        bufferJs = "{0}.bufferLevel.js".format(basename)
                        bitrateJs = "{0}.bitrate.js".format(basename)
                        slotJs = "{0}.slots.js".format(basename)
                        bwPolStateJs = "{0}.bwpol.js".format(basename)
                    
                        playlistReader.writeEvents(eventJs)
                        bufferLevel.writeLevels(bufferJs)
                        bitrates.writeRates(bitrateJs)
                        slotFinder.writeSlots(slotJs)
                        bwPolFinder.writeBWPolEntries(bufferJs, True) # After 'creating' bufferJs
                        formatHtml("{0}.page.html".format(basename), "Plot of events in {0}".format(basename), eventJs, bufferJs, bitrateJs, slotJs, filename)
                        logger.info("Created {0}.page.html".format(basename))
                    
                    logger.info("Finished with %s", filename)
                    
                if options.allInOne:
                    basename = 'combined'
                    if options.output != None:
                        basename = options.output
                    eventJs = "{0}.event.js".format(basename)
                    bufferJs = "{0}.bufferLevel.js".format(basename)
                    bitrateJs = "{0}.bitrate.js".format(basename)
                    slotJs = "{0}.slots.js".format(basename)
                    
                    playlistReader.writeEvents(eventJs)
                    bufferLevel.writeLevels(bufferJs)
                    bitrates.writeRates(bitrateJs)
                    slotFinder.writeSlots(slotJs)
                    bwPolFinder.writeBWPolEntries(bufferJs, True) # After 'creating' bufferJs
                    
                    formatHtml("{0}.page.html".format(basename), "Plot of events in {0}".format(basename), eventJs, bufferJs, bitrateJs, slotJs, 'Multiple Files')
                    logger.info("Created {0}.page.html".format(basename))
                
                if not tsReader.foundTimestamp:
                    logger.warning("No timestamps detected, output is low quality, try a different type?")
                
            else:
                logger.error("No section %s in config file %s", options.logType, options.configFile)
                
                print("\nAvailable Log Types are:\n")
                for section in config.sections():
                    print(section)
    except Exception as e:
        logger.error('Exception: %s' % (e))
        logger.info(traceback.format_exc())
    logging.shutdown()
