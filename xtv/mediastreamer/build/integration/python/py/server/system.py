import os
import sys
import pushy
import mock
import inspect
import warnings
import unittest
import socket
import json
import __builtin__
import pprint
import time
import ConfigParser
import rpyc
from nose.plugins.skip import SkipTest

from .cerberus import CerberusServer

from qos_services import QosDevice

ROOT_PATH = os.path.join(os.path.dirname(__file__), "..")

sys.path.append(os.path.join(ROOT_PATH, 'site-packages'))

import logging
import logging.config
logging.config.fileConfig(os.path.join(ROOT_PATH, "logger.conf"))
logger = logging.getLogger("MSL")


class MSL_TEST_FAIL(Exception):
    ''' The Exception being raised when :func:MSL_ASSERT assertion is False '''
    pass

def extend_docstring(*sub):
    '''
    this decorator helps using the docstring of anther test
    
    def testA():
        """Test A description"""
        pass
        
    @extend_docstring(testA)    
    def testB():
        """{0}, Test B more details""" 
        pass
        
    >>> print testB.__doc__
    'Test A description, Test B more details'
    
    '''
    def dec(obj):
        docs = [i.__doc__ for i in sub]
        obj.__doc__ = obj.__doc__.format(*docs)
        return obj
    return dec
    
    
class MslTestCase(unittest.TestCase):
    ''' 
        Class that all PyMSL tests inherit from 
        
        It handles the calls :class:MslSystem to initate the connections to processes related to the test
        (i.e. CPEs/STB/Simulators).

        Should help minimize the boiler plate code needed for a writing a test.

        It also contain any common service see :func:MslTestCase.service_recording for example
        
    '''
    def setUp(self):
        # disable this until we'll figure how to cleanup after the monkeypatching better
        # enable logging of all calls to CPE
        #MslSystem.MonkeyPatch = True
        #MslSystem.SetCurrentTest(self)

        MslSystem.Start()

    def tearDown(self):
        MslSystem.Stop()

    def get_parameter(self, param_name, default=None):
        '''
            Gets a parameter that was pass in the command-line
            see :func:MslServer.setupTestParameters on how to do it.
    
            :param param_name the parameter passed in the command-line
            :param default what is returned when key wasn't pass in the command-line
        '''

        param = default
        try:
            param = MslSystem.TestParameters[param_name]
        except KeyError:
            pass
        return param

    def copy_method(self, src_cls, method_name, dst_cls):
        '''
            Clones a method from anther class, used for reuseing other test in a test
            
            ``self.copy_method(WP1386_Tests, "test_01_Channel_Channge", WP1222)``
    
            :param src_cls: Source class
            :param method_name: name of the method to copy
            :param dst_cls: Destnation class    
        '''

        fattr = getattr(src_cls, method_name)
        setattr(dst_cls, method_name, fattr.__func__)

    def step(self, *args, **kwargs):
        '''
            The defualt way to experss the current logical step of the test
            (that how it will look in the run report)
            
            :param action: Description of the action
            :param expected: (Optional) Description of the expected result 
        '''
        logger.info("STEP: [%s]", args[0])

    def c_call(self, *args, **kwargs):
        '''
            The defualt way we log call to the CPE
            :param func: Name of the function
            :param params: Parameters pass to the function
            :param time: Time taken for call to return
            :param ret_value: Return value from the call
        '''
        logger.info("CALL: [%s]", args[0])

    def service_recording(self, event_name="EventA", time_in_sec=60, service=None):
        ''' service for quickly doing a recording, returns a referance to the recording object (i.e. for calling thing like GetVfileEnd)
            
            TODO: check if recording exist before recording

            :param event_name: key used store the vfile locator in Msl DB
            :param time_in_sec: length of the recording in seconds
            :param service: the service number to record from
        '''
        from connections import RecordConnection # done here to avoid cyclic dependency

        if service is None: service = MSL_MASTER_SRV_1

        rec1 = RecordConnection("rec1", service)
        rec1.Prepare()
        rec1.StartVFile(event_name)
        rec1.Run()
        MslSystem.Wait(time_in_sec)
        #rec1.StopVFile(event_name)
        rec1.Stop()
        rec1.Destroy()
        
        return rec1

    def get_client_list(self):        
        '''
            Return the list of client based of the TARGET_NAME,
            TODO: check in config file (systemcommon.cfg) is it's define as required 
        '''
        gateway = MslSystem.Connect("GW")
        clients = []
        if 'UPGW_SAM0601' == gateway.target_name:
            clients = ["CL1", "CL2"]
        elif 'CGGW_ARR0101' ==  gateway.target_name:
            clients = ["CL1", "CL2", "CL3", "CL4"]
        else:
            MSL_ASSERT(False, "Requirment for this Target(%s) number of clients is unknown" % gateway.target_name)

        return clients

def formatCalledInfo():
    line = "".join(inspect.stack()[2][4]).strip()
    func = inspect.stack()[2][3]
    line_no = inspect.stack()[2][2]
    return "%s:%s - %s" % (func, line_no, line)


class AssertionWarning(UserWarning):
    pass

def assert_warn(message):
    warnings.warn(message, AssertionWarning, stacklevel=3)


def MSL_ASSERT(condition, msg=None):
    '''
        Assert "Macro" for the tests

        ``MslSystem.UnitTest == True``, it will issue a warning when condition is false, 
        otherwise it raises a MSL_TEST_FAIL.
        
        ``MSL_ASSERT(status == msl.MSL_SRV_STATUS_OK, "WaitForTime failed")``

        :param condition: expression to be evaluated
        :param msg: Message shown to in reporting
    '''
    if not condition:
        if MslSystem.UnitTest:
            assert_warn(msg)
        else:
            logger.error("%s %s" % (formatCalledInfo(), msg))
            raise MSL_TEST_FAIL("%s %s" % (formatCalledInfo(), msg))


''' a warning that will raise, when a avds session is failing,
TODO:think there's a need to split it to Audio/Video warnings'''
class AvdsWarning(UserWarning): pass
from msl_plugin import MslNosePlugin

def handleAvdsWarnings(warning_list):
    message = ""
    count = 0
    for warn in warning_list:
        if warn.category == AvdsWarning:
            count += 1
            logger.warning(str(warn))
    if count > 0:
        raise MSL_AVDS_FAIL("%d AVDS error found" % count)

MslNosePlugin.addWarningHandler(handleAvdsWarnings)

BackgroundTasks = []


class MslServer(object):
    '''
        Object that handle the connection to one CPE target
    '''
    connections = None
    State = None

    def __init__(self, name, hostname, port, internal_hostname=None):
        '''
            Initilize the MslServer

            :param name: the name of this server connection (i.e. "GW", "CL1")
            :param hostname: the hostname / ip to connect to (i.e. "10.63.116.70")
            :param port: the port to connect to (i.e. default for pusy 10101)
            :param internal_hostname: hostname used for comunicate between gateway and clients
                                      when working under OpenRG/Docsis, it would be diffrent 
                                      from host name, if not spcified, default to `hostname`
        '''
        self.name = name
        self.hostname = hostname
        self.port = port
        if internal_hostname:
            self.internal_hostname = internal_hostname
        else:
            self.internal_hostname = self.hostname

    def Connect(self):
        if MslSystem.UnitTest:
            self.connection = mock.Mock()
            self.connections = dict(MSL=self._setup_mock("MSL"))
            return
        if not (self.hostname is None or self.hostname == ""):
            self.connection = rpyc.classic.connect(self.hostname, self.port)
            #self.connection.execute("import msl_services; reload(msl_services)")
            self.connections = dict(MSL=self.connection.modules.msl_services)
            self.bgsrv = rpyc.BgServingThread(self.connection)
        else:
            # config.json always defines GW, CL1, and CL2; but they might not have hostnames
            raise Exception('No host defined')
# We'll use our own exception; there was too much overlap from socket.err etc. Plus this is the right thing to do
#            raise socket.herror

    def StartUp(self):
        msl = self.connections["MSL"]

        status, self.SessionHandle = msl.CONN_OpenSession()
        MSL_ASSERT(status == msl.MSL_SRV_STATUS_OK, "CONN_OpenSession 0x%X" % status)

    def CleanUp(self):
        msl = self.connections["MSL"]
        if self.SessionHandle:
            status = msl.CONN_CloseSession(self.SessionHandle)
            MSL_ASSERT(status == msl.MSL_SRV_STATUS_OK, "CONN_CloseSession failed 0x%X" % status)
            self.SessionHandle = None
        if not MslSystem.UnitTest:
            self.bgsrv.stop()

    def CI_Test_Start(self):
        msl = self.connections["MSL"]
        msl.CI_HEARTBEAT_Start(30)

    def CI_Test_Stop(self):
        msl = self.connections["MSL"]
        msl.CI_HEARTBEAT_Stop()
        fo = self.connection.builtin.open("/host/exit_requested.testdone.txt", "w")
        fo.write("Test completed")
        fo.close()
        # Kill other processes (TODO: read this from sysinit.cfg) to create gcov files, if needed
        self.connection.modules.os.system("killall CA_Process")
        self.connection.modules.os.system("killall APP_Process")
        #print the marker for endtest for CI
        msl.UTIL_PrintString("ABZZ99CD12")
        msl.UTIL_Exit(0)

    def _setup_mock(self, name):
        ret = None
        m = mock.Mock(name=name)
        m.__name__ = name
        if name == "MSL":
            m.CONN_OpenSession.return_value = 0, 1
            m.VGC_DEFAULT_AUTHENTICATION_URL_TYPE =1
            m.CONN_CloseSession.return_value = 0
            m.BEM_CreateDestLocator.return_value = 0, 2
            m.MFS_CloneVfileByLocator.return_value = 0, 1, 2
            m.MFS_OpenVfile.return_value = 0,1
            m.MFS_GetShrec.return_value = 0,1
            m.MFS_GetShrecState.return_value = 0,1
            m.CONN_RECORD_GetVfileLoc.return_value = 0, 1
            m.MDM_QueryConcurrency.return_value = 0, 1
            m.CONN_PLAY_Create.return_value = 0, 1
            m.CONN_PLAY_WaitForSpeed.return_value = 0, 1000
            m.CONN_PLAY_WaitForPosition.return_value = 0, 1
            m.CONN_PLAY_WaitForCASIHack.return_value = 0, 1
            m.CONN_PLAY_WaitForMso.return_value = 0, 1
            m.UTIL_ValidateSystemObject.return_value = 0, 1
            m.CONN_PLAY_WaitForState.return_value = 0, 1
            m.MFS_StartShrecRecording.return_value = 0, 1, 2
            m.STREAM_CreateLocatorByServiceId.return_value = 0, 1
            m.STREAM_GetBroadcasterConfigurationByServiceId.return_value = 0, 1, 2, 3
            m.STREAM_CreateMsoByServiceId.return_value = 0, 1
            m.CONN_RECORD_Create.return_value = 0, 1
            m.CONN_RECORD_Create_Ex.return_value = 0, 1
            m.UTIL_TuneToService.return_value = 0, 1
            m.CONN_RECORD_WaitForMso.return_value = 0, 1
            m.CONN_RECORD_WaitForState.return_value = 0, 1
            m.MFS_CreateVfile.return_value = 0, 1, 2
            m.CONN_RECORD_WaitForState.return_value = 0, 1
            m.CONN_LIVE_Create.return_value = 0, 1
            m.CONN_LIVE_WaitForMso.return_value = 0, 1
            m.STREAM_SciSelectAudioForPlayback.return_value = 0, 1
            m.CONN_LIVE_WaitForState.return_value = 0, 1
            m.CONN_PLAY_CreateNetworkDestLocator.return_value = 0, 1
            m.CONN_PLAY_CreateNetworkSrcLocator.return_value = 0, 1
            m.CONN_LIVE_Create_Ex.return_value = 0, 1
            m.CONN_RECORD_GetVfileServiceId.return_value = 0, 120
            m.CONN_SetMediaConnServiceId.return_value = 0
            m.MSM_MFS_CreateSmoothStreamingDownloadVFile.return_value = 0, 1
            m.MSM_MFS_Vfile_CreateLocator.return_value = 0, 1
            m.MSM_SP_GetExpectedSize.return_value = 0, 1
            m.MSM_SP_GetExpectedDuration.return_value = 0, 1
            
            m.CONN_PLAY_OpenIndexByMCMHandle.return_value = 0, 1
            m.GetPATDetails.return_value = 0, "PAT_STRING"
            m.GetPMTDetails.return_value = 0, "PMT_STRING"
            m.STREAM_CreateSCSIbySCI.return_value = 0, 1
            m.STREAM_ScsiAddBRIfromMSCI.return_value = 0, 1
            m.PARSE_PMT_CreatePSI.return_value = 0, 1
            m.CONN_PLAY_CreatePsiAndSetIt.return_value = 0, 1
            m.UTIL_GetIP.return_value = 0, "127.0.0.1"
            m.CONN_PLAY_Create_Ex.return_value = 0, 1
            m.SYSTEMOBJECT_EOCI_END_OF_CONTENT = 1
            m.SYSTEMOBJECT_EOCI_BEGINNING_OF_CONTENT = 2
            m.SYSTEMOBJECT_GetInteger.return_value = 0, m.SYSTEMOBJECT_EOCI_END_OF_CONTENT
            m.MSL_SRV_STATUS_OK = 0
            m.MSL_SRV_STATUS_NOT_OK = 1
            m.SIM_DELIVERY_STATUS_OK = 0
            m.SIM_DEVICEMAN_STATUS_OK = 0
            m.SYSTEMLOCATOR_STATUS_OK = 0
            m.CONN_PLAY_MsoSelectAudio.return_value = 0, 1
            m.MFS_AppendVfile.return_value = 0, 1
            m.MSM_SRV_MFS_CreateVfileLocator.return_value = 0, 1
            m.CONN_RECORD_CreateDummyAssignmentHandle.return_value = 0, 1
            m.CONN_RECORD_SetAssignmentListener.return_value = 0, 1
            m.STREAM_CreateSCSIbyMso.return_value = 0, 1
            m.STREAM_CreateABRSrcLocator.return_value = 0, 1
            m.SYSTEMOBJECT_Create.return_value = 0, 1
            m.SYSTEMOBJECT_SetInteger.return_value = 0, 1
            m.SYSTEMOBJECT_GetByteArray.return_value = 0, "BYTE_STRING"
            m.MFS_GetCloneShrecByVfileLocator.return_value = 0, 1
            m.MFS_AppendShrec.return_value = 0, 1
            m.CONN_PLAY_CreateURILocator.return_value = 0, 1
            m.CONN_RECORD_GetVfileServiceId.return_value = 0, 1
            m.CONN_LIVE_SetMso.return_value = 0
            m.CONN_PLAY_SetMso.return_value = 0
            m.CONN_RECORD_SetMso.return_value = 0

            m.STREAM_GetDsiObjectTypeByServiceId.return_value = 0, 1
            m.MFS_GetCloneShrecByVfileLocator.return_value = 0, 1
            m.MFS_AppendShrec.return_value = 0, 1

            m.VGDRM_CreateDRMIObject.return_value = 0, 1
            m.VGDRM_GetDrmsiFromCASI.return_value = 0, 1
            m.VGDRM_GetLicenseIdentifier.return_value = 0, 1
            m.VGDRM_UpdateIdentifierInDrmi.return_value = 0, 1
            m.VGDRM_RetrieveAndSetLicenseIdAndBlob.return_value = 0, 1
            m.VGDRM_RetrieveAndSetLicenseIdAndBlob_Append.return_value = 0, 1
            m.VGDRM_GetDRMVars.return_value = 0, b'\x61\x62\x00\x31', b'\x63\x64'
            m.VGDRM_SetDRMVars.return_value = 0, 1
            m.VGDRM_PrintDRMStatus.return_value = 0, 1

            m.SYSINIT_SetActivityState.return_value = 0
            m.SYSINIT_WaitForActivityState.return_value = 0
            
            m.SYSTEMLOCATOR_CreateEmpty.return_value = 0, 1
            m.SYSTEMOBJECT_Create.return_value = 0, 1
            m.SYSTEMOBJECT_Create.return_value = 0, 1
            m.SP_GetSharedPlannerServerPort.return_value = 0, 1
            m.SP_WaitForNetwork.return_value = 0 , 1 ,2 , "aafsdf", "sdfdsf"            

            m.ACQ_OpenSession.return_value = 0, 1
            m.MFS_CreateBdlVFileLocator.return_value = 0, 1, 2
            m.SYSTEMOBJECT_DRMI_SESSION_IDENTIFIER_ID_DEFAULT_TYPE = "MSL_TYPE"
            m.MSM_VFILE_POSITION_offset_get.return_value = 30000
            m.MSM_POSITION_abs_bytes_get.return_value = 3000
            #m.MSM_POSITION_vfile_offse.return_value = 123

            m.STREAM_CreateSCSIbyMSCI.return_value = 0, 2

            m.MSM_IMPORT_GetIndexPath.return_value = 0, 1
            m.MSM_IMPORT_OpenSession.return_value = 0, 1
            sys.modules["_msl_services"] = m
            import msl_services
            #reload(msl_services)
            ret = msl_services
        return ret


class MslSystem(object):
    '''
        A Signalton class that handles the connection to the targets,
        and all the non related to media connection abstraction.

        (i.e. Activity States, Network Disconnect, CI Heartbeat, and etc.)
    '''        

    TestParameters = {}
    # TODO: add the API for changing activity modes
    SessionHandle = None
    # read this from configuration file in Start
    servers = dict()

    RecordingPartition = "RECORDING"
    VFilesDB = "regre.db"

    UnitTest = False
    MonkeyPatch = False

    @classmethod
    def Start(cls):
        cls.servers = json.load(open(os.path.join(ROOT_PATH, 'config.json')))

        #by default connection to Gateway, and add connection to global
        #__builtin__.MSL = 
        msl = MslSystem.Connect("GW")
        for key, value in msl.__dict__.items():
            #TODO: better condition for this
            excpection_list = ["MSL_MASTER_SRV", "SYSTEMJOB_TYPE_", "MCM_MEDIACONN_TYPE_", "MSM_REF_", "MSM_UNIT_"]
            if any([prefix in key for prefix in excpection_list]):
                __builtin__.__dict__[key] = value

        cls.SessionHandle = cls.servers["GW"]["server"].SessionHandle
        qos_config = cls.servers.get("QOS", None)
        if qos_config and not cls.UnitTest:
            cls.qos = QosDevice(qos_config["hostname"], qos_config["port"] )
        else:
            cls.qos = mock.Mock(name="QOS")
            
    @classmethod
    def Stop(cls):
        for key, entry in cls.servers.items():
            server = entry.get('server', None)
            if server:
                server.CleanUp()

        cls.SessionHandle = None
        global BackgroundTasks
        for task in BackgroundTasks:
            task.stop()
        del BackgroundTasks[:]
        BackgroundTasks = []
        
        if cls.qos:
            cls.qos.set_default()
    
    @classmethod
    def SetCurrentTest(cls, test):
        ''' Save the current this instance, so we could accsess it's attributes 
        
        :param test: test instance
        '''
        cls.current_test = test

    @classmethod
    def CI_Test_Start(cls):
        for key, entry in cls.servers.items():
            server = entry.get('server', None)
            if server:
                server.CI_Test_Start()

    @classmethod
    def CI_Test_Stop(cls):
        for key, entry in cls.servers.items():
            server = entry.get('server', None)
            if server:
                server.CI_Test_Stop()

    @classmethod
    def getSessionHandle(cls, name=None):
        if name:
            entry = cls.servers[name]
            server = entry.get('server', None)
            return server.SessionHandle
        else:
            return cls.SessionHandle

    @classmethod
    def Wait(cls, t):
        if cls.UnitTest:
            return
        logger.info("--- MSL Waiting for %0.3f seconds ----" % t)
        time.sleep(t)

    @classmethod
    def Connect(cls, name, module="MSL"):
        entry = cls.servers[name]
        server = entry.get('server', None)
        server_type = entry.get('type', "MSL")
        if server is None:
            if server_type == "MSL":
                server_class = MslServer
            elif server_type == "Cerberus":
                server_class = CerberusServer
            else:
                raise TypeError("No such server type %s" % server_type)
            server = server_class(name, entry['hostname'], entry['port'], entry.get('internal_hostname', None) )
            server.Connect()
        server.StartUp()
        if MslSystem.MonkeyPatch:
            add_decorators_to_module(server.connections[module], name)
        cls.servers[name]['server'] = server
        return server.connections[module]

    @classmethod
    def SetActivityState(cls, state, name="GW"):
        '''
        Change the SYS_INIT Activity State

        :param state: (string) state to move to (ex. "PVR")
        :param name: (string) target of the call, default to "GW"
        '''
        msl = cls.servers[name]["server"].connections["MSL"]
        map_activities = dict(
            ACTIVE = msl.SYSINIT_API_ActivityStateRequestActive,
            PVR = msl.SYSINIT_API_ActivityStateRequestPVR,
            STANDBY = msl.SYSINIT_API_ActivityStateRequestStandby,
            SHUTDOWN = msl.SYSINIT_API_ActivityStateRequestShutdown,
            RESTART = msl.SYSINIT_API_ActivityStateRequestRestart,
            CLEANUP = msl.SYSINIT_API_ActivityStateRequestRestartWithCleanup,
            #TODO: fix this and add new passives whe needed
            #PASSIVE = msl.SYSINIT_API_ActivityStateRequestPassiveStandby,
        )
        status = msl.SYSINIT_SetActivityState(map_activities[state])
        MSL_ASSERT(status == msl.MSL_SRV_STATUS_OK, "SYSINIT_SetActivityState 0x%X" % status)

        
    @classmethod
    def setupTestParameters(cls, command_line_args):
        '''
        execute the params passed to command-line to append test parameters
        i.e. '--params "t['service']=10"
        '''
        t = {}
        args_out = []
        for i, arg in enumerate(command_line_args):
            if "--params" in arg:
                exec command_line_args[i].replace("--params ", "") in globals(), locals()
                #command_line_args.pop(i+1)
            else:
                args_out.append(arg)

        cls.TestParameters = t
        return args_out

    @classmethod
    def NetworkDisconnect(cls, src, dst, port=None, name="GW"):
        return cls.qos.apply_disconnect(str(cls.servers[src]['hostname']), str(cls.servers[dst]['hostname']))
        '''
        msl = cls.servers[name]["server"].connections["MSL"]

        print cls.servers[src]['hostname'], cls.servers[dst]['hostname']
        params = msl.MSL_QOS_PARAMS()
        params.ip_src = str(cls.servers[src]['hostname'])
        params.ip_dst = str(cls.servers[dst]['hostname'])
        params.port_dst = msl.MSL_SRV_QOS_ANY_PORT
        status = msl.QOS_Disconnect(params)
        MSL_ASSERT(status==msl.MSL_SRV_STATUS_OK, "QOS_Disconnect failed")
        del params
        '''

    @classmethod
    def NetworkDisconnectDMS(cls, src, dst, port=None, name="GW"):
        msl = cls.servers[name]["server"].connections["MSL"]

        print cls.servers[src]['hostname'], cls.servers[dst]['hostname']
        status = msl.DMS_NETWORK_BlockTraffic(str(cls.servers[src]['hostname']), str(cls.servers[dst]['hostname']), 0 , 0, 1, 1)
#        MSL_ASSERT(status==msl.MSL_SRV_STATUS_OK, "DMS_NETWORK_BlockTraffic failed")

    @classmethod
    def NetworkResetDMS(cls, name="GW"):
        msl = cls.servers[name]["server"].connections["MSL"]

        status = msl.DMS_NETWORK_ClearTrafficControl()
#        MSL_ASSERT(status==msl.MSL_SRV_STATUS_OK, "DMS_NETWORK_BlockTraffic failed")

    @classmethod
    def NetworkBandwidthLimit(cls, src, dst, port=None, protocol="TCP", limit_kbps="20", name="GW"):
        print cls.servers[src]['hostname'], cls.servers[dst]['hostname']
        
        if protocol == "TCP":
            return cls.qos.apply_tcp_limit(limit_kbps, str(cls.servers[src]['hostname']), str(cls.servers[dst]['hostname']))
        elif protocol == "UDP":
            #TODO: Not supported 
            raise MSL_TEST_FAIL("UDP Not Supported yet in qos_services")
        else:
            raise MSL_TEST_FAIL("unsupportted protocol=[]%s" % protocol)

    @classmethod
    def NetworkPacketDelay(cls, src, dst, port=None, delay_in_milisec="20", name="GW"):
        msl = cls.servers[name]["server"].connections["MSL"]

        print cls.servers[src]['hostname'], cls.servers[dst]['hostname']
        params = msl.MSL_QOS_PARAMS()
        params.ip_src = str(cls.servers[src]['hostname'])
        params.ip_dst = str(cls.servers[dst]['hostname'])
        params.port_dst = msl.MSL_SRV_QOS_ANY_PORT
        params.delay_time = delay_in_milisec

        status = msl.QOS_PacketDelay(params)
        MSL_ASSERT(status==msl.MSL_SRV_STATUS_OK, "QOS_TcpBandwidthLimit failed")

        del params

    @classmethod
    def NetworkPacketLoss(cls, src, dst, port=None, loss_percent="0.05", name="GW"):
        msl = cls.servers[name]["server"].connections["MSL"]

        print cls.servers[src]['hostname'], cls.servers[dst]['hostname']
        params = msl.MSL_QOS_PARAMS()
        params.ip_src = str(cls.servers[src]['hostname'])
        params.ip_dst = str(cls.servers[dst]['hostname'])
        params.port_dst = msl.MSL_SRV_QOS_ANY_PORT
        params.loss_percent = str(loss_percent)

        status = msl.QOS_PacketLoss(params)
        MSL_ASSERT(status==msl.MSL_SRV_STATUS_OK, "QOS_PacketLoss failed")

        del params


    @classmethod
    def NetworkResetToDefaults(cls, name="GW"):
        msl = cls.servers[name]["server"].connections["MSL"]

        #status = msl.QOS_ResetToDefaults()
        #MSL_ASSERT(status==msl.MSL_SRV_STATUS_OK, "QOS_ResetToDefaults failed")
        return cls.qos.set_default()

    @classmethod
    def GetCerberusServer(cls, name="CerberusServer"):
        '''
        returns a Cerberus object proxied from IronPython
        see cerberus/server.py:Cerberus for more details 
        
        :param name: for future use (if multiple server will be needed)
        '''
        return cls.Connect(name, "SERVER").Cerberus()
    
    @classmethod
    def SkipIfDefined(cls, define, name="GW"):
        msl = cls.servers[name]["server"].connections["MSL"]
        if define in msl.defines:
            raise SkipTest("%d is defined")
    
    @classmethod
    def GetDefines(cls, name="GW"):
        msl = cls.servers[name]["server"].connections["MSL"]
        #for define in msl.defines:
        #   logger.info("DEFINE: [%s]", define)
        return msl.defines

    @classmethod        
    def SYSTEM_STATUS_IS_OK(cls, status):
       return ((int(status) & 0x30000) == 0)
            
    @classmethod
    def GetConfigFile(cls, filename, name="GW"):
        '''
        Read a config file from the CPE/STB 

        :param filename: the full path to the config file
        :param name: name of the target (i.e. "GW", "CL1")

        >>> diag_conf = MslSystem.GetConfigFile("/NDS/config/diag.cfg")
        >>> diag_conf.sections()
        ['DEFAULT_VALUES', 'OVERRIDDEN_VALUES', 'SYSTEMUTIL_THREAD', 'TIMESTAMP_PRINTER']

        >>> diag_conf.items('TIMESTAMP_PRINTER')
        [('print_period_minutes', '30')]

        >>> diag_conf.get('TIMESTAMP_PRINTER', 'print_period_minutes')
        30

        '''
        conn = cls.servers[name]["server"].connection
        config = ConfigParser.RawConfigParser()
        if cls.UnitTest:
            test_data_dir = os.path.join(os.path.dirname(__file__), "..", "tests", "data")
            # read the file from data
            config.readfp(open(os.path.join(test_data_dir, os.path.basename(filename) )))
        else:
            config.readfp(conn.builtin.open(filename))
        return config

    @classmethod
    def GetStreamDataPath(cls, name="GW"):
        '''
        return the path of data per stream 
        (mainly for BDL index_objects)

        :param name: name of the target (i.e. "GW", "CL1")
        '''
        if MslSystem.UnitTest:
            stream_name = "UnitTest_Stream"
        else:
            streams_cfg = cls.GetConfigFile("/NDS/config/msl_streams.cfg")
            stream_name = streams_cfg.get('STREAM_INFO', 'NAME')
        return "/NDS/python/py/tests/data/%s" % stream_name

def ret_value_decorator(fn, name, func_name):
    def lineno_and_file_name():
        """Returns the current line number in our program."""
        ret = inspect.currentframe().f_back.f_back
        line_num = ret.f_lineno
        filename = os.path.basename(ret.f_code.co_filename)
        return "%s:%d" % (filename, line_num)

    def get_caller_name():
        """Returns the object caller name"""
        names = inspect.currentframe().f_back.f_back.f_code.co_names
        known_names = ["MSL", "client", "gateway", "connections"]
        for name in known_names:
            if name in names:
                return name

    def new(*args, **kargs):
        fname = "%s.%s" % (get_caller_name(), func_name)
        self = time.time()
        ret = fn(*args, **kargs)
        took = time.time() - self
        MslSystem.current_test.c_call(fname, args, took, ret)
        ret_str = pprint.pformat(ret)
        logger.debug("[%s Called: %s ret:%s took: %.6f sec ]" % (lineno_and_file_name(), fname, ret_str, took))
        return ret
    return new


def add_decorators_to_module(module, server_name):
    if hasattr(module, "__monkey_patched"):
        return
    t = time.time()
    for k, v in module.__dict__.items():
        if hasattr(v, '__call__') and not '_%s' % module.__name__ in k:
            module.__dict__[k] = ret_value_decorator(v, server_name, k)
    t1 = time.time()
    module.__monkey_patched = True
    logger.info("add_decorators_to_module [%s] : %0.6f" % (module.__name__, (t1-t)))
