#!/usr/bin/env python
# coding: utf-8
from optparse import OptionParser
import ConfigParser
import re
import os
import logging
import glob
import traceback

# Parser for ABR async HTTP buffer allocations

# Each allocation and free is extracted from the log and a counter is updated for each byte allocated
# The counter is incremented by 1 for each allocation and decreased by 1 for each free
# The final memory state is reported, showing the state of the counter for each contiguous block processed
# For performance, the counter state is maintained in a Run-Length-Encoded form: (start, length, value)

# A contiguous block of memory with the same counter value
class MemBlock(object):
    def __init__(self, startAddress, size, value, identifier):
        self.address = startAddress
        self.size = size
        self.value = value
        self.identifier = identifier
        
    def __repr__(self):
        return '0x{0:x}:{1}:{2}'.format(self.address, self.size, self.value)
        
    def __str__(self):
        if self.value == 0:
            return '{0}: Addr 0x{1:x} to 0x{2:x}; size: {3}'.format(self.identifier, self.address, self.address + self.size, self.size)
        elif self.value == 1:
            return '{0}: Addr 0x{1:x} to 0x{2:x}; size: {3}; allocated: {4}'.format(self.identifier, self.address, self.address + self.size, self.size, self.value)
        else:
            return '{0}: Addr 0x{1:x} to 0x{2:x}; size: {3}; allocated: {4} !!!'.format(self.identifier, self.address, self.address + self.size, self.size, self.value)
        
    def len(self):
        return self.size
    
    def freed(self):
        return self.value == 0

    # returns True if the given address lies within this block
    def contains(self, address):
        return (address >= self.address) and (address < (self.address + self.size))

# Helper for finding blocks that can be joined into a single block
def blocksAdjancentSameValue(block1, block2):
    return (block1.value == block2.value) and ((block1.address + block1.size) == block2.address)

# Class that maintains run-length-encoded view of memory
class MemRLE(object):
    def __init__(self):
        self.logger = logging.getLogger('MemRLE')
        self.memory = {}
        self.dropZeroRegion = False
        
    def __repr__(self):
        string = 'MemRLE({0}): {{\n'.format(len(self.memory))
        nextAddr = None
        for k in sorted(self.memory):
            if nextAddr != None and nextAddr != k:
                # extra blank line if this block doesn't follow from previous block
                # automatically splits data into separate regions based on different pools
                string += '\n'
            nextAddr = k + self.memory[k].len()
            string += ' '
            string += str(self.memory[k])
            if self.memory[k].freed():
                string += '  ** freed **'
            string += '\n'
        string += '}'
        return string
        
    def __str__(self):
        size = 0
        for k in sorted(self.memory):
            if not self.memory[k].freed():
                size += self.memory[k].len()
        return 'MemRLE(): {0} blocks, {1} bytes'.format(len(self.memory), size)

    # returns the block that contains the given address
    def find(self, address):
        block = None
        for k in self.memory:
            if self.memory[k].contains(address):
                block = self.memory[k]
                break
        return block

    # returns the first block that contains the given address or appears after it
    def findNextBlock(self, address):
        block = None
        for k in sorted(self.memory):
            if k >= address:
                block = self.memory[k]
                break
        return block   
    
    # creates a new block of memeory
    def newBlock(self, address, size, identifier):
        block = MemBlock(address, size, 0, identifier)
        self.memory[block.address] = block
        return block
    
    # splits a block into (up-to) three pieces, based on the given sizes and returns the blocks
    def splitBlock(self, block, leftSize, midSize, rightSize):
        assert leftSize + midSize + rightSize == block.len(), "Attempt to split block changes size"
        blockLeft = None
        blockMid = None
        blockRight = None
        if leftSize > 0:
            blockLeft = MemBlock(block.address, leftSize, block.value, block.identifier)
        if midSize > 0:
            blockMid = MemBlock(block.address + leftSize, midSize, block.value, block.identifier)
        if rightSize > 0:
            blockRight = MemBlock(block.address + leftSize + midSize, rightSize, block.value, block.identifier)
        if leftSize > 0:
            self.memory[blockLeft.address] = blockLeft
        if midSize > 0:
            self.memory[blockMid.address] = blockMid
        if rightSize > 0:
            self.memory[blockRight.address] = blockRight
        return blockLeft, blockMid, blockRight
    
    # scans entire memory for any blocks that can be combined (adjancent with the same value) and replaces them with a single block
    def joinBlocks(self):
        combinedMemory = {}
        prevBlock = None
        for k in sorted(self.memory):
            currentBlock = self.memory[k]
            if prevBlock != None:
                if blocksAdjancentSameValue(prevBlock, currentBlock):
                     currentBlock = MemBlock(prevBlock.address, prevBlock.size + currentBlock.size, currentBlock.value, currentBlock.identifier)
                else:
                    if (not self.dropZeroRegion) or prevBlock.value != 0:
                        combinedMemory[prevBlock.address] = prevBlock
            prevBlock = currentBlock
        
        if prevBlock != None:
            if (not self.dropZeroRegion) or prevBlock.value != 0:
                combinedMemory[prevBlock.address] = prevBlock
        self.memory = combinedMemory
    
    # increases counter in range [address, address + size)
    def incRange(self, address, size, identifier):
        block = self.find(address)
        if block == None:
            # first time this address is accessed
            nextBlock = self.findNextBlock(address)
            if (nextBlock != None) and (nextBlock.address < (address + size)):
                # next block overlaps with this one
                newSize = nextBlock.address - address
                block = self.newBlock(address, newSize, identifier)
                block.value = 1
                # recursive call for rest of range
                self.incRange(nextBlock.address, size - newSize, identifier)
            else:
                # no overlap
                block = self.newBlock(address, size, identifier)
                block.value = 1
        else:
            offset = address - block.address
            if block.len() - offset < size:
                # need all of this block, plus whatever exists after this block
                _, block, _ = self.splitBlock(block, offset, block.len() - offset, 0)
                block.value += 1
                # recursive call for rest of range
                self.incRange(block.address + block.len(), size - block.len(), identifier)
            else:
                _, block, _ = self.splitBlock(block, offset, size, block.len() - size - offset)
                block.value += 1

    # decreases counter in range [address, address + size)
    def decRange(self, address, size):
        block = self.find(address)
        # freeing something that wasn't allocated is bad
        # freeing something that is already free is bad, but some logs lose the allocation line
        assert block != None, "Attempt to decrease range that does not exist: Addr 0x%x to 0x%x; size: %d" % (address, address+size, size)
        #assert block.value > 0, "Attempt to decrease range that is already zeroed"
        if block.value == 0:
            self.logger.error("Attempt to decrease range that is already zeroed: Addr 0x%x to 0x%x; size: %d", address, address+size, size)
            self.logger.warning("Assuming bad log, generating block")
            block.value = 1
        offset = address - block.address
        if block.len() - offset < size:
            _, block, _ = self.splitBlock(block, offset, block.len() - offset, 0)
            block.value -= 1
            self.decRange(block.address + block.len(), size - block.len())
        else:
            _, block, _ = self.splitBlock(block, offset, size, block.len() - size - offset)
            block.value -= 1

# Log file parsing logic            
class MemoryAnalyser(object):
    def __init__(self, config, logType):
        self.logger = logging.getLogger('MemoryAnalyser')
        self.warnedAnalysisInaccurate = False
        # regex to parse pool creation for naming
        self.memPoolTypePattern = re.compile('Making callback AbrAsyncCreateHttpContentDownload\(.*?, .*?, \d+, (.*?)MemoryPool,')
        self.memPoolHandlePattern = re.compile('Call AbrAsyncCreateHttpContentDownload completed \(return=(.*?)\)')
        self.memPoolHandleNext = False
        self.memPoolHandleNextType =''
        # dictionary of http handles to pool names
        self.memoryHandleNames = {}
        # dictionary of http handles to last allocated block
        self.memoryLastAllocation = {}
        # regex for allocation and freeing
        self.memAllocPattern = re.compile('Received call AbrAsyncHttpDataReceived\(.+?, (.+?), .+?, .+? \(\*.+?=\{data=(.+?), dataByteCount=(\d+)\}\)')
        self.memFreePattern = re.compile('Making callback AbrAsyncFreeMultipleObjectData\(.+?, (.+?), MEMORY_POOL, .+? \(\*.+?=\{data=(.+?), dataByteCount=(\d+)\}\), (\d+)\)')
        
        self.memBufferPattern = re.compile('Making callback AbrAsyncIssueHttpRequest\(.+?, (.+?), (INTERMEDIATE_BUFFER|MEMORY_POOL), .+?\)')
        self.memoryNextBufferType = {}
        self.memory = MemRLE()

    def accumulateMem(self, line, num):
        try:
            # Find pool names
            if self.memPoolHandleNext:
                m = self.memPoolHandlePattern.search(line)
                if m:
                    handle = m.group(1)
                    self.memoryHandleNames[handle] = self.memPoolHandleNextType
                    self.logger.debug('Found name \'%s\' for HttpClient handle %s', self.memoryHandleNames[handle], handle)
                    self.memPoolHandleNextType = ''
                    self.memPoolHandleNext = False
            else:
                m = self.memPoolTypePattern.search(line)
                if m:
                    self.memPoolHandleNextType = m.group(1)
                    self.memPoolHandleNext = True
            # find memory allocations
            m = self.memBufferPattern.search(line)
            if m:
                handle = m.group(1)
                type = m.group(2)
                self.memoryNextBufferType[handle] = type
                
            changed = False
            m = self.memAllocPattern.search(line)
            if m:
                handle = m.group(1)
                address = int(m.group(2), 16)
                byteCount = int(m.group(3))
                if self.memoryNextBufferType[handle] == 'MEMORY_POOL':
                    self.logger.debug('%s: Allocate %d bytes starting at 0x%x', self.memoryHandleNames[handle], byteCount, address)
                    try:
                        self.memory.incRange(address, byteCount, self.memoryHandleNames[handle])
                    except:
                        self.logger.error('%s: Problem while allocating %d bytes starting at 0x%x', self.memoryHandleNames[handle], byteCount, address)
                        raise
                    self.memoryLastAllocation[self.memoryHandleNames[handle]] = MemBlock(address, byteCount, 0, self.memoryHandleNames[handle])
                    changed = True
                else:
                    self.logger.debug('%s: Intermediate buffer using %d bytes starting at 0x%x', self.memoryHandleNames[handle], byteCount, address)
            
            # find memory frees
            m = self.memFreePattern.search(line)
            if m:
                handle = m.group(1)
                address = int(m.group(2), 16)
                byteCount = int(m.group(3))
                objCount = int(m.group(4))
                self.logger.debug('%s: Free %d bytes starting at 0x%x', self.memoryHandleNames[handle], byteCount, address)
                if objCount > 1:
                    # We don't log everything that is freed, log parsing is difficult!
                    if not self.warnedAnalysisInaccurate:
                        self.logger.warning('Extra blocks freed - analysis will be inaccurate')
                        self.warnedAnalysisInaccurate = True
                    self.logger.debug('%s: Not counting block from 0x%x to 0x%x, size %d', self.memoryHandleNames[handle], address, address + byteCount, byteCount)
                else:
                    try:
                        self.memory.decRange(address, byteCount)
                    except:
                        self.logger.error('%s: Problem while freeing %d bytes starting at 0x%x', self.memoryHandleNames[handle], byteCount, address)
                        raise
                changed = True
            
            # combine blocks if we changed things
            if changed:
                self.memory.joinBlocks()
                self.logger.debug("line %d: %s", num, self.memory)
        except:
            self.logger.error("Failed while processing line %d", num)
            self.logger.error(repr(self.memory))
            raise
            
    # Generate output report
    def result(self):
        self.logger.info("Result: %s", repr(self.memory))
        for k in self.memoryLastAllocation:
            self.logger.info("Last allocation for %s", self.memoryLastAllocation[k])
                
if __name__ == "__main__":
    logging.basicConfig()
    
    logger = logging.getLogger()
    logger.setLevel(logging.INFO)
    try:
        parser = OptionParser(usage='%prog [options]\n\tAnalyses memory allocations and frees to see state of HttpClient buffer\n')
        parser.add_option("-l", "--log", dest="logFile", help="Log file to process")
        parser.add_option("-d", "--debug", dest="debug", action="store_true", help="Increased log detail")
        parser.add_option("-a", "--all", dest="allInOne", action="store_true", help="Combine all input files into a single output", default=False)
        (options, args) = parser.parse_args()
        
        if options.debug:
            logger.setLevel(logging.DEBUG)
        
        if options.logFile == None:
            parser.print_help()
        else:
            logger.info("Options are: logFile=%s, allInOne=%s",  options.logFile, options.allInOne)

            num = 1
            filenames = glob.glob(options.logFile)
            filenames.sort()
            
            memFinder = MemoryAnalyser(options, '')
            
            for filename in filenames:
                logger.info("Reading file: %s", filename)
            
                log = open(filename, 'rU')
                for line in log:
                    memFinder.accumulateMem(line, num)
                    num = num + 1
                        
                log.close()
                
                if not options.allInOne:
                    memFinder.result()
                
                logger.info("Finished with %s", filename)
                
            if options.allInOne:
                memFinder.result()

    except Exception as e:
        logger.error('Exception: %s' % (e))
        logger.info(traceback.format_exc())
    logging.shutdown()
