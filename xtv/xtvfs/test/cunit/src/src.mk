##  File: src.mk
##  Author: S Zak
##  Module: XTVFS testing
##  Description: Lists all test files to be compiled
##  This file has 3 sections:
##    1. General test routines
##    2. Test routines for FUSION only
##    3. Test routines not suitable for Fusion (PC or MOR)
##    	3a. Test routines for MOR only (not PC)
##    	3b. Test routines for PC only (not MOR)
## 
##--------------------------------------------------------
## Sec. 1: General Tests - can be used in all environments 
##--------------------------------------------------------
COMPONENT_C_FILES := 
COMPONENT_C_FILES += AcceleratedPosixGCTest.c
COMPONENT_C_FILES += AcceleratedPosixHugeGCTest.c
COMPONENT_C_FILES += AccHugeGcTest.c
COMPONENT_C_FILES += AccHugeRbTest.c
COMPONENT_C_FILES += AccPosixGC_powerFailureTest.c
COMPONENT_C_FILES += AccGcPowerFailSizeTest.c
COMPONENT_C_FILES += AllocatedSizeTest.c
COMPONENT_C_FILES += AppendModeTest.c

COMPONENT_C_FILES += BigDiskTest.c
COMPONENT_C_FILES += Create8000DataFilesTest.c
COMPONENT_C_FILES += CutDataTest.c 
COMPONENT_C_FILES += DataFileTest.c
COMPONENT_C_FILES += DevelopmentTest.c

COMPONENT_C_FILES += FileCacheAfterTruncate.c
COMPONENT_C_FILES += FileDeleteTest.c
COMPONENT_C_FILES += FilesAfterReboot.c
COMPONENT_C_FILES += FormatWithOpenFile.c
COMPONENT_C_FILES += Gc2Test.c
#COMPONENT_C_FILES += GcOpendRdClosedWrFileTest.c
COMPONENT_C_FILES += GcTruncateWriteTest.c 
COMPONENT_C_FILES += HugeGcTest.c
COMPONENT_C_FILES += init_fill3Tdisk.c
COMPONENT_C_FILES += ManyRmDirTest.c
COMPONENT_C_FILES += MultiDirTest.c
COMPONENT_C_FILES += MultiFileTest.c 

COMPONENT_C_FILES += OpenConcStreamFiles.c
COMPONENT_C_FILES += OpenTruncateCloseTest.c
COMPONENT_C_FILES += PosixLittleHoleTest.c
COMPONENT_C_FILES += PosixMultyDivideTest.c
COMPONENT_C_FILES += PosixRenameTest.c  
COMPONENT_C_FILES += PosixRound.c
COMPONENT_C_FILES += PosixStreamAppendTest.c 
COMPONENT_C_FILES += PosixStreamExtTest.c
COMPONENT_C_FILES += PosixStreamIOTest.c 
COMPONENT_C_FILES += PosixStreamWrite2GbTest.c
COMPONENT_C_FILES += PosixTruncateSimpleTest.c 
COMPONENT_C_FILES += PosixTruncateTest1.c 

COMPONENT_C_FILES += RbTest.c
COMPONENT_C_FILES += ReadAfterEOFtest.c
COMPONENT_C_FILES += ReadRWFileTest.c
COMPONENT_C_FILES += ReclaimAndTinyGcTest.c
COMPONENT_C_FILES += ReclaimTest.c
COMPONENT_C_FILES += RmDirFileTest.c 
COMPONENT_C_FILES += SetSize0StreamTest.c
COMPONENT_C_FILES += SetSizeStreamTest.c
COMPONENT_C_FILES += StreamDataFileTest.c
COMPONENT_C_FILES += StreamFileTest.c 
COMPONENT_C_FILES += StreamTest0.c 
COMPONENT_C_FILES += StreamWriteReadTest.c
COMPONENT_C_FILES += unittestutil.c
COMPONENT_C_FILES += WriteAfterEOFTest.c
COMPONENT_C_FILES += WriteAfterGCTest.c 
COMPONENT_C_FILES += WriteGCedFileTest.c
COMPONENT_C_FILES += WriteMiddleStreamTest.c
COMPONENT_C_FILES += WriteStreamTest.c
COMPONENT_C_FILES += XI64sTest.c
COMPONENT_C_FILES += XtvfsWriteAfterCutFromHead.c
COMPONENT_C_FILES += XtvfsUnit.c
COMPONENT_C_FILES += ../Auxiliaries/CommonTestAux.c

##--------------------------------------------------------
## Sec. 2: Fusion only Tests
##--------------------------------------------------------
ifeq ($(BUILD_SYSTEM), FUSION)
COMPONENT_C_FILES += Check1001Test.c
COMPONENT_C_FILES += dbg_xpcprint10.c
COMPONENT_C_FILES += FusionBadSectorRecoveryTest.c
COMPONENT_C_FILES += FusionFragmenter.c
COMPONENT_C_FILES += HeuristicFunctionTest.c
COMPONENT_C_FILES += MultStreamSimulTest.c
COMPONENT_C_FILES += PosixFileCacheAfterTruncate.c
COMPONENT_C_FILES += PosixGCTest.c 
COMPONENT_C_FILES += PosixModFileTimeStampTest.c
COMPONENT_C_FILES += PosixRmDirTest.c
COMPONENT_C_FILES += PosixWriteAfterEofOverClusterBoundaryTest.c
COMPONENT_C_FILES += PosixStatTest.c
COMPONENT_C_FILES += ProcTest.c
COMPONENT_C_FILES += RandomPermutationTest.c 
COMPONENT_C_FILES += RandomWriteTest.c 
COMPONENT_C_FILES += RmDirInodeDelTest.c
COMPONENT_C_FILES += SeekAfterEOFPerformanceTest.c
COMPONENT_C_FILES += SeekAfterEOFTest.c
COMPONENT_C_FILES += Stream1001Test.c
COMPONENT_C_FILES += StreamWriteAfterEofTest.c 
COMPONENT_C_FILES += ../Auxiliaries/FusionTestAuxilaries.c
COMPONENT_C_FILES += ../Auxiliaries/multi_threads_auxiliaries.c
COMPONENT_C_FILES += ../../../infrastructure/src/XtvfsProc.c
COMPONENT_C_FILES += ../../../infrastructure/src/ndstime.c
COMPONENT_C_FILES += ../../../platform/lnx/src/linux_os.c
COMPONENT_C_FILES += ../../../platform/lnx/src/p_msg.c
COMPONENT_C_FILES += ../../../platform/lnx/src/p_sema.c
##--------------------------------------------------------
## Sec. 2: NotFusion Tests suitable only for PC or MOR
##--------------------------------------------------------
else	
COMPONENT_C_FILES += DivideTest.c		
COMPONENT_C_FILES += AdditionalDataCorruptionTest.c
COMPONENT_C_FILES += AccTestExtraClusterPowerCut.c
COMPONENT_C_FILES += AccUnbindTest.c
COMPONENT_C_FILES += ATAPassThroughTest.c
COMPONENT_C_FILES += BadSectorsInFatTest.c
COMPONENT_C_FILES += BadSectorInRootTest.c
COMPONENT_C_FILES += BaseChangeTest.c
COMPONENT_C_FILES += BindMountAndFormatTest.c
COMPONENT_C_FILES += CemeteryTest.c
COMPONENT_C_FILES += CorruptFileAndDirEntryTest.c
COMPONENT_C_FILES += CorruptionInRootTest.c
COMPONENT_C_FILES += CutExtentClusterTest.c

COMPONENT_C_FILES += DataOnlyExtensiveTest.c
COMPONENT_C_FILES += DateTimeTransTest.c
COMPONENT_C_FILES += DeleteAfterUnmountTest.c
COMPONENT_C_FILES += DiskDataFreeSpaceCheck.c
COMPONENT_C_FILES += DSTexecutionTest.c
COMPONENT_C_FILES += ExpansionDiskTest.c
COMPONENT_C_FILES += ExtentClusterTest.c
COMPONENT_C_FILES += ExtentFileTest.c
COMPONENT_C_FILES += ExtentOnlyTest.c
COMPONENT_C_FILES += ExternalDiskTest.c
COMPONENT_C_FILES += FatTerminateTest.c
COMPONENT_C_FILES += FormatAfterInitFail.c
COMPONENT_C_FILES += FourKTest.c
COMPONENT_C_FILES += FreeSort2x2x2Test.c
COMPONENT_C_FILES += FreeSpaceAbsentAfterEofTest.c
COMPONENT_C_FILES += FreeSpaceSortTest.c
COMPONENT_C_FILES += GetContiguousTest.c
COMPONENT_C_FILES += GetDirSizeRecursiveTest.c
COMPONENT_C_FILES += GcRequestBiggerThanFileTest.c		

COMPONENT_C_FILES += init.c
COMPONENT_C_FILES += init_no_format.c
COMPONENT_C_FILES += init_no_format_no_mount.c
COMPONENT_C_FILES += InitWithoutBindAndMountTest.c
COMPONENT_C_FILES += InterClusterAllocStreamTest.c
COMPONENT_C_FILES += InternalFormatCallbackTest.c
COMPONENT_C_FILES += invisibleTest.c
COMPONENT_C_FILES += InvisWithoutFormatTest.c

COMPONENT_C_FILES += LegacyGCTest.c
COMPONENT_C_FILES += LegacyGcExtentTest.c
COMPONENT_C_FILES += LegacyGCTruncateTest.c
COMPONENT_C_FILES += LegacyHugeGcTest.c
COMPONENT_C_FILES += LabelTest.c
COMPONENT_C_FILES += LegacyTruncateSimpleTest.c
COMPONENT_C_FILES += LegacyTruncateTest.c

COMPONENT_C_FILES += MessageMultiContainerTest.c
COMPONENT_C_FILES += NewZeroSizedFileStatTest.c
COMPONENT_C_FILES += NoDiskInitTest.c
COMPONENT_C_FILES += PartitionStartBackupsTest.c
COMPONENT_C_FILES += PartSizeTest.c
COMPONENT_C_FILES += PowerFailureFileDeleteTest.c
COMPONENT_C_FILES += PowerFailureTest.c
COMPONENT_C_FILES += ReadAfterUMountTest.c
COMPONENT_C_FILES += RmOpenedFilePowerFailureTest.c

COMPONENT_C_FILES += SetPowerStateTest.c
COMPONENT_C_FILES += SecPTrackTest.c
COMPONENT_C_FILES += SetSizeTest.c
COMPONENT_C_FILES += SinglesTests.c
COMPONENT_C_FILES += SortedAllocationTest.c
COMPONENT_C_FILES += SpecificFreeTest.c
COMPONENT_C_FILES += StreamFileSizeTests.c
COMPONENT_C_FILES += StreamFsizeBiggerThanExtentTest.c
COMPONENT_C_FILES += SystematicFreeSpaceSortTest.c
COMPONENT_C_FILES += SystematicPageBoundaryFreeSpaceSortTest.c
COMPONENT_C_FILES += TestExtraClusterPowerCut.c
COMPONENT_C_FILES += TestPersistentAdditionalInfo.c

COMPONENT_C_FILES += ../Auxiliaries/FreeZombies.c
COMPONENT_C_FILES += ../Auxiliaries/FreeSpaceSortAux.c 
COMPONENT_C_FILES += ../Auxiliaries/format_auxiliaries.c
COMPONENT_C_FILES += ../Auxiliaries/PFR_auxiliaries.c
COMPONENT_C_FILES += ../Auxiliaries/test_auxiliaries.c
COMPONENT_C_FILES += ../Auxiliaries/TranslateUnixDate2dos.c
COMPONENT_C_FILES += ../Stubs/MorStubs.c
COMPONENT_C_FILES += ../Stubs/XtvfsTemporaryStubs.c

##--------------------------------------------------------
## Sec. 3a: Tests suitable only for MOR environment
##--------------------------------------------------------
ifeq ($(BUILD_SYSTEM), MOR)
COMPONENT_C_FILES += DatsTest.c
COMPONENT_C_FILES += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtv_stubs/GeneralStubs/DefaultMWDispatcher.c
COMPONENT_C_FILES += FormatCheckTest.c
COMPONENT_C_FILES += FormatUtilityCheckTest.c
COMPONENT_C_FILES += FragmentOrderTest.c
COMPONENT_C_FILES += MorMountPerformaceTest.c
COMPONENT_C_FILES += MultipleTasksTest.c
COMPONENT_C_FILES += eHDD_unsafe_removal_test_linux.c
COMPONENT_C_FILES += ../Auxiliaries/multi_threads_auxiliaries.c

##--------------------------------------------------------
## Sec. 3b: Tests suitable only for the PC environment
##--------------------------------------------------------
else 
COMPONENT_C_FILES += DataOnlyPartTest.c
COMPONENT_C_FILES += eHDDUnsafeRemovalTest.c
COMPONENT_C_FILES += FileModificationTimeTest.c
COMPONENT_C_FILES += HugeFileTest.c
COMPONENT_C_FILES += LoggerTest.c
COMPONENT_C_FILES += MountPerformaceTest.c
COMPONENT_C_FILES += MSFiletoXTVFSTest.c
COMPONENT_C_FILES += PartitionBaseTest.c
COMPONENT_C_FILES += ../Stubs/ConMgrStub.c
COMPONENT_C_FILES += ../../../../test_tools/xtv_stubs/GeneralStubs/DefaultMWDispatcher.c
endif
endif

