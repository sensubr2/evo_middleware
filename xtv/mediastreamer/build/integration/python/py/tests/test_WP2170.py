from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes
from tests.test_LegacyATP import LegacyATP_Tests

class WP2170_Tests(MslTestCase):
    @staticmethod
    def td_path():
        return "Subject\\MSL\\Project Specific"
    
    def __init__(self, *args, **kwargs):
        self.copy_method(LegacyATP_Tests,
            "test_0004_Simultaneous_Recordings", WP2170_Tests)

        super(WP2170_Tests, self).__init__(*args, **kwargs)
    @test_attributes(implemented=True,
          projects='CANALD_GATEWAY;GET_GATEWAY',
    )
    def test_4_Simultaneous_Recordings(self, services=None):
        '''
        Recording 4 Simultaneous Recordings
        and playing them back one after the other
        '''
        self.test_0004_Simultaneous_Recordings(number_of_rec=4, time_in_sec=120)

