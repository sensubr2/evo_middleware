import sys, os.path
import socket
import time

sys.path.append( os.path.join(os.path.dirname(__file__), 'site-packages/msl_nose_plugin') )
sys.path.append( os.path.join(os.path.dirname(__file__), 'site-packages') )
from msl_plugin import MslNosePlugin, MslTestInformation, MslTestSteps

from connections import *
from connections.record import BackgroundRecording
from server import *

import nose
import warnings
from tests import *

class UnitTests(LegacyATP_Tests, WP1301_Tests, WP1305_Tests, WP1308_Tests, GWP_Tests,
                WP1329_Tests, WP1365_Tests, WP1364_Tests, WP1327_Tests, WP1707_Tests,
                WP1386_Tests ,WP571_Tests, Horizontal_Tests, WP2224_Tests, WP2225_Tests,WP2229_Tests,
                HomeNetworkRegression, SharedPlanner_Tests, BDL_Tests,HN_VER_SND_Tests,
                MSCUnit_Tests, WP1311_Tests, WP1309_Tests, WP2267_Tests, WP2170_Tests):


    def setUp(self):
        MslSystem.UnitTest = True
        #MslSystem.MonkeyPatch = True
        MslSystem.Start()

    def tearDown(self):
        MslSystem.Stop()

    def test_repr(self):

        live = LiveConnection("live", MSL_MASTER_SRV_1)
        print live

        rec = RecordConnection("rec", MSL_MASTER_SRV_1)
        print rec

        play = PlaybackConnection("rec", MSL_MASTER_SRV_1)
        print play

        live = RemoteLiveConnection("CL1_live1", MSL_MASTER_SRV_1,  client="CL1")
        print live

        print MslSystem


def call_with_retry(func, exceptions, num_retries=10, delay=5, params=[]):
    succeeded = False
    retry = 0
    while succeeded is False and retry < num_retries:
        try:
            func(*params)
            succeeded = True
        except tuple(exceptions):
            retry += 1
            print "Call to %s failed. (%d / %d). Waiting %d seconds" % (func.__name__, retry, num_retries, delay)
            time.sleep(delay)
    return succeeded

if __name__ == "__main__":
    args = sys.argv[:]
    args = MslSystem.setupTestParameters(args)
    if "--ci-start-marker" in args:
        # TODO: move this code to MslSystem
        status = call_with_retry(MslSystem.Start, exceptions=[socket.error], num_retries=12*4, delay=10)
        if status is not True:
            sys.exit(1)

        # connect also to clients
        clients = ["CL1", ]
        for c in clients:
            try:
                call_with_retry(MslSystem.Connect, exceptions=[socket.error], num_retries=12*4, delay=10, params=[c])
            except Exception as inst:
                if str(inst) == 'No host defined':
                    print "Not connecting to %s: invalid hostname (%s)" % (c, MslSystem.servers[c]['hostname'])
                else:
                    print "Error was something else: %s" % inst
                    raise

        MslSystem.CI_Test_Start()
        MslSystem.Stop()
        print "marker sent"
        sys.exit(0)

    if "--ci-end-marker" in args:
        # TODO: move this code to MslSystem
        MslSystem.Start()
        # connect also to clients
        clients = ["CL1", ]
        for c in clients:
            try:
                call_with_retry(MslSystem.Connect, exceptions=[socket.error], num_retries=12*4, delay=10, params=[c])
            except Exception as inst:
                if str(inst) == 'No host defined':
                    print "Not connecting to %s: invalid hostname (%s)" % (c, MslSystem.servers[c]['hostname'])
                else:
                    print "Error was something else: %s" % inst
                    raise
        MslSystem.CI_Test_Stop()
        MslSystem.Stop()
        print "marker sent"
        sys.exit(0)

    nose.main(argv=args,
        addplugins=[
            MslNosePlugin(),
            MslTestInformation(),
            MslTestSteps()
        ])

    '''
    #run the unit-tests with standard python unit test
    suite = unittest.TestLoader().loadTestsFromTestCase(UnitTests)
    unittest.TextTestRunner(verbosity=2).run(suite)
    '''
