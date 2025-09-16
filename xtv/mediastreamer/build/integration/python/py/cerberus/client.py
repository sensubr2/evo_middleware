import clr
import sys
import os

path = os.path.abspath( os.getenv("CERBERUS_CLIENT_PATH") )
sys.path.append(path)
print path

clr.AddReference("ClientSimulator.dll")
clr.AddReference("ClientDLL.dll")


import ClientSimApiWrapper
import ClientSimApi
from System import Array, Byte

def toByteArray(s):
    ''' convert python string to .Net byte array '''
    return Array[Byte](tuple(Byte(ord(c)) for c in s))

class CerberusClient(object):
    def __init__(self, uri, cm_id, uri_tag, pmt, audio_index=1, data=""):
        self.uri = uri
        self.cm_id = cm_id
        self.uri_tag = uri_tag
        self.audio_index = audio_index
        self.pmt = toByteArray(pmt)
        self.data = toByteArray(data)
        self.clientDLL = ClientSimApiWrapper.ClientDLL("cerberus.ini", ".", "")
        self.client = ClientSimApi.ClientSimAPI

    def StartStreaming(self):
        ret = self.client.CLNT_MSL_StartDLNAViewing(self.uri,
            self.cm_id, self.uri_tag, self.pmt, self.audio_index, self.data)
        if not ret: raise Exception("CLNT_MSL_StartDLNAViewing Failed")
        
        ret = self.client.CLNT_IsPlaying()
        if not ret == 1: raise Exception("CLNT_IsPlaying Failed")

        glitchDetected = clr.Reference[int]()
        self.client.CLNT_IsGlitchDetected(glitchDetected)
        if not int(glitchDetected) == 1: raise Exception("CLNT_IsGlitchDetected Failed")

    def StopStreaming(self):        
        ret = self.client.CLNT_IsPlaying()
        if not ret == 1: raise Exception("CLNT_IsPlaying Failed")

        glitchDetected = clr.Reference[int]()
        self.client.CLNT_IsGlitchDetected(glitchDetected)
        if not int(glitchDetected) == 1: raise Exception("CLNT_IsGlitchDetected Failed")

        ret = self.client.CLNT_MSL_StopDLNAViewing()
        if not ret: raise Exception("CLNT_MSL_StopDLNAViewing Failed")

class HorizontalClient(object):
    def __init__(self, target_url, mode="PVR_CHUNKED_ENCODING", pmt=""):
        self.target_url = target_url
        self.clientDLL = ClientSimApiWrapper.ClientDLL("cerberus.ini", ".", "")
        self.client = ClientSimApi.ClientSimAPI
        self.mode = mode
        self.pmt = toByteArray(pmt)

    def StartStreaming(self):
        container = ClientSimApi.ItemData()
        container.url.Add(self.target_url)
        mode_dict = { "PVR_CHUNKED_ENCODING" : ClientSimApi.HS_Control.PVR_CHUNKED_ENCODING, }

        ret = self.client.CLNT_StartHorizontalStreaming(container, 0, mode_dict[self.mode], self.pmt)
        if not ret == 1: raise Exception("CLNT_StartHorizontalStreaming Failed")
        
    def StopStreaming(self):
        ret = self.client.CLNT_StopHorizontalStreaming()
        if not ret == 1: raise Exception("CLNT_StopHorizontalStreaming Failed")
        #TODO: check glicth && video running

# unittest is problematic under mono, for some reason
# import unittest

class TestClient(object):
    def test_calls_to_dll(self):
        c = CerberusClient("http://fruch:80/test", 1234, 1234, 601, 602, )
        print c.StartStreaming()
        print c.StopStreaming()

if __name__ == "__main__":
    TestClient().test_calls_to_dll()



