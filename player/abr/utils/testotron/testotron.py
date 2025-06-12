#!/usr/bin/env python
# coding: utf-8
import json
import posixpath
import sys
from urllib import urlopen, urlencode
from urlparse import urlsplit, urlunsplit

class Testotron:
    def __init__(self, url, verbose = False):
        self.url = urlsplit(url)
        self.verbose = verbose

    def buildUrl(self, api):
        p = self.url
        parts = (p.scheme, p.netloc, posixpath.join(p.path, api), p.query, p.fragment)
        return urlunsplit(parts)

    def callServer(self, url, params = None):
        if self.verbose:
            print "reading from url: {0} with params: {1}".format(url, params)
        response = urlopen(url, params)
        output = json.load(response)
        return output['status'] == 'SUCCESS', output['result']

    def listJobs(self, username = None):
        api = 'api/job/list/'
        params = None
        if username != None:
            params = urlencode({'username': username})
        return self.callServer(self.buildUrl(api), params)

    def showJob(self, jobId):
        api = 'api/job/show/{0}'.format(jobId)
        return self.callServer(self.buildUrl(api))

    def listCommands(self, username = None):
        api = 'api/cmd/list/'
        params = None
        if username != None:
            params = urlencode({'username': username})
        return self.callServer(self.buildUrl(api), params)

    def listStbs(self):
        api = 'api/stb/list/'
        return self.callServer(self.buildUrl(api))

    def listFeeds(self):
        api = 'api/feed/list/'
        return self.callServer(self.buildUrl(api))

    def listStbTypes(self):
        api = 'api/stbtype/list/'
        return self.callServer(self.buildUrl(api))

    def status(self):
        api = 'api/status/'
        return self.callServer(self.buildUrl(api))

    def addCommand(self, name, maxRunTime, command, email=None, username=None):
        api = 'api/cmd/add/'
        params = {'name': name, 'aborttime': maxRunTime, 'text': command}
        if email != None:
            params['email'] = email
        if username != None:
            params['username'] = username
        return self.callServer(self.buildUrl(api), urlencode(params))

    def deleteCommand(self, name):
        api = 'api/cmd/delete/'
        params = {'name': name}
        return self.callServer(self.buildUrl(api), urlencode(params))

    def addJob(self, name, cmdname, group, stbtype, feed=None, precmd=None):
        api = 'api/job/add/'
        params = {'name': name, 'cmdname': cmdname, 'group': group, 'stbtype': stbtype}
        if feed != None:
            params['feed'] = feed
        if precmd != None:
            params['precmd'] = precmd
        return self.callServer(self.buildUrl(api), urlencode(params))

    def deleteJob(self, id):
        api = 'api/job/delete/'
        params = {'id': id}
        return self.callServer(self.buildUrl(api), urlencode(params))

    def abortJob(self, id):
        api = 'api/job/abort/'
        params = {'id': id}
        return self.callServer(self.buildUrl(api), urlencode(params))
