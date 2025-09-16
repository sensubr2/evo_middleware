/*****************************************************************************\
  File: xtvfs_tests_all.h
  Author: S Kamintz (according to ClearCase)
  Date: 06 March 2013 (according to ClearCase)
  Module: XTVFS testing
  Description: Declare all test routines used.
  See file xtvfsUnit.c for how the macro DECLARE_TEST is used.
  Any routine not listed her will NOT be excuted even if listed in a suite xxxx.sut file.
  This file has 4 sections:
    1. General test routines
    2. Test routines for FUSION only
    3. Test routines not suitable for Fusion (PC or MOR)
    	3a. Test that require special configuration
    	3b. Test routines for PC only (not MOR)
    	3c. Test routines for MOR only (not PC)
    4. Legacy tests that are currently failing
\*****************************************************************************/

/*-----------------------------------------------------------------*/
/*****Sec. 1: General Tests - can be used in all environments  *****/
/*-----------------------------------------------------------------*/
DECLARE_TEST(AcceleratedGCTest)
DECLARE_TEST(StreamDataFileTest)

DECLARE_TEST(AcceleratedPosixHugeGCTest)
DECLARE_TEST(AccGcPowerFailSizeTest)
DECLARE_TEST(AccHugeRbTest) 
DECLARE_TEST(AccHugeGcTest)
DECLARE_TEST(AllocatedSizeTest)
DECLARE_TEST(AppendModeTest)

DECLARE_TEST(BigDiskTest)
DECLARE_TEST(Create8000DataFilesTest)
DECLARE_TEST(Cut2Test)
DECLARE_TEST(CutDataTest)
DECLARE_TEST(DataFileTest)
DECLARE_TEST(DevelopmentTest)

DECLARE_TEST(FileCacheAfterTruncate)
DECLARE_TEST(FileDeleteTest)
DECLARE_TEST(FilesAfterReboot)
DECLARE_TEST(Gc2Test)
DECLARE_TEST(Gc3Test)
/* DECLARE_TEST(GcOpendRdClosedWrFileTest) 		*/ 
DECLARE_TEST(GcTruncateWriteTest)

DECLARE_TEST(HugeCutCheckTest)
DECLARE_TEST(HugeCutTest2) 
DECLARE_TEST(HugeCutTest3) 
DECLARE_TEST(HugeCutTest31)
DECLARE_TEST(HugeGcTableTest2) 
DECLARE_TEST(HugeGcTableTest3) 
DECLARE_TEST(HugeGcTableTest31)
DECLARE_TEST(HugeGcTest)
DECLARE_TEST(HugeGcTest2)

DECLARE_TEST(ManyRmDirTest)
DECLARE_TEST(MultiDirTest)
DECLARE_TEST(MultiFileTest)
DECLARE_TEST(MultipleDataFileTest)
DECLARE_TEST(MultipleStreamIOTest)
DECLARE_TEST(MultyDivideTest)

DECLARE_TEST(OpenConcurrentStreamFiles)
DECLARE_TEST(OpenTruncateCloseTest)
DECLARE_TEST(PosixLittleHoleTest)
DECLARE_TEST(PosixStreamWrite2GbTest)
DECLARE_TEST(PosixTruncateSimpleTest)
DECLARE_TEST(PosixTruncateTest1)
DECLARE_TEST(RbCutTest)
DECLARE_TEST(RbTest)
DECLARE_TEST(ReadRWFileTest)
DECLARE_TEST(ReclaimAndTinyGcTest)
DECLARE_TEST(ReclaimTest)
DECLARE_TEST(RenameTest)
DECLARE_TEST(RmDirFileTest)

DECLARE_TEST(SetSize0StreamTest)
DECLARE_TEST(SetSizeStreamTest)	/* Set Size not multiple of sector */
DECLARE_TEST(StreamAppendTest)
DECLARE_TEST(ReadAfterEOFTest)
DECLARE_TEST(StreamExtTest)
DECLARE_TEST(StreamFileTest)
DECLARE_TEST(StreamIOTest)
DECLARE_TEST(StreamMultipleDataFileTest)
DECLARE_TEST(StreamTest0)
DECLARE_TEST(StreamWriteReadTest)

DECLARE_TEST(TestXtvfsWriteAfterCutFromHead)
DECLARE_TEST(WriteAfterEOFTest)
DECLARE_TEST(WriteAfterGCTest)
/*DECLARE_TEST(WriteGCedFileTest)*/
DECLARE_TEST(WriteMiddleStreamTest)
DECLARE_TEST(WriteStreamTest)
DECLARE_TEST(WriteToHoleTest)

/*-----------------------------------------------------*/
/**** Sec. 2: Tests for the FUSION environment only ****/
/*-----------------------------------------------------*/
#ifdef FUSION 
DECLARE_TEST(Check1001Test)
DECLARE_TEST(FileModificationTimeTest)
/* DECLARE_TEST(FusionBadSectorRecoveryTest) CQ1600852*/
DECLARE_TEST(FusionFragmenter)
DECLARE_TEST(GCTest)
/* DECLARE_TEST(HeuristicFunctionTest)   CQ1600851*/
DECLARE_TEST(init_fill3Tdisk)
DECLARE_TEST(MultyStreamSimulationTest)
DECLARE_TEST(PosixFileCacheAfterTruncate)
DECLARE_TEST(PosixRmDirTest)
DECLARE_TEST(PosixStatTest)
DECLARE_TEST(PosixWriteAfterEofOverClusterBoundaryTest)
DECLARE_TEST(RandomPermutationTest)
DECLARE_TEST(RandomWriteTest)			
DECLARE_TEST(RmDirInodeDelTest)
DECLARE_TEST(SeekAfterEOFPerformanceTest)
DECLARE_TEST(SeekAfterEOFTest)
/* DECLARE_TEST(Stream1001Test) */
DECLARE_TEST(StreamWriteAfterEofTest)
DECLARE_TEST(ProcTest)

/*----------------------------------------------------------------*/
/**** Sec. 3: Tests for the Non-FUSION environment (PC or MOR) ****/
/*----------------------------------------------------------------*/
#else /* #ifdef FUSION  */
DECLARE_TEST(DivideTest)
DECLARE_TEST(AccUnbindTest)
DECLARE_TEST(AdditionalDataCorruptionTest)
DECLARE_TEST(ATAPassThroughTest)
DECLARE_TEST(BadSectorsInFatTest)
DECLARE_TEST(BadSectorInRootTest)
DECLARE_TEST(BaseChangeTest)
DECLARE_TEST(CemeteryTest)
DECLARE_TEST(CorruptionInRootTest)
DECLARE_TEST(CorruptFileAndDirEntryTest)

DECLARE_TEST(DataOnlyExtensiveTest)
DECLARE_TEST(DeleteAfterUnMountMultiDisksTest) 
DECLARE_TEST(DeleteAfterUnMountTest) 
DECLARE_TEST(DiskDataFreeSpaceCheck)
DECLARE_TEST(DSTExecutionMultiDisksTest)
DECLARE_TEST(DSTExecutionTest)

DECLARE_TEST(ExpansionDiskCopyAndPlayTest)
DECLARE_TEST(ExpansionDiskDefaultPpartnoTest)
DECLARE_TEST(ExpansionDiskFlushDisksTest)
DECLARE_TEST(ExpansionDiskParallelDeletionTest)
DECLARE_TEST(ExpansionDiskCemeteryTest)
DECLARE_TEST(ExpansionDiskGhostCleanupTest)
DECLARE_TEST(ExtentClusterTest)
DECLARE_TEST(ExtentFileTest)
DECLARE_TEST(ExtentOnlyTest)
DECLARE_TEST(ExternalDiskOpenFileTest)

DECLARE_TEST(FatTerminateTest)
DECLARE_TEST(FormatAfterInitFail_part1)
DECLARE_TEST(FormatAfterInitFail_part2)
DECLARE_TEST(FourKTest)
DECLARE_TEST(PowerFailureTest0)
//DECLARE_TEST(eHDD_unsafe_removal_test_linux)
DECLARE_TEST(FreeSort2x2x2TestInternal)
DECLARE_TEST(FreeSpaceAbsentAfterEofTestExternal)
DECLARE_TEST(FreeSpaceAbsentAfterEofTestInternal)
DECLARE_TEST(FreeSpaceSortTestExternal)
DECLARE_TEST(FreeSpaceSortTestInternal)
DECLARE_TEST(FreeZombies) /* used for ZombieTest clean up */
DECLARE_TEST(GeneralFormatTest)
DECLARE_TEST(GetContiguousTest)
DECLARE_TEST(GcRequestBiggerThanFileTest)

DECLARE_TEST(init_tests)
DECLARE_TEST(init_tests_4k)
DECLARE_TEST(init_tests_no_format)
DECLARE_TEST(init_tests_no_format_no_mount)
DECLARE_TEST(init_tests_part)
DECLARE_TEST(init_tests_part3TB)
DECLARE_TEST(init_tests_part3TB_fill)
DECLARE_TEST(init_tests_part4k)
DECLARE_TEST(InitErrorCodeForFormatTest)
DECLARE_TEST(InitWithoutBindAndMountTest)
DECLARE_TEST(InternalFormatCallbackTest)
DECLARE_TEST(invisibleTest)
DECLARE_TEST(InvisWithoutFormatTest)

DECLARE_TEST(LabelInExternalDiskTest)
DECLARE_TEST(LabelInInternalDiskTest)
DECLARE_TEST(MessageMultiContainerTest)
DECLARE_TEST(NoDiskInitTest)
DECLARE_TEST(PartitionStartBackupsTest)
DECLARE_TEST(PartSizeTest)

DECLARE_TEST(PowerFailureBaseChangeTest)
DECLARE_TEST(PowerFailureBaseLongChangeTest)

DECLARE_TEST(ReadAfterUMountTest)
DECLARE_TEST(RmOpenedFilePowerFailureTest)
DECLARE_TEST(SecPTrackTest63)
DECLARE_TEST(SecPTrackTest64)
DECLARE_TEST(SeekAfterEofWithoutAllocationTest)
DECLARE_TEST(SetPowerStateTest)
DECLARE_TEST(SortedAllocationTestExternal)
DECLARE_TEST(SortedAllocationTestInternal)
DECLARE_TEST(SpecificFreeTestExternal)
DECLARE_TEST(SpecificFreeTestInternal)
DECLARE_TEST(StreamFsizeBiggerThanExtentTest)

DECLARE_TEST(SinglesTests)
DECLARE_TEST(SinglesDiskNoSpace)
DECLARE_TEST(SystematicPageBoundaryFreeSpaceSortTestExternal)
DECLARE_TEST(SystematicPageBoundaryFreeSpaceSortTestInternal)
DECLARE_TEST(SystematicFreeSpaceSortTestExternal)
DECLARE_TEST(SystematicFreeSpaceSortTestInternal)

DECLARE_TEST(TestExtraClusterPowerCut)
DECLARE_TEST(TestPersistentAdditionalInfo)
DECLARE_TEST(ZeroSizedStreamFileStatTest)
DECLARE_TEST(PowerFailureTest_LongFiles)
DECLARE_TEST(PowerFailureTest_ShortFiles)
DECLARE_TEST(SetLBA_Emulation500Gb_Test)
DECLARE_TEST(SetLBA_Emulation1TB_Test)
DECLARE_TEST(ResetLBA_EmulationTest)
DECLARE_TEST(ZombieTest)
/*----------------------------------------------*/
/**** Sec. 3A: require special configuration ****/
/* next external disc tests should run in the next sequince */
/*----------------------------------------------*/
DECLARE_TEST(AccTestExtraClusterPowerCut)
DECLARE_TEST(CutExtentClusterTest)
DECLARE_TEST(DateTimeTransTest)
DECLARE_TEST(LegacyHugeGcTest)
DECLARE_TEST(SetSizeTest)
DECLARE_TEST(StreamTest1)
DECLARE_TEST(Write_after_unbind)
/*----------------------------------------------*/
/**** Sec. 3B: Tests for PC environment only ****/
/*----------------------------------------------*/
#ifndef MOR_TEST 
DECLARE_TEST(DataOnlyPartTest)
DECLARE_TEST(eHDDUnsafeRemovalTest)
DECLARE_TEST(FileModificationTimeTest)	/* fail in legacy because bug in XTVFS */
DECLARE_TEST(FragTest)
DECLARE_TEST(LoggerTest) 
DECLARE_TEST(MSFiletoXTVFSTest)
DECLARE_TEST(MountPerformaceTest)
DECLARE_TEST(PartitionBaseTest)
DECLARE_TEST(TestFileSizeBiggerThanFatChain)
/* This test requires special configuration */
DECLARE_TEST(HugeFileTest)

/*----------------------------------------------*/
/**** Sec. 3C: Tests for MOR environment only ****/
/*----------------------------------------------*/
#else /* #ifndef MOR_TEST */
DECLARE_TEST(DatsTest)
DECLARE_TEST(FormatCheckTest)
DECLARE_TEST(FormatUtilityCheckTest)
DECLARE_TEST(FragmentOrderTestExternal)
DECLARE_TEST(FragmentOrderTestInternal)
DECLARE_TEST(ExpansionDiskMultiThreadsTest)
DECLARE_TEST(ExpansionDiskPowerStateTest)
DECLARE_TEST(FreeSort2x2x2TestExternal)
DECLARE_TEST(MultipleTasksTest)
DECLARE_TEST(MorMountPerformaceTest)
#endif /* #ifndef MOR_TEST */

/*----------------------------------------------*/
/**** Sec.4: Tests that were failing pre-3T  ****/
/*----------------------------------------------*/
#if 0
/* Legacy tests to be checked, why they failed */
DECLARE_TEST(InterClusterAllocStreamTest)
DECLARE_TEST(LegacyTruncateSimpleTest)
DECLARE_TEST(LegacyGCTruncateTest)
DECLARE_TEST(LegacyGCTest)
DECLARE_TEST(LegacyGCExtentTest)
DECLARE_TEST(LegacyTruncateTest)
DECLARE_TEST(PowerFailureFileDeleteTest)
DECLARE_TEST(StreamFileSizeTests)

/*----------------------------------------------*/
/**** Sec.5: Tests that need work		     ****/
/*----------------------------------------------*/

/* NSV: test AcceleratedPosixGC_powerFailureTest() is not called from any suite
 * it should be renamed AccGcPowerFailTest.c and put in SingleDiskCommon.sut
 * as of 22Sep2014 fails on the PC */
DECLARE_TEST(AcceleratedPosixGC_powerFailureTest)
#endif /* #if 0*/
#endif /* #ifdef FUSION */
