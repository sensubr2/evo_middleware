import threading
import time

import logging
logger = logging.getLogger("MSL")

class StoppableThreadMixing(threading.Thread):
    def __init__(self, loop_time, sleeping_loop=0.01):
        logger.info("StoppableThread created")
        self.loop_time = loop_time
        self.action_time = loop_time / sleeping_loop
        self.sleeping_loop = sleeping_loop
        threading.Thread.__init__(self)

    def start(self, ):
        logger.info("StoppableThread started")
        self.running = True
        self.time = 0
        threading.Thread.start(self)

    def loop_run_seconds(self):
        return (self.time%self.action_time) * self.sleeping_loop

    def _increment_time(self):
        self.time+=1
        self.time=self.time%self.action_time

    def run(self):
        while self.running:
            if self.time == 0:
                self.Action()
            self._increment_time()
            time.sleep(self.sleeping_loop)

    def stop(self):
        logger.info('StoppableThread Stopped')
        self.running = False
        self.join()
        self.Cleanup()

