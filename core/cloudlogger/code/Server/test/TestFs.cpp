#include <chrono>
#include <fstream>
#include <iostream>
#include <thread>
#include <unistd.h>

#include <gtest/gtest.h>

#include "FsUtils.h"
#include "LogController.h"

void file_truncate(const std::string& filename, off_t size)
{
    fs::path dir = fs::path(filename).parent_path();

    fs::create_directories(dir);

    // Open the file with the O_WRONLY flag to get a file descriptor
    int fd = open(filename.c_str(), O_WRONLY | O_CREAT, S_IRUSR | S_IWUSR);
    if (fd == -1) {
        std::cerr << "Error opening file: " << filename << std::endl;
        return;
    }

    // Set the file size using the ftruncate system call
    if (ftruncate(fd, size) != 0) {
        std::cerr << "Error setting file size: " << filename << std::endl;
    }

    // Close the file descriptor
    close(fd);
}

TEST(Fs, copy_recursive)
{
    FsUtils::copy_recursive("/home/skamath/Projects/cloudlogger/repo/cloudlogger/code/Server/test", "/tmp/cl/test");
}

TEST(Fs, delete_recursive)
{
    // invalid path fails silently
    ASSERT_EQ(FsUtils::remove_all("/some/invalid/path"), false);
    ASSERT_EQ(FsUtils::remove_all("/tmp/cl/test"), true);
}

TEST(Fs, file_size)
{
    file_truncate("/mnt/flash/cloudlogger/test/upload/1_10K.gz", 10 * 1024);
    file_truncate("/mnt/flash/cloudlogger/test/upload/2_1K.gz.enc", 1024);

    file_truncate("/mnt/flash/cloudlogger/test/zip/3_10K.gz", 10 * 1024);
    file_truncate("/mnt/flash/cloudlogger/test/zip/4_1K.gz.enc", 1024);

    file_truncate("/mnt/flash/cloudlogger/test/raw/0_1K.txt", 4096);

    ASSERT_EQ(1024 * 20, FsUtils::file_size("/mnt/flash/cloudlogger/test", { ".gz" }));
    ASSERT_EQ(1024 * 2, FsUtils::file_size("/mnt/flash/cloudlogger/test", { ".enc" }));

    ASSERT_EQ(1024 * 20 + 1024 * 2, FsUtils::file_size("/mnt/flash/cloudlogger/test", { ".enc", ".gz" }));
    ASSERT_EQ(1024 * 20 + 1024 * 2 + 4096, FsUtils::file_size("/mnt/flash/cloudlogger/test"));

    FsUtils::remove_oldest_file("/mnt/flash/cloudlogger/test", { ".gz", ".enc" });
    ASSERT_EQ(1024 * 10 + 1024 * 2, FsUtils::file_size("/mnt/flash/cloudlogger/test", { ".enc", ".gz" }));

    // cleanup
    ASSERT_EQ(FsUtils::remove_all("/mnt/flash/cloudlogger/test"), true);
}

TEST(Fs, stale)
{
    // non-existent dir, so not stale
    ASSERT_FALSE(FsUtils::is_directory_stale("/mnt/flash/cloudlogger/test/raw"));

    // empty dir, so not stale
    fs::create_directories("/mnt/flash/cloudlogger/test/raw/");
    ASSERT_FALSE(FsUtils::is_directory_stale("/mnt/flash/cloudlogger/test/raw"));

    // some log file, so stale
    file_truncate("/mnt/flash/cloudlogger/test/raw/0_1K.txt", 4096);
    ASSERT_TRUE(FsUtils::is_directory_stale("/mnt/flash/cloudlogger/test/raw"));

    // cleanup
    ASSERT_EQ(FsUtils::remove_all("/mnt/flash/cloudlogger/test"), true);
}
