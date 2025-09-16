import os
import sys
import clr
import time
import os.path

path = os.path.abspath( os.getenv("CERBERUS_SERVER_PATH") )
sys.path.append(path)
print path

clr.AddReference("ServerDLL.dll")
import CerberusServer

class Cerberus(object):

    def __init__(self):
        self.server = CerberusServer.ServerDLL(os.path.join(path, "cerberus.ini"), ".", "")


    def addContent(self, path):
        ret_url = clr.Reference[str]()
        ret = self.server.SRVR_AddFile("root", path, ret_url)
        if not ret: raise Exception("SRVR_AddFile Failed")
        return str(ret_url)[1:-1]

if __name__ == "__main__":
    c = Cerberus()
    r = c.addContent("/extra/views/ifruchte/Simpsons_-_04x00_-_Commercials.avi")
    print r[1]
    time.sleep(120)
    del c
