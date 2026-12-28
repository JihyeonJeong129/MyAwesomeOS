#ifndef __FILESYSTEM_H__
#define __FILESYSTEM_H__

#include "HardDisk.h"

// MINT file system signature
#define FILESYSTEM_SIGNATURE                     0x7E38CF10

// Cluster size in sectors and bytes
#define FILESYSTEM_SECTORSPERCLUSTER             8
#define FILESYSTEM_CLUSTERSIZE                   (FILESYSTEM_SECTORSPERCLUSTER * 512)

// Cluster link markers
#define FILESYSTEM_LASTCLUSTER                   0xFFFFFFFF
#define FILESYSTEM_FREECLUSTER                   0x00

// Maximum number of entries in the root directory
#define FILESYSTEM_MAXDIRECTORYENTRYCOUNT        (FILESYSTEM_CLUSTERSIZE / sizeof(DIRECTORYENTRY))

// Maximum file name length
#define FILESYSTEM_MAXFILENAMELENGTH             24

// Hard disk operation function pointers
typedef BOOL (*fReadHDDInformation)(BOOL bPrimary, BOOL bMaster,
    HDDINFORMATION* pstHDDInformation);
typedef int (*fReadHDDSector)(BOOL bPrimary, BOOL bMaster, DWORD dwLBA, int iSectorCount,
    char* pcBuffer);
typedef int (*fWriteHDDSector)(BOOL bPrimary, BOOL bMaster, DWORD dwLBA, int iSectorCount,
    char* pcBuffer);

// On-disk structures with 1-byte alignment
#pragma pack(push, 1)

// Partition table entry
typedef struct kPartitionStruct
{
    // Boot flag (0x80 for bootable, 0x00 for inactive)
    BYTE bBootableFlag;

    // Legacy starting CHS address, partition type, and ending CHS address
    BYTE vbStartingCHSAddress[3];
    BYTE bPartitionType;
    BYTE vbEndingCHSAddress[3];

    // Starting LBA and number of sectors
    DWORD dwStartingLBAAddress;
    DWORD dwSizeInSector;
} PARTITION;

// Master boot record
typedef struct kMBRStruct
{
    // Boot loader code
    BYTE vbBootCode[430];

    // File system signature and area sizes
    DWORD dwSignature;
    DWORD dwReservedSectorCount;
    DWORD dwClusterLinkSectorCount;
    DWORD dwTotalClusterCount;

    // Partition table
    PARTITION vstPartition[4];

    // Boot loader signature (0x55, 0xAA)
    BYTE vbBootLoaderSignature[2];
} MBR;

// Root directory entry
typedef struct kDirectoryEntryStruct
{
    // File name, size in bytes, and starting cluster index
    char vcFileName[FILESYSTEM_MAXFILENAMELENGTH];
    DWORD dwFileSize;
    DWORD dwStartClusterIndex;
} DIRECTORYENTRY;

#pragma pack(pop)

// File system manager
typedef struct kFileSystemManagerStruct
{
    // Mount status
    BOOL bMounted;

    // Sector counts and starting LBAs of the file system areas
    DWORD dwReservedSectorCount;
    DWORD dwClusterLinkAreaStartAddress;
    DWORD dwClusterLinkAreaSize;
    DWORD dwDataAreaStartAddress;

    // Total number of clusters in the data area
    DWORD dwTotalClusterCount;

    // Sector offset in the cluster link table of the last allocated cluster
    DWORD dwLastAllocatedClusterLinkSectorOffset;

    // File system synchronization
    MUTEX stMutex;
} FILESYSTEMMANAGER;

BOOL kInitializeFileSystem(void);
BOOL kFormat(void);
BOOL kMount(void);
BOOL kGetHDDInformation(HDDINFORMATION* pstInformation);

BOOL kReadClusterLinkTable(DWORD dwOffset, BYTE* pbBuffer);
BOOL kWriteClusterLinkTable(DWORD dwOffset, BYTE* pbBuffer);
BOOL kReadCluster(DWORD dwOffset, BYTE* pbBuffer);
BOOL kWriteCluster(DWORD dwOffset, BYTE* pbBuffer);
DWORD kFindFreeCluster(void);
BOOL kSetClusterLinkData(DWORD dwClusterIndex, DWORD dwData);
BOOL kGetClusterLinkData(DWORD dwClusterIndex, DWORD* pdwData);
int kFindFreeDirectoryEntry(void);
BOOL kSetDirectoryEntryData(int iIndex, DIRECTORYENTRY* pstEntry);
BOOL kGetDirectoryEntryData(int iIndex, DIRECTORYENTRY* pstEntry);
int kFindDirectoryEntry(const char* pcFileName, DIRECTORYENTRY* pstEntry);
void kGetFileSystemInformation(FILESYSTEMMANAGER* pstManager);

#endif /*__FILESYSTEM_H__*/
