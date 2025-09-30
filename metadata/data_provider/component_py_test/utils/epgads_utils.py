import requests
import json
import urllib
from utils import *

"""
Contains utils for below features
1. adAsset
2. adAssets
3. adZone
4. adZones
"""


def make_get_adZones_url():
    """
    argument: none
    return: http://<stb_ip>:<port>/adZones
    """
    return make_base_url() + str("/adZones")


def make_adAssets_id_url():
    """
    argument: 'id' of the channel
    return: http://<stb_ip>:<port>/adZones/5012/adAssets
    """
    return make_get_adZones_url() + "/" + "5012" + "/" + "adAssets"


