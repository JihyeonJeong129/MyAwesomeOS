#include "FileSystem.h"
#include "HardDisk.h"
#include "DynamicMemory.h"

// FileSystem DataStructure
static FILESYSTEMMANAGER    gs_stFileSystemManager;
// FileSystem temp buffer
static BYTE gs_vbTempBuffer[FILESYSTEM_SECTORSPERCLUSTER * 512];

// Function pointer for HDD control
fReadHDDInformation gs_pfReadHDDInformation = NULL;
fReadHDDSector gs_pfReadHDDSector = NULL;
fWriteHDDSector gs_pfWriteHDDSector = NULL;

// Initialize the HDD and mount the file system.
BOOL kInitializeFileSystem(void){
    kMemSet(&gs_stFileSystemManager, 0, sizeof(gs_stFileSystemManager));
    kInitializeMutex(&(gs_stFileSystemManager.stMutex));

    // Initialize HDD
    if(kInitializeHDD() == TRUE){
        gs_pfReadHDDInformation = kReadHDDInformation;
        gs_pfReadHDDSector = kReadHDDSector;
        gs_pfWriteHDDSector = kWriteHDDSector;
    }
    else{
        return FALSE;
    }

    // Connect FileSystem
    if(kMount() == FALSE){
        return FALSE;
    }
    return TRUE;
}

// ======================
// Low level function
// ======================

// Verify the MINT signature in the MBR and mount the file system.
BOOL kMount(void){
    MBR* pstMBR;

    kLock(&(gs_stFileSystemManager.stMutex));

    // Read MBR
    if(gs_pfReadHDDSector(TRUE, TRUE, 0, 1, gs_vbTempBuffer) == FALSE){
        kUnlock(&(gs_stFileSystemManager.stMutex));
        return FALSE;
    }

    pstMBR = (MBR*) gs_vbTempBuffer;
    if(pstMBR->dwSignature != FILESYSTEM_SIGNATURE){
        kUnlock(&(gs_stFileSystemManager.stMutex));
        return FALSE;
    }

    gs_stFileSystemManager.bMounted = TRUE;

    // Calculate each sector start LBA Address and Sector Count
    gs_stFileSystemManager.dwReservedSectorCount = pstMBR->dwReservedSectorCount;
    gs_stFileSystemManager.dwClusterLinkAreaStartAddress = 
        pstMBR->dwReservedSectorCount + 1;
    gs_stFileSystemManager.dwClusterLinkAreaSize = pstMBR->dwClusterLinkSectorCount;
    gs_stFileSystemManager.dwDataAreaStartAddress = 
        pstMBR->dwReservedSectorCount + pstMBR->dwClusterLinkSectorCount + 1;
    gs_stFileSystemManager.dwTotalClusterCount = pstMBR->dwTotalClusterCount;

    kUnlock(&(gs_stFileSystemManager.stMutex));
    return TRUE;
}

// Format the HDD with a new MINT file system.
BOOL kFormat(void){
    HDDINFORMATION* pstHDD;
    MBR* pstMBR;
    DWORD dwTotalSectorCount, dwRemainSectorCount;
    DWORD dwMaxClusterCount, dwClusterCount;
    DWORD dwClusterLinkSectorCount;
    DWORD i;

    kLock(&(gs_stFileSystemManager.stMutex));

    pstHDD = (HDDINFORMATION*) gs_vbTempBuffer;
    if(gs_pfReadHDDInformation(TRUE, TRUE, pstHDD) == FALSE){
        kUnlock(&(gs_stFileSystemManager.stMutex));
        return FALSE;
    }
    dwTotalSectorCount = pstHDD->dwTotalSectors;

    dwMaxClusterCount = dwTotalSectorCount / FILESYSTEM_SECTORSPERCLUSTER;

    dwClusterLinkSectorCount = (dwMaxClusterCount + 127) / 128;

    // Read MBR section
    if(gs_pfReadHDDSector(TRUE, TRUE, 0, 1, gs_vbTempBuffer) == FALSE){
        kUnlock(&(gs_stFileSystemManager.stMutex));
        return FALSE;
    }

    // Set Partition and filesystem info
    pstMBR = (MBR*) gs_vbTempBuffer;
    kMemSet(pstMBR->vstPartition, 0, sizeof(pstMBR->vstPartition));
    pstMBR->dwSignature = FILESYSTEM_SIGNATURE;
    pstMBR->dwReservedSectorCount = 0;
    pstMBR->dwClusterLinkSectorCount = dwClusterLinkSectorCount;
    pstMBR->dwTotalClusterCount = dwClusterCount;

    // Write 1-sector on MBR
    if(gs_pfWriteHDDSector(TRUE, TRUE, 0, 1, gs_vbTempBuffer) == FALSE){
        kUnlock(&(gs_stFileSystemManager.stMutex));
        return FALSE;
    }

    // Reset after MBR to Root directory
    kMemSet(gs_vbTempBuffer, 0, 512);
    for(i = 0; i < (dwClusterLinkSectorCount + FILESYSTEM_SECTORSPERCLUSTER);
        i++){
        
        if(i == 0){
            ((DWORD*) (gs_vbTempBuffer))[0] = FILESYSTEM_LASTCLUSTER;
        }
        else{
            ((DWORD*) (gs_vbTempBuffer))[0] = FILESYSTEM_FREECLUSTER; 
        }

        // Write 1-sector
        if(gs_pfWriteHDDSector(TRUE, TRUE, i + 1, 1, gs_vbTempBuffer) == FALSE){
            kUnlock(&(gs_stFileSystemManager.stMutex));
            return FALSE;
        }
    }

    kUnlock(&(gs_stFileSystemManager.stMutex));
    return TRUE;
}

// Read information about the primary master HDD.
BOOL kGetHDDInformation(HDDINFORMATION* pstInformation){
    BOOL bResult;

    kLock(&(gs_stFileSystemManager.stMutex));

    bResult = gs_pfReadHDDInformation(TRUE, TRUE, pstInformation);

    kUnlock(&(gs_stFileSystemManager.stMutex));

    return bResult;
}

// Read one sector from the cluster link table.
BOOL kReadClusterLinkTable(DWORD dwOffset, BYTE* pbBuffer){
    return gs_pfReadHDDSector(TRUE, TRUE, dwOffset + 
            gs_stFileSystemManager.dwClusterLinkAreaStartAddress, 1, pbBuffer);
}

// Write one sector to the cluster link table.
BOOL kWriteClusterLinkTable(DWORD dwOffset, BYTE* pbBuffer){
    return gs_pfWriteHDDSector(TRUE, TRUE, dwOffset + 
            gs_stFileSystemManager.dwClusterLinkAreaStartAddress, 1, pbBuffer);
}

// Read one cluster from the data area.
BOOL kReadCluster(DWORD dwOffset, BYTE* pbBuffer){
    return gs_pfReadHDDSector(TRUE, TRUE, (dwOffset * FILESYSTEM_SECTORSPERCLUSTER) + 
            gs_stFileSystemManager.dwDataAreaStartAddress,
            FILESYSTEM_SECTORSPERCLUSTER, pbBuffer);
}

// Write one cluster to the data area.
BOOL kWriteCluster(DWORD dwOffset, BYTE* pbBuffer){
    return gs_pfWriteHDDSector(TRUE, TRUE, (dwOffset * FILESYSTEM_SECTORSPERCLUSTER) + 
            gs_stFileSystemManager.dwDataAreaStartAddress,
            FILESYSTEM_SECTORSPERCLUSTER, pbBuffer);
}

// Return the index of a free cluster in the cluster link table.
DWORD kFindFreeCluster(void){
    DWORD dwLinkCountInSector;
    DWORD dwLastSectorOffset, dwCurrentSectorOffset;
    DWORD i, j;

    if(gs_stFileSystemManager.bMounted == FALSE){
        return FILESYSTEM_LASTCLUSTER;
    }

    dwLastSectorOffset = gs_stFileSystemManager.dwLastAllocatedClusterLinkSectorOffset;

    // Find empty Cluster since last assign position
    for(i = 0; i < gs_stFileSystemManager.dwClusterLinkAreaSize; i++){
        if((dwLastSectorOffset + i) == 
            (gs_stFileSystemManager.dwClusterLinkAreaSize - 1)){
            dwLinkCountInSector = gs_stFileSystemManager.dwTotalClusterCount % 128;
        }
        else{
            dwLinkCountInSector = 128;
        }

        dwCurrentSectorOffset = (dwLastSectorOffset + i) % 
            gs_stFileSystemManager.dwClusterLinkAreaSize;
        if(kReadClusterLinkTable(dwCurrentSectorOffset, gs_vbTempBuffer) == FALSE){
            return FILESYSTEM_LASTCLUSTER;
        }

        // find empty cluster in sector
        for(j = 0; j < dwLinkCountInSector; j++){
            if(((DWORD*) gs_vbTempBuffer)[j] == FILESYSTEM_FREECLUSTER){
                break;
            }
        }

        // if find emptycluster then return index
        if(j != dwLinkCountInSector){
            gs_stFileSystemManager.dwLastAllocatedClusterLinkSectorOffset = 
                dwCurrentSectorOffset;

            return (dwCurrentSectorOffset * 128) + j;
        }
    }
    return FILESYSTEM_LASTCLUSTER;
}

// Update the link table entry for the given cluster.
BOOL kSetClusterLinkData(DWORD dwClusterIndex, DWORD dwData){
    DWORD dwSectorOffset;

    if(gs_stFileSystemManager.bMounted == FALSE){
        return FALSE;
    }

    dwSectorOffset = dwClusterIndex / 128;

    if(kReadClusterLinkTable(dwSectorOffset, gs_vbTempBuffer) == FALSE){
        return FALSE;
    }

    ((DWORD*) gs_vbTempBuffer)[dwClusterIndex % 128] = dwData;

    if(kWriteClusterLinkTable(dwSectorOffset, gs_vbTempBuffer) == FALSE){
        return FALSE;
    }

    return TRUE;
}

// Read the link table entry for the given cluster.
BOOL kGetCLusterLinkData(DWORD dwClusterIndex, DWORD* pdwData){
    DWORD dwSectorOffset;

    if(gs_stFileSystemManager.bMounted == FALSE){
        return FALSE;
    }

    dwSectorOffset = dwClusterIndex / 128;

    if(dwSectorOffset > gs_stFileSystemManager.dwClusterLinkAreaSize){
        return FALSE;
    }

    if(kReadClusterLinkTable(dwSectorOffset, gs_vbTempBuffer) == FALSE){
        return FALSE;
    }

    *pdwData = ((DWORD*) gs_vbTempBuffer)[dwClusterIndex % 128];
    return TRUE;
}

// Return the index of the first free entry in the root directory.
int kFindFreeDirectoryEntry(void){
    DIRECTORYENTRY* pstEntry;
    int i;

    if(gs_stFileSystemManager.bMounted == FALSE){
        return -1;
    }

    if(kReadCluster(0, gs_vbTempBuffer) == FALSE){
        return -1;
    }

    pstEntry = (DIRECTORYENTRY*) gs_vbTempBuffer;

    for(i = 0; i < FILESYSTEM_MAXDIRECTORYENTRYCOUNT; i++){
        if(pstEntry[i].dwStartClusterIndex == 0){
            return i;
        }
    }
    return -1;
}

// Write the root directory entry at the given index.
BOOL kSetDirectoryEntryData(int iIndex, DIRECTORYENTRY* pstEntry){
    DIRECTORYENTRY* pstRootEntry;

    if((gs_stFileSystemManager.bMounted == FALSE) ||
        (iIndex < 0) || (iIndex >= FILESYSTEM_MAXDIRECTORYENTRYCOUNT)){
        return FALSE;
    }

    if(kReadCluster(0, gs_vbTempBuffer) == FALSE){
        return FALSE;
    }

    pstRootEntry = (DIRECTORYENTRY*) gs_vbTempBuffer;
    kMemCpy(pstRootEntry + iIndex, pstEntry, sizeof(DIRECTORYENTRY));

    if(kWriteCluster(0, gs_vbTempBuffer) == FALSE){
        return FALSE;
    }
    return TRUE;
}

// Copy the root directory entry at the given index to the output buffer.
BOOL kGetDirectoryEntryData(int iIndex, DIRECTORYENTRY* pstEntry){
    DIRECTORYENTRY* pstRootEntry;

    if((gs_stFileSystemManager.bMounted == FALSE) ||
        (iIndex < 0) || (iIndex >= FILESYSTEM_MAXDIRECTORYENTRYCOUNT)){
        return FALSE;
    }

    if(kReadCluster(0, gs_vbTempBuffer) == FALSE){
        return FALSE;
    }
    
    pstRootEntry = (DIRECTORYENTRY*) gs_vbTempBuffer;
    kMemCpy(pstEntry, pstRootEntry + iIndex, sizeof(DIRECTORYENTRY));

    return TRUE;
}

// Copy the first root directory entry with the given name prefix and return its index.
int kFindDirectoryEntry(const char* pcFileName, DIRECTORYENTRY* pstEntry){
    DIRECTORYENTRY* pstRootEntry;
    int i;
    int iLength;

    if((gs_stFileSystemManager.bMounted == FALSE)){
        return -1;
    }

    if(kReadCluster(0, gs_vbTempBuffer) == FALSE){
        return -1;
    }

    iLength = kStrLen(pcFileName);

    pstRootEntry = (DIRECTORYENTRY*) gs_vbTempBuffer;
    for(i = 0; i < FILESYSTEM_MAXDIRECTORYENTRYCOUNT; i++){
        if(kMemCmp(pstRootEntry[i].vcFileName, pcFileName, iLength) == 0){
            kMemCpy(pstEntry, pstRootEntry + i, sizeof(DIRECTORYENTRY));
            return i;
        }
    }
    return -1;
}

// Copy the file system manager state to the output buffer.
void kGetFileSystemInformation(FILESYSTEMMANAGER* pstManager){
    kMemCpy(pstManager, &gs_stFileSystemManager, sizeof(gs_stFileSystemManager));
}