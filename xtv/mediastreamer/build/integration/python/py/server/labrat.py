from xml.sax.saxutils import escape

class LabratGenerator(object):

    def __init__(self, comment=""):
        params = dict(comment=escape(comment))
        self.output='''
<?xml version="1.0" encoding="us-ascii"?>
<LrsData Ver="" ReqTokens="" Comment="{comment}">
        '''.format(**params)
    def getOutput(self):
        self.output += '''
</LrsData>
        '''
        return self.output
    
    def MslSwitchToPVRState(self):
        self.output += '''
  <LrsTable>
    <Name>MslSwitchToPVRState.lrs</Name>
    <FullName>..\Regression\MslSwitchToPVRState.lrs</FullName>
    <RunOnPlatforms IsProjectChange="False">All</RunOnPlatforms>
    <CommentsText />
    <Iterator>1</Iterator>
    <FailureHandle>True</FailureHandle>
    <NumberOfInParameters>0</NumberOfInParameters>
    <NumberOfOutParameters>0</NumberOfOutParameters>
    <NumberOfContextParameters>0</NumberOfContextParameters>
  </LrsTable>
        '''

    def CL_MslSwitchToPvrState(self, client="CL"):
        params = dict(client=client)
        self.output += '''
  <LrsTable>
    <Name>{client}_MslSwitchToPvrState.lrs</Name>
    <FullName>..\UPC_Network\{client}_MslSwitchToPvrState.lrs</FullName>
    <RunOnPlatforms IsProjectChange="False">All</RunOnPlatforms>
    <CommentsText />
    <Iterator>1</Iterator>
    <FailureHandle>True</FailureHandle>
    <NumberOfInParameters>0</NumberOfInParameters>
    <NumberOfOutParameters>0</NumberOfOutParameters>
    <NumberOfContextParameters>0</NumberOfContextParameters>
  </LrsTable>
        '''.format(**params)

    def MslSimMock_SetSfmParams(self):
        self.output += '''
  <LrsTable>
    <Name>MslSimMock_SetSfmParams.lrt</Name>
    <FullName>..\Common\MslSimMock_SetSfmParams.lrt</FullName>
    <RunOnPlatforms IsProjectChange="False">All</RunOnPlatforms>
    <CommentsText />
    <Iterator>1</Iterator>
    <FailureHandle>True</FailureHandle>
    <NumberOfInParameters>2</NumberOfInParameters>
    <InParameter1Name>Active.Input</InParameter1Name>
    <InParameter1XML>
      <Param Name="Active" Type="uint32_t" Len="1" InOut="IN" Union="FALSE" Callback="" CSharpType="uint" Value="1" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="DEC" Enum="" />
    </InParameter1XML>
    <InParameter2Name>PMT_Pid.Input</InParameter2Name>
    <InParameter2XML>
      <Param Name="PMT_Pid" Type="uint16_t" Len="1" InOut="IN" Union="FALSE" Callback="" CSharpType="ushort" Value="0x66" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </InParameter2XML>
    <NumberOfOutParameters>0</NumberOfOutParameters>
    <NumberOfContextParameters>0</NumberOfContextParameters>
  </LrsTable>
        '''

    def GenericLiveNetStart(self, name, service, cm_id, client=None):
        if client:
            client = "_" + client
        else:
            client = ""
        params = dict(name=name, service=service, cm_id=cm_id, client=client)
        self.output += '''
  <LrsTable>
    <Name>GenericLiveNetStart{client}.lrs</Name>
    <FullName>..\UPC_Network\GenericLiveNetStart{client}.lrs</FullName>
    <RunOnPlatforms IsProjectChange="False">All</RunOnPlatforms>
    <CommentsText />
    <Iterator>1</Iterator>
    <FailureHandle>False</FailureHandle>
    <NumberOfInParameters>3</NumberOfInParameters>
    <InParameter1Name>cmId.Input</InParameter1Name>
    <InParameter1XML>
      <Param Name="cmId" Type="uint32_t" Len="1" InOut="IN" Union="FALSE" Callback="" CSharpType="uint" Value="{cm_id}" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </InParameter1XML>
    <InParameter2Name>serviceId.Input</InParameter2Name>
    <InParameter2XML>
      <Param Name="serviceId" Type="MSL_SRV_STREAM_SVL" Len="1" InOut="IN" Union="FALSE" Callback="" CSharpType="int" Value="{service}" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="DEC" Enum="MSL_SRV_STREAM_SVL" />
    </InParameter2XML>
    <InParameter3Name>job_name.Input</InParameter3Name>
    <InParameter3XML>
      <Param Name="job_name" Type="char*" Len="30" InOut="IN" Union="FALSE" Callback="" CSharpType="sbyte" Value="&quot;{name}&quot;" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="ASCII" Enum="" />
    </InParameter3XML>
    <NumberOfOutParameters>10</NumberOfOutParameters>
    <OutParameter1Name>mcmSessionHandleGW.Output</OutParameter1Name>
    <OutParameter1XML>
      <Param Name="mcmSessionHandleGW" Type="MCM_MEDIACONN_SESSION*" Len="1" InOut="OUT" Union="FALSE" Callback="" CSharpType="uint" Value="" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="{name}_mcmSessionHandleGW.Local" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </OutParameter1XML>
    <OutParameter2Name>mcmSessionHandleCL.Output</OutParameter2Name>
    <OutParameter2XML>
      <Param Name="mcmSessionHandleCL" Type="MCM_MEDIACONN_SESSION*" Len="1" InOut="OUT" Union="FALSE" Callback="" CSharpType="uint" Value="" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="{name}_mcmSessionHandleCL.Local" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </OutParameter2XML>
    <OutParameter3Name>destLocatorGW.Output</OutParameter3Name>
    <OutParameter3XML>
      <Param Name="destLocatorGW" Type="SYSTEMLOCATOR_Handle*" Len="1" InOut="OUT" Union="FALSE" Callback="" CSharpType="uint" Value="" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="{name}_destLocatorGW.Local" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </OutParameter3XML>
    <OutParameter4Name>srcLocatorGW.Output</OutParameter4Name>
    <OutParameter4XML>
      <Param Name="srcLocatorGW" Type="SYSTEMLOCATOR_Handle*" Len="1" InOut="OUT" Union="FALSE" Callback="" CSharpType="uint" Value="" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="{name}_srcLocatorGW.Local" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </OutParameter4XML>
    <OutParameter5Name>vfileLocatorCL.Output</OutParameter5Name>
    <OutParameter5XML>
      <Param Name="vfileLocatorCL" Type="SYSTEMLOCATOR_Handle*" Len="1" InOut="OUT" Union="FALSE" Callback="" CSharpType="uint" Value="" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="{name}_vfileLocatorCL.Local" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </OutParameter5XML>
    <OutParameter6Name>destLocatorCL.Output</OutParameter6Name>
    <OutParameter6XML>
      <Param Name="destLocatorCL" Type="SYSTEMLOCATOR_Handle*" Len="1" InOut="OUT" Union="FALSE" Callback="" CSharpType="uint" Value="" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="{name}_destLocatorCL.Local" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </OutParameter6XML>
    <OutParameter7Name>mdmHandleGW.Output</OutParameter7Name>
    <OutParameter7XML>
      <Param Name="mdmHandleGW" Type="uint32_t*" Len="1" InOut="OUT" Union="FALSE" Callback="" CSharpType="uint" Value="" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="{name}_mdmHandleGW.Local" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </OutParameter7XML>
    <OutParameter8Name>mcmHandleGW.Output</OutParameter8Name>
    <OutParameter8XML>
      <Param Name="mcmHandleGW" Type="MCM_MEDIACONN_HANDLE*" Len="1" InOut="OUT" Union="FALSE" Callback="" CSharpType="uint" Value="" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="{name}_mcmHandleGW.Local" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </OutParameter8XML>
    <OutParameter9Name>mcmHandleCL.Output</OutParameter9Name>
    <OutParameter9XML>
      <Param Name="mcmHandleCL" Type="MCM_MEDIACONN_HANDLE*" Len="1" InOut="OUT" Union="FALSE" Callback="" CSharpType="uint" Value="" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="{name}_mcmHandleCL.Local" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </OutParameter9XML>
    <OutParameter10Name>mdmHandleCL.Output</OutParameter10Name>
    <OutParameter10XML>
      <Param Name="mdmHandleCL" Type="uint32_t*" Len="1" InOut="OUT" Union="FALSE" Callback="" CSharpType="uint" Value="" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="{name}_mdmHandleCL.Local" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </OutParameter10XML>
    <NumberOfContextParameters>0</NumberOfContextParameters>
  </LrsTable>
        '''.format(**params)

    def GenericLiveNetStop(self, name, client=None):
        if client:
            client = "_" + client
        else:
            client = ""
        params = dict(name=name, client=client)
        self.output += '''
  <LrsTable>
    <Name>GenericLiveNetStop{client}.lrs</Name>
    <FullName>..\UPC_Network\GenericLiveNetStop{client}.lrs</FullName>
    <RunOnPlatforms IsProjectChange="False">All</RunOnPlatforms>
    <CommentsText />
    <Iterator>1</Iterator>
    <FailureHandle>False</FailureHandle>
    <NumberOfInParameters>11</NumberOfInParameters>
    <InParameter1Name>mcmHandleGW.Input</InParameter1Name>
    <InParameter1XML>
      <Param Name="mcmHandleGW" Type="MCM_MEDIACONN_HANDLE" Len="1" InOut="IN" Union="FALSE" Callback="" CSharpType="uint" Value="{name}_mcmHandleGW" ExpectedValue="" IsExpGetRef="" IsGetRef="{name}_mcmHandleGW.Local" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </InParameter1XML>
    <InParameter2Name>mcmHandleCL.Input</InParameter2Name>
    <InParameter2XML>
      <Param Name="mcmHandleCL" Type="MCM_MEDIACONN_HANDLE" Len="1" InOut="IN" Union="FALSE" Callback="" CSharpType="uint" Value="{name}_mcmHandleCL" ExpectedValue="" IsExpGetRef="" IsGetRef="{name}_mcmHandleCL.Local" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </InParameter2XML>
    <InParameter3Name>srcLocatorGW.Input</InParameter3Name>
    <InParameter3XML>
      <Param Name="srcLocatorGW" Type="SYSTEMLOCATOR_Handle" Len="1" InOut="IN" Union="FALSE" Callback="" CSharpType="uint" Value="{name}_srcLocatorGW" ExpectedValue="" IsExpGetRef="" IsGetRef="{name}_srcLocatorGW.Local" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="DEC" Enum="" />
    </InParameter3XML>
    <InParameter4Name>mdmHandleGW.Input</InParameter4Name>
    <InParameter4XML>
      <Param Name="mdmHandleGW" Type="uint32_t" Len="1" InOut="IN" Union="FALSE" Callback="" CSharpType="uint" Value="{name}_mdmHandleGW" ExpectedValue="" IsExpGetRef="" IsGetRef="{name}_mdmHandleGW.Local" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </InParameter4XML>
    <InParameter5Name>destLocatorGW.Input</InParameter5Name>
    <InParameter5XML>
      <Param Name="destLocatorGW" Type="SYSTEMLOCATOR_Handle" Len="1" InOut="IN" Union="FALSE" Callback="" CSharpType="uint" Value="{name}_destLocatorGW" ExpectedValue="" IsExpGetRef="" IsGetRef="{name}_destLocatorGW.Local" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="DEC" Enum="" />
    </InParameter5XML>
    <InParameter6Name>job_name.Input</InParameter6Name>
    <InParameter6XML>
      <Param Name="job_name" Type="char*" Len="30" InOut="IN" Union="FALSE" Callback="" CSharpType="sbyte" Value="{name}_job_name" ExpectedValue="" IsExpGetRef="" IsGetRef="{name}_job_name.Input" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="ASCII" Enum="" />
    </InParameter6XML>
    <InParameter7Name>mdmHandleCL.Input</InParameter7Name>
    <InParameter7XML>
      <Param Name="mdmHandleCL" Type="uint32_t" Len="1" InOut="IN" Union="FALSE" Callback="" CSharpType="uint" Value="{name}_mdmHandleCL" ExpectedValue="" IsExpGetRef="" IsGetRef="{name}_mdmHandleCL.Local" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </InParameter7XML>
    <InParameter8Name>mcmSessionHandleGW.Input</InParameter8Name>
    <InParameter8XML>
      <Param Name="mcmSessionHandleGW" Type="MCM_MEDIACONN_SESSION" Len="1" InOut="IN" Union="FALSE" Callback="" CSharpType="uint" Value="{name}_mcmSessionHandleGW" ExpectedValue="" IsExpGetRef="" IsGetRef="{name}_mcmSessionHandleGW.Local" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </InParameter8XML>
    <InParameter9Name>mcmSessionHandleCL.Input</InParameter9Name>
    <InParameter9XML>
      <Param Name="mcmSessionHandleCL" Type="MCM_MEDIACONN_SESSION" Len="1" InOut="IN" Union="FALSE" Callback="" CSharpType="uint" Value="{name}_mcmSessionHandleCL" ExpectedValue="" IsExpGetRef="" IsGetRef="{name}_mcmSessionHandleCL.Local" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </InParameter9XML>
    <InParameter10Name>srcLocatorCL.Input</InParameter10Name>
    <InParameter10XML>
      <Param Name="srcLocatorCL" Type="SYSTEMLOCATOR_Handle" Len="1" InOut="IN" Union="FALSE" Callback="" CSharpType="uint" Value="{name}_vfileLocatorCL" ExpectedValue="" IsExpGetRef="" IsGetRef="{name}_vfileLocatorCL.Local" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </InParameter10XML>
    <InParameter11Name>destLocatorCL.Input</InParameter11Name>
    <InParameter11XML>
      <Param Name="destLocatorCL" Type="SYSTEMLOCATOR_Handle" Len="1" InOut="IN" Union="FALSE" Callback="" CSharpType="uint" Value="{name}_destLocatorCL" ExpectedValue="" IsExpGetRef="" IsGetRef="{name}_destLocatorCL.Local" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </InParameter11XML>
    <NumberOfOutParameters>0</NumberOfOutParameters>
    <NumberOfContextParameters>0</NumberOfContextParameters>
  </LrsTable>
        '''.format(**params)
    def Sleep(self, time):
        params = dict(time=time)
        self.output += '''
  <LrsTable>
    <Name>Sleep.lrt</Name>
    <FullName>..\Sleep.lrt</FullName>
    <RunOnPlatforms IsProjectChange="False">All</RunOnPlatforms>
    <CommentsText />
    <Iterator>1</Iterator>
    <FailureHandle>True</FailureHandle>
    <NumberOfInParameters>1</NumberOfInParameters>
    <InParameter1Name>msec.Input</InParameter1Name>
    <InParameter1XML>
      <Param Name="msec" Type="unsigned long" Len="1" InOut="IN" Union="FALSE" Callback="" CSharpType="uint" Value="{time}" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="DEC" Enum="" />
    </InParameter1XML>
    <NumberOfOutParameters>0</NumberOfOutParameters>
    <NumberOfContextParameters>0</NumberOfContextParameters>
  </LrsTable>
        '''.format(**params)

    def GenericRecordingStart(self, name, service):
        params = dict(name=name, service=service)
        self.output += '''
  <LrsTable>
    <Name>GenericRecordingStart.lrs</Name>
    <FullName>..\Regression\GenericRecordingStart.lrs</FullName>
    <RunOnPlatforms IsProjectChange="False">All</RunOnPlatforms>
    <CommentsText />
    <Iterator>1</Iterator>
    <FailureHandle>True</FailureHandle>
    <NumberOfInParameters>3</NumberOfInParameters>
    <InParameter1Name>serviceId.Input</InParameter1Name>
    <InParameter1XML>
      <Param Name="serviceId" Type="MSL_SRV_STREAM_SVL" Len="1" InOut="IN" Union="FALSE" Callback="" CSharpType="int" Value="{service}" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="DEC" Enum="MSL_SRV_STREAM_SVL" />
    </InParameter1XML>
    <InParameter2Name>jobname.Input</InParameter2Name>
    <InParameter2XML>
      <Param Name="jobname" Type="char*" Len="30" InOut="IN" Union="FALSE" Callback="" CSharpType="sbyte" Value="&quot;{name}&quot;" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="ASCII" Enum="" />
    </InParameter2XML>
    <InParameter3Name>fileName.Input</InParameter3Name>
    <InParameter3XML>
      <Param Name="fileName" Type="char*" Len="30" InOut="IN" Union="FALSE" Callback="" CSharpType="sbyte" Value="&quot;{name}_mpeg2&quot;" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="ASCII" Enum="" />
    </InParameter3XML>
    <NumberOfOutParameters>8</NumberOfOutParameters>
    <OutParameter1Name>mcmSession.Output</OutParameter1Name>
    <OutParameter1XML>
      <Param Name="mcmSession" Type="MCM_MEDIACONN_SESSION*" Len="1" InOut="OUT" Union="FALSE" Callback="" CSharpType="uint" Value="" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="{name}_McmSessionHandle.Local" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </OutParameter1XML>
    <OutParameter2Name>shrecHandle.Output</OutParameter2Name>
    <OutParameter2XML>
      <Param Name="shrecHandle" Type="MSM_MFS_SHREC_HANDLE*" Len="1" InOut="OUT" Union="FALSE" Callback="" CSharpType="uint" Value="" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="{name}_shrecHandle.Local" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </OutParameter2XML>
    <OutParameter3Name>shrecLocator.Output</OutParameter3Name>
    <OutParameter3XML>
      <Param Name="shrecLocator" Type="SYSTEMLOCATOR_Handle*" Len="1" InOut="OUT" Union="FALSE" Callback="" CSharpType="uint" Value="" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="{name}_shrecLocator.Local" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </OutParameter3XML>
    <OutParameter4Name>sourceLocator.Output</OutParameter4Name>
    <OutParameter4XML>
      <Param Name="sourceLocator" Type="SYSTEMLOCATOR_Handle*" Len="1" InOut="OUT" Union="FALSE" Callback="" CSharpType="uint" Value="" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="{name}_RecSourceLocator.Local" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </OutParameter4XML>
    <OutParameter5Name>mdmHandle.Output</OutParameter5Name>
    <OutParameter5XML>
      <Param Name="mdmHandle" Type="uint32_t*" Len="1" InOut="OUT" Union="FALSE" Callback="" CSharpType="uint" Value="" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="{name}_RecMdmHandle.Local" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </OutParameter5XML>
    <OutParameter6Name>mcmHandle.Output</OutParameter6Name>
    <OutParameter6XML>
      <Param Name="mcmHandle" Type="MCM_MEDIACONN_HANDLE*" Len="1" InOut="OUT" Union="FALSE" Callback="" CSharpType="uint" Value="" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="{name}_RecMcmHandle.Local" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </OutParameter6XML>
    <OutParameter7Name>vfileHandle.Output</OutParameter7Name>
    <OutParameter7XML>
      <Param Name="vfileHandle" Type="MSM_MFS_VFILE_HANDLE*" Len="1" InOut="OUT" Union="FALSE" Callback="" CSharpType="uint" Value="" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="{name}_vfileHandle.Local" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </OutParameter7XML>
    <OutParameter8Name>vfileLocator.Output</OutParameter8Name>
    <OutParameter8XML>
      <Param Name="vfileLocator" Type="SYSTEMLOCATOR_Handle*" Len="1" InOut="OUT" Union="FALSE" Callback="" CSharpType="uint" Value="" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="{name}_vfileLocator.Local" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </OutParameter8XML>
    <NumberOfContextParameters>0</NumberOfContextParameters>
  </LrsTable>
        '''.format(**params)
    def GenericRecordingStop(self, name):
        params = dict(name=name)
        self.output += '''
  <LrsTable>
    <Name>GenericRecordingStop.lrs</Name>
    <FullName>..\Regression\GenericRecordingStop.lrs</FullName>
    <RunOnPlatforms IsProjectChange="False">All</RunOnPlatforms>
    <CommentsText />
    <Iterator>1</Iterator>
    <FailureHandle>True</FailureHandle>
    <NumberOfInParameters>7</NumberOfInParameters>
    <InParameter1Name>vfileHandle.Input</InParameter1Name>
    <InParameter1XML>
      <Param Name="vfileHandle" Type="MSM_MFS_VFILE_HANDLE" Len="1" InOut="IN" Union="FALSE" Callback="" CSharpType="uint" Value="{name}_vfileHandle" ExpectedValue="" IsExpGetRef="" IsGetRef="{name}_vfileHandle.Local" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </InParameter1XML>
    <InParameter2Name>mcmHandle.Input</InParameter2Name>
    <InParameter2XML>
      <Param Name="mcmHandle" Type="MCM_MEDIACONN_HANDLE" Len="1" InOut="IN" Union="FALSE" Callback="" CSharpType="uint" Value="{name}_RecMcmHandle" ExpectedValue="" IsExpGetRef="" IsGetRef="{name}_RecMcmHandle.Local" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </InParameter2XML>
    <InParameter3Name>mdmHandle.Input</InParameter3Name>
    <InParameter3XML>
      <Param Name="mdmHandle" Type="uint32_t" Len="1" InOut="IN" Union="FALSE" Callback="" CSharpType="uint" Value="{name}_RecMdmHandle" ExpectedValue="" IsExpGetRef="" IsGetRef="{name}_RecMdmHandle.Local" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </InParameter3XML>
    <InParameter4Name>sourceLocator.Input</InParameter4Name>
    <InParameter4XML>
      <Param Name="sourceLocator" Type="SYSTEMLOCATOR_Handle" Len="1" InOut="IN" Union="FALSE" Callback="" CSharpType="uint" Value="{name}_RecSourceLocator" ExpectedValue="" IsExpGetRef="" IsGetRef="{name}_RecSourceLocator.Local" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </InParameter4XML>
    <InParameter5Name>shrecHandle.Input</InParameter5Name>
    <InParameter5XML>
      <Param Name="shrecHandle" Type="MSM_MFS_SHREC_HANDLE" Len="1" InOut="IN" Union="FALSE" Callback="" CSharpType="uint" Value="{name}_shrecHandle" ExpectedValue="" IsExpGetRef="" IsGetRef="{name}_shrecHandle.Local" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </InParameter5XML>
    <InParameter6Name>jobname.Input</InParameter6Name>
    <InParameter6XML>
      <Param Name="jobname" Type="char*" Len="30" InOut="IN" Union="FALSE" Callback="" CSharpType="sbyte" Value="&quot;{name}&quot;" ExpectedValue="" IsExpGetRef="" IsGetRef="" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="ASCII" Enum="" />
    </InParameter6XML>
    <InParameter7Name>mcmSessionHandle.Input</InParameter7Name>
    <InParameter7XML>
      <Param Name="mcmSessionHandle" Type="MCM_MEDIACONN_SESSION" Len="1" InOut="IN" Union="FALSE" Callback="" CSharpType="uint" Value="{name}_McmSessionHandle" ExpectedValue="" IsExpGetRef="" IsGetRef="{name}_McmSessionHandle.Local" IsSetRef="" ChildSelected="FALSE" UnionIndex="-1" HandleInput="HEX" Enum="" />
    </InParameter7XML>
    <NumberOfOutParameters>0</NumberOfOutParameters>
    <NumberOfContextParameters>0</NumberOfContextParameters>
  </LrsTable>
        '''.format(**params)

import unittest

class TestLabRatGenerator(unittest.TestCase):
    def setUp(self):
        self.generator = LabratGenerator()
    def test_01_WriteLabRatTest(self):
        self.generator.GenericRecordingStart("rec1", "MSL.SERVICE_19")
        self.generator.GenericLiveNetStart("live1", "MSL.SS", "0x123456", "CL1")
        self.generator.Sleep("30000")
        self.generator.GenericLiveNetStop("live1", "CL1")
        self.generator.GenericRecordingStop("rec1")

        print self.generator.getOutput()
