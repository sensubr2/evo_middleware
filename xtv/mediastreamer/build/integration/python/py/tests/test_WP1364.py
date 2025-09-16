from connections import *
from server import *
from nose.plugins.attrib import attr as test_attributes

class WP1364_Tests(MslTestCase):
    @staticmethod
    def td_path():
        return "Subject\\MSL\\Home Network(HN)\\Vertical(HN_VER)\\04_WP1364_PMT_Changes"

    @test_attributes(implemented=True,
          projects='UPC_IPC',
    )
    def test_HN_VER_04_bbbb(self):
        pass

  
