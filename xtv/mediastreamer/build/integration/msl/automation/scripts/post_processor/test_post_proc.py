# -*- coding: utf-8 -*-
# vim:fileencoding=utf-8

import os.path
from unittest import TestCase

from post_processor import PostProcessor

def get_abs_path_join(*args):
    return os.path.join(os.path.dirname(os.path.abspath(__file__)), *args)
    
class TestPostProcessor(TestCase):

    test_data = get_abs_path_join("test_data")
    test_scripts = get_abs_path_join("test_scripts")
    test_config_file = os.path.join(os.path.dirname(__file__), "test_scripts", "test_config.json")

    def mandatory_args(self):
        return ['app', '-l', self.test_data, '-s', self.test_scripts, '-p', 'fupv-pac0307',
            '-c',self.test_config_file]

    def test_01_running_from_cmd_line(self):
        self.assertEqual(
            PostProcessor.run(self.mandatory_args() , exit=False),
            0
        )

    def test_02_check_template(self):
        p = PostProcessor('test')
        self.assertEquals(
            p.template( ['log1', 'log2'], "$0/cmd $1 $2"),
            "%s/cmd log1 log2" % self.test_scripts
        )

        self.assertRaises(Exception,
            p.template, ['log1'], "$0/cmd $1 $2"
        )

    def test_03_check_platform_filter(self):

        p = PostProcessor('test')

        self.assertEqual(
            p.parse_platforms_filter( "! fupv-pac0307, upc, aaa"),
            ( ['upc', 'aaa'] , ['fupv-pac0307'])
        )

        self.assertEqual(
            p.parse_platforms_filter( "upc, aaa,  ! fupv-pac0307"),
            ( ['upc', 'aaa'] , ['fupv-pac0307'])
        )

    def test_04_check_parser_skip(self):
        self.assertEqual(
            PostProcessor.run(self.mandatory_args() + ['--skip=', 'Select by Platform,SOBJ_LEAK'], exit=False),
            0
        )

    def test_05_check_parser_add(self):
        self.assertEqual(
            PostProcessor.run(self.mandatory_args() + ['--add=NOT_DEFAULT', '--skip=','Select by Platform,SOBJ_LEAK'], exit=False),
            0
        )
