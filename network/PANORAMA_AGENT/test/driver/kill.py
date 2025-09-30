#! /usr/local/bin/python
import os
from xmlrpclib import ServerProxy
proxy = ServerProxy(os.environ.get('URL'))
proxy.system.shutdown("")
proxy.kill(1)
