#!/usr/bin/env python
# coding: utf-8
import argparse
import logging
from twisted.python import log
import sys
import re

from twisted.web import util
from twisted.internet import reactor

from twisted.web.static import File, DirectoryLister
from twisted.web.server import Site, GzipEncoderFactory
from twisted.web.resource import Resource, NoResource, EncodingResourceWrapper

import time
import random
import posixpath

import DASHUtils
import HLSUtils

ContentTypesMap = {
                '.aac': 'audio/aac',
                '.m3u8': 'application/vnd.apple.mpegurl',
                '.m4s' : 'video/mp4',
                '.mp4' : 'video/mp4',
                '.mp4a' : 'audio/mp4',
                '.mpd' : 'application/dash+xml',
                '.ts': 'video/MP2T',
                '.vtt': 'text/vtt',
                '.webvtt': 'text/vtt',
            }

# Redirecting Leaf Node
class HelperRedirect(Resource):
    def __init__(self, path):
        Resource.__init__(self)
        self.path = path
        self.isLeaf = True

    def render(self, request):
        #log.msg("HelperRedirect render: %s" % (request.path))
        return util.redirectTo(self.path, request)

# Override twisted.web.static.File to redirect to targetUrl
class RedirectResource(File):
    def __init__(self, path, targetUrl):
        super(RedirectResource, self).__init__(path)
        self.contentTypes.update(ContentTypesMap)
        self.targetUrl = targetUrl
        
    def getChild(self, path, request):
        log.msg("getChild: %s / %s" % (self.path, path))
        return HelperRedirect(self.targetUrl + request.path)

    def render_GET(self, request):
        log.msg("GET: %s" % (request.path))
        return util.redirectTo(self.targetUrl + request.path, request)

class LocalServer(File):
    initialTime = time.time() # startup time is time zero
    failedFirstPlaylist = False
    blockedPath = None
    blockedFile = None
    
    def __init__(self, path, opts):
        super(LocalServer, self).__init__(path)
        self.contentTypes.update(ContentTypesMap)
        self.useChunkedTransfers = opts.useChunkedTransfers
        self.useCompression = opts.useCompression
        self.incudeRedirect = opts.incudeRedirect
        self.incudeRedirectLoop = opts.incudeRedirectLoop
        self.convertVodToLive = opts.convertVodToLive
        self.hlsGrowingVod = opts.hlsGrowingVod
        self.numSegments = opts.numSegments
        self.licenseDeliveryRate = 5
        self.includePtsAndLicenseQuery = True
        self.includePtsAndLicenseHeaders = True
        self.redirectSegmentsToRemoteServer = opts.redirectSegmentsToRemoteServer
        self.failFirstPlaylist = opts.failFirstPlaylist
        self.failSegmentsRandom = opts.failSegmentsRandom
        self.failSegmentsRemember = opts.failSegmentsRemember
        self.addTimestampToSegmentName = opts.addTimestampToSegmentName
        
    def _setContentHeaders(self, request, size=None):
        """
        Set the Content-length and Content-type headers for this request.

        This method is not appropriate for requests for multiple byte ranges;
        L{_doMultipleRangeRequest} will set these headers in that case.

        @param request: The L{Request} object.
        @param size: The size of the response.  If not specified, default to
            C{self.getFileSize()}.
        """
        if size is None:
            size = self.getFileSize()
        if not self.useChunkedTransfers:
            request.setHeader('content-length', str(size))
        if self.type:
            request.setHeader('content-type', self.type)
        if self.encoding:
            request.setHeader('content-encoding', self.encoding)
    
    def getChild(self, path, request):
        log.msg("getChild: %s / %s" % (self.path, path))
        resource = None
        if len(path) == 0:
            unwrapped = DirectoryLister(self.path)
            resource = unwrapped
            if self.useCompression:
                resource = EncodingResourceWrapper(unwrapped, [GzipEncoderFactory()])
        elif self.incudeRedirect and request.path.startswith('/redirect/'):
            log.msg("getChild: redirecting from %s to %s" % (request.path, request.path[9:]))
            resource = HelperRedirect(request.path[9:])
        elif self.incudeRedirectLoop and request.path.startswith('/loop/'):
            log.msg("getChild: redirecting in loop %s" % (request.path))
            resource = HelperRedirect('/loop/x' + request.path[5:])
        if resource is None:
            unwrapped = LocalServer(self.path + "/" + path, self)
            resource = unwrapped
            if self.useCompression:
                resource = EncodingResourceWrapper(unwrapped, [GzipEncoderFactory()])
        return resource
    
    def isRequestForSegments(self):
        ext = self.splitext()[1]
        return not ((ext == '') or (ext.lower() == ".m3u8") or (ext.lower() == ".mpd"))
        
    def isRequestForPlaylist(self):
        ext = self.splitext()[1]
        return (ext.lower() == ".m3u8") or (ext.lower() == ".mpd")
    
    def render_GET(self, request):
        #log.msg("GET: %s" % (request.path))
        if self.failFirstPlaylist and not LocalServer.failedFirstPlaylist and self.isRequestForPlaylist():
            # first playlist - we are going to response with 404 and remember that we have done this
            LocalServer.failedFirstPlaylist = True
            return NoResource().render(request)
        else:
            if self.failSegmentsRandom > 0:
                if self.isRequestForSegments():
                    if LocalServer.blockedFile is None:
                        # Enabled random failures
                        if random.randint(1, self.failSegmentsRandom) == 1:
                            # fail 1 in N requests at random
                            if self.failSegmentsRemember:
                                LocalServer.blockedPath = posixpath.dirname(request.path)
                                LocalServer.blockedFile = request.path
                                log.msg("GET: blocking %s, unblocking on other requests to %s" % (LocalServer.blockedFile, LocalServer.blockedPath))
                            else:
                                log.msg("GET: randomly failing %s, unblocking on other requests to %s" % (request.path))
                            return NoResource().render(request)
                    else:
                        if request.path == LocalServer.blockedFile:
                            # blocked file
                            return NoResource().render(request)
                        else:
                            if posixpath.dirname(request.path) == LocalServer.blockedPath:
                                log.msg("GET: unblocking %s" % (LocalServer.blockedFile))
                                # different file, same root, unblock
                                LocalServer.blockedPath = None
                                LocalServer.blockedFile = None
            if self.convertVodToLive:
                try:
                    return self.renderLive(request)
                except IOError:
                    return NoResource().render(request)
            else:
                if self.redirectSegmentsToRemoteServer is not None and self.isRequestForSegments():
                    return util.redirectTo(self.redirectSegmentsToRemoteServer + request.path, request)
                return super(LocalServer, self).render_GET(request)
        
    def renderLive(self, request):
        ext = self.splitext()[1]
        oldPath = request.path
        if self.hasTimestampAdded(request.path):
            request.path = self.removeTimestamp(request.path)
            log.msg("Converted from {0} to {1}".format(oldPath, request.path))
        if ext == '':
            return super(LocalServer, self).render_GET(request)
        elif ext.lower() == ".m3u8":
            # load the source m3u8
            hls = HLSUtils.hls(self.path, self.initialTime, self.numSegments, self.licenseDeliveryRate, self.includePtsAndLicenseQuery)
            hls.addTimestampToSegmentName = self.addTimestampToSegmentName
            if not hls.is_variant:
                if self.hlsGrowingVod:
                    return hls.generateEventHls(time.time() - initialTime, request)
                else:
                    return hls.generateLiveHls(time.time() - self.initialTime, request)
        elif ext.lower() == ".mpd":
            mpd = DASHUtils.MPD(self.path, self.initialTime, self.numSegments)
            reasonsToFail = mpd.validateDash()
            if reasonsToFail == "":
                request.responseHeaders.addRawHeader("Content-Type", "application/dash+xml")
                if mpd.isTemplatised():
                    return mpd.generateTemplatisedLiveDash(time.time() - self.initialTime)
                else:
                    return mpd.generatePlaylistLiveDash(time.time() - self.initialTime)
            else:
                log.msg("Error: mpd not supported for following reason(s): %s" % (reasonsToFail), logLevel=logging.CRITICAL)
        else:
            if self.redirectSegmentsToRemoteServer is not None:
                return util.redirectTo(self.redirectSegmentsToRemoteServer + request.path, request)
            request.responseHeaders.addRawHeader("Cache-Control", "max-age=500")
        
        if self.includePtsAndLicenseHeaders:
            if 'pts' in request.args:
                request.responseHeaders.addRawHeader("X-VGDRM-PTS", request.args['pts'][0])
            if 'license' in request.args:
                request.responseHeaders.addRawHeader("X-VGDRM-License", request.args['license'][0])
        return super(LocalServer, self).render_GET(request)

    def hasTimestampAdded(self, path):
        if self.addTimestampToSegmentName:
            return re.search('-\d\d\d\d\d\d\d\dT\d\d\d\d\d\d', path)
        return False
        
    def removeTimestamp(self, path):
        return re.sub('-\d\d\d\d\d\d\d\dT\d\d\d\d\d\d','',path)
        
class ServerArguments(object):
    def __init__(self):
        self.parser = argparse.ArgumentParser()
        self.parser.add_argument("-p", "--port", default=8080, type=int, help="Specify port for server to listen on")
        self.parser.add_argument("path", help="Specify base directory to read content from")
        redirection = self.parser.add_mutually_exclusive_group()
        redirection.add_argument("--redirectToRemoteServer", default=None, help="Redirects all requests to remote url")
        redirection.add_argument("--redirectSegmentsToRemoteServer", default=None, help="Redirects segment requests to remote url")
        localContent = self.parser.add_argument_group("Control server responses")
        localContent.add_argument("--useChunkedTransfers", default=False, action='store_true', help="Enable HTTP Chunked Transfers")
        localContent.add_argument("--useCompression", default=False, action='store_true', help="Enable HTTP Compression")
        localContent.add_argument("--incudeRedirect", default=False, action='store_true', help="Adds '/redirect/(.*)' path, any requests are redirected without '/redirect/'")
        localContent.add_argument("--incudeRedirectLoop", default=False, action='store_true', help="Adds '/loop/(.*)' path, any requests are redirected to '/loop/x/' - recursive loop")
        localContent.add_argument("--convertVodToLive", default=False, action='store_true', help="Converts VOD playlists and manifests to Live versions")
        localContent.add_argument("--numSegments", default=10, type=int, help="Number of segments to include in live playlists and manifests")
        localContent.add_argument("--hlsGrowingVod", default=False, action='store_true', help="Instead of generating live playlist, generate growing VOD playlist (hls only)")
        localContent.add_argument("--failFirstPlaylist", default=False, action='store_true', help="make the first playlist request fail with 404 error, useful to check if seek can retune after a tune failure")
        localContent.add_argument("--failSegmentsRandom", default=0, type=int, help="Segment 404 rate, 1 in N requests will return 404")
        localContent.add_argument("--failSegmentsRemember", default=False, action='store_true', help="Remember if a segment was blocked with 404 and continue blocking until a different segment is downloaded")
        localContent.add_argument("--addTimestampToSegmentName", default=False, action='store_true', help="Rewrite segment filenames to include a timestamp after the original name")
        
    def printHelp(self):
        self.parser.print_help()

    def parseArgs(self, options):
        return self.parser.parse_args(args=options)
        
def createServer(opts):
    success = False
    site = None
    port = int(opts.port)
    log.startLogging(sys.stdout)
    if opts.redirectToRemoteServer is not None:
        log.msg("Creating Server on port %d that redirects requests to %s" %(port, opts.redirectToRemoteServer))
        site = Site(RedirectResource('', opts.redirectToRemoteServer))
    elif opts.path is not None:
        log.msg("Creating Server on port %d that serves files from %s" %(port, opts.path))
        site = Site(LocalServer(opts.path, opts))
    if site is not None:
        reactor.listenTCP(port, site)
        success = True
    return success

def runServer(arguments):
    argParser = ServerArguments()
    if not createServer(argParser.parseArgs(arguments)):
        argParser.printHelp()
        sys.exit(1)
    else:
        reactor.run()

if __name__ == '__main__':
    import traceback
    exit_code = None
    try:
        runServer(None)      
    except KeyboardInterrupt:
        pass
    except Exception as e:
        traceback.print_exc(file=sys.stdout)
        exit_code = 2

    if exit_code is not None:
        sys.exit(exit_code)
    else:
        sys.exit(0)
