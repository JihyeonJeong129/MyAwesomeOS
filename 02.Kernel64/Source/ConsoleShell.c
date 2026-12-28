#include "ConsoleShell.h"
#include "Console.h"
#include "Keyboard.h"
#include "Utility.h"
#include "PIT.h"
#include "AssemblyUtility.h"
#include "RTC.h"
#include "Task.h"
#include "Synchronization.h"
#include "DynamicMemory.h"
#include "HardDisk.h"
#include "FileSystem.h"

// Define the command table
SHELLCOMMANDENTRY gs_vstCommandTable[] = {
    {"help", "Show Help", kHelp},
    {"clear", "Clear Screen", kClearShell},
    {"totalram", "Show Total RAM Size", kShowTotalRAMSize},
    {"strtodhtest", "String to Decimal/Hex Test", kStringToDecimalHexTest},
    {"shutdown", "Shutdown And Reboot", kShutdown},
    {"settimer", "Set PIT Controller Counter0 to Desired Value", kSetTimer},
    {"wait", "Wait Using PIT Controller", kWaitUsingPITCommand},
    {"rdtsc", "Read Time Stamp Counter", kReadTimeStampCounter},
    {"cpuspeed", "Measure Processor Speed", kMeasureProcessorSpeed},
    {"showtime", "Show Date And Time", kShowDateAndTime},
    {"createtask", "Create Test Task ex)createtask 1(type) 10(count)", kCreateTestTask},
    {"changepriority", "Change Task Priority ex)changepriority 1(ID) 2(priority)", kChangeTaskPriority},
    {"showtask", "Show Task List", kShowTaskList},
    {"killtask", "End Task ex)killtask 1(ID) or 0xffffffff(All Task)", kKillTask},
    {"cpuload", "Show Processor Load", kCPULoad},
    {"testmutex", "Test Mutex Function", kTestMutex},
    {"testthread", "Test Thread And Process Function", kTestThread},
    {"testpie", "Test PIE Calculation", kTestPIE},
    {"dynamicmeminfo", "Show Dynamic Memory Information", kShowDynamicMemoryInformation},
    {"testseqalloc", "Test Sequential Allocation & Free", kTestSequentialAllocation},
    {"testranalloc", "Test Random Allocation & Free", kTestRandomAllocation},
    {"hddinfo", "Show HDD Information", kShowHDDInformation},
    {"readsector", "Read HDD Sector, ex)readsector 0(LBA) 10(count)", kReadSector},
    {"writesector", "write HDD Sector, ex)writesector 0(LBA) 10(count)", kWriteSector},
    {"mounthdd", "Mount HDD", kMountHDD},
    {"formathdd", "Format HDD", kFormatHDD},
    {"filesysteminfo", "Show File System Information", kShowFileSystemInformation},
    {"createfile", "Create File, ex)createfile a.txt", kCreateFileInRootDirectory},
    {"deletefile", "Delete File, ex)deletefile a.txt", kDeleteFileInRootDirectory},
    {"dir", "Show Directory", kShowRootDirectory},
};


// shell Main function
void kStartConsoleShell(void) {
    char vcCommandBuffer[CONSOLESHELL_MAXCOMMANDBUFFERCOUNT];
    int iCommandBufferIndex = 0;
    BYTE bKey;
    int iCursorX, iCursorY;

    // Print the prompt message
    kPrintf(CONSOLESHELL_PROMPTMESSAGE);

    while(1)
    {
        // Get the key from the keyboard
        bKey = kGetCh();

        // Handle backspace
        if (bKey == KEY_BACKSPACE) {
            if (iCommandBufferIndex > 0) {
                iCommandBufferIndex--;
                kGetCursor(&iCursorX, &iCursorY);
                if (iCursorX == 0) {
                    iCursorX = CONSOLE_WIDTH;
                    iCursorY--;
                }
                iCursorX--;
                kPrintStringXY(iCursorX, iCursorY, " ");
                kSetCursor(iCursorX, iCursorY);
            }
        }

        // Handle enter key
        else if (bKey == KEY_ENTER) {
            kPrintf("\n");
            
            if(iCommandBufferIndex > 0) {
                vcCommandBuffer[iCommandBufferIndex] = '\0';
                kExecuteCommand(vcCommandBuffer);
            }

            iCommandBufferIndex = 0;
            kPrintf("%s", CONSOLESHELL_PROMPTMESSAGE);
            kMemSet(vcCommandBuffer, '\0', CONSOLESHELL_MAXCOMMANDBUFFERCOUNT);
        }

        else if (bKey == KEY_LSHIFT || bKey == KEY_RSHIFT ||
                 bKey == KEY_CAPSLOCK || bKey == KEY_NUMLOCK ||
                 bKey == KEY_SCROLLLOCK) {
            // Ignore these keys
            ;
        }

        // Handle other keys
        else {

            if (bKey == KEY_TAB) {
                bKey = ' ';
            }

            if (iCommandBufferIndex < CONSOLESHELL_MAXCOMMANDBUFFERCOUNT - 1) {
                vcCommandBuffer[iCommandBufferIndex++] = bKey;
                kPrintf("%c", bKey);
            }
        }
    }
}


// Execute the command
void kExecuteCommand(const char* pcCommandBuffer) {
    int i;
    int iSpaceIndex;
    int iCommandBufferLength;
    int iCommandLength;
    int iCommandCount;

    iCommandBufferLength = kStrLen(pcCommandBuffer);

    for (iSpaceIndex = 0; iSpaceIndex < iCommandBufferLength; iSpaceIndex++) {
        if (pcCommandBuffer[iSpaceIndex] == ' ') {
            break;
        }
    }

    iCommandLength = iSpaceIndex;
    iCommandCount = sizeof(gs_vstCommandTable) / sizeof(SHELLCOMMANDENTRY);

    for (i = 0; i < iCommandCount; i++) {
        iCommandLength = kStrLen(gs_vstCommandTable[i].pcCommand);

        if ((iCommandLength == iSpaceIndex) &&
            (kMemCmp(gs_vstCommandTable[i].pcCommand, pcCommandBuffer, 
                iSpaceIndex) == 0)) {
            if (iSpaceIndex < iCommandBufferLength) {
                iSpaceIndex++;
            }
            gs_vstCommandTable[i].pfFunction(pcCommandBuffer + iSpaceIndex);
            break;
        }
    }

    if (i >= iCommandCount) {
        kPrintf("'%s' is not found.\n", pcCommandBuffer);
    }
}

// Initialize the parameter list
void kInitializeParameter(PARAMETERLIST* pstList, const char* pcParameter) {
    pstList->pcBuffer = pcParameter;
    pstList->iLength = kStrLen(pcParameter);
    pstList->iCurrentPosition = 0;
}

// Return parameter contests and length
int kGetNextParameter(PARAMETERLIST* pstList, char* pcParameter) {
    int i;
    int iLength;

    if (pstList->iLength <= 0 || pstList->iCurrentPosition >= pstList->iLength) {
        return 0;
    }

    for (i = pstList->iCurrentPosition; i < pstList->iLength; i++) {
        if (pstList->pcBuffer[i] == ' ') {
            break;
        }
    }

    iLength = i - pstList->iCurrentPosition;

    kMemCpy(pcParameter, pstList->pcBuffer + pstList->iCurrentPosition, iLength);
    pcParameter[iLength] = '\0';

    pstList->iCurrentPosition += (iLength + 1);

    return iLength;
}

// Show help for all commands
static void kHelp(const char* pcParameter) {
    int i;
    int iCommandCount;
    int iCursorX, iCursorY;
    int iLength, iMaxCommandLength = 0;

    kPrintf("=====================================================\n");
    kPrintf("        MyAwesomeOS Shell Help (Version 0.1)\n");
    kPrintf("=====================================================\n");

    iCommandCount = sizeof(gs_vstCommandTable) / sizeof(SHELLCOMMANDENTRY);

    for (i = 0; i < iCommandCount; i++) {
        iLength = kStrLen(gs_vstCommandTable[i].pcCommand);

        if (iLength > iMaxCommandLength) {
            iMaxCommandLength = iLength;
        }
    }

    for (i = 0; i < iCommandCount; i++) {
        kPrintf("%s", gs_vstCommandTable[i].pcCommand);
        kGetCursor(&iCursorX, &iCursorY);

        kSetCursor(iMaxCommandLength, iCursorY);
        kPrintf("  -  %s\n", gs_vstCommandTable[i].pcHelp);

        // if content too mamy; show separate
        if((i != 0) && ((i % 20) == 0)){
            kPrintf("Press any key to continue... ('q' is exit) : ");
            if(kGetCh() == 'q'){
                kPrintf("\n");
                break;
            }
            kPrintf("\n");
        }
    }
}

// Clear the console screen
static void kClearShell(const char* pcParameter) {
    kClearConsole();
}

// Show total RAM size
static void kShowTotalRAMSize(const char* pcParameter) {
    kPrintf("Total RAM Size = %d MB\n", kGetTotalRAMSize());
}

// Test string to decimal and hex conversion
static void kStringToDecimalHexTest(const char* pcParameter) {
    char vcParameter[100];
    int iLength;
    PARAMETERLIST stList;
    int iCount = 0;
    long lValue;

    // Initialize the parameter list
    kInitializeParameter(&stList, pcParameter);

    while (1) {
        iLength = kGetNextParameter(&stList, vcParameter);

        if (iLength == 0) {
            break;
        }

        kPrintf("Param %d = '%s', Length = %d, ", iCount + 1, vcParameter, iLength);

        if (kMemCmp(vcParameter, "0x", 2) == 0) {
            lValue = kAToI(vcParameter + 2, 16);
            kPrintf("HEX Value = %q\n", lValue);
        } else {
            lValue = kAToI(vcParameter, 10);
            kPrintf("Decimal Value = %d\n", lValue);
        }

        iCount++;
    }
}

// Reboot the system
static void kShutdown(const char* pcParameter) {
    kPrintf("System Shutdown Start...\n");
    kPrintf("Press Any Key To Reboot PC...");
    kGetCh();
    kReboot();
}

static void kSetTimer(const char* pcParameter) {
    char vcParameter[100];
    PARAMETERLIST stList;
    int iLength;
    long lValue;
    BOOL bPeriodic;

    kInitializeParameter(&stList, pcParameter);

    iLength = kGetNextParameter(&stList, vcParameter);

    if (iLength == 0) {
        kPrintf("ex) settimer 100(ms)\n");
        return;
    }

    lValue = kAToI(vcParameter, 10);

    if(kGetNextParameter(&stList, vcParameter) == 0) {
        kPrintf("ex) settimer 100(ms)\n");
        return;
    }

    bPeriodic = kAToI(vcParameter, 10);

    kInitializePIT(MSTOCOUNT(lValue), bPeriodic);
    kPrintf("Time %d ms, Periodic Mode = %d\n", lValue, bPeriodic);
}

// Wait using PIT
static void kWaitUsingPITCommand(const char* pcParameter) {
    char vcParameter[100];
    PARAMETERLIST stList;
    int iLength;
    long lMillisecond;
    int i;

    kInitializeParameter(&stList, pcParameter);

    if (kGetNextParameter(&stList, vcParameter) == 0)
    {
        kPrintf("ex) wait 100(ms)\n");
        return;
    }

    lMillisecond = kAToI(vcParameter, 10);
    kPrintf("Wait %d ms...", lMillisecond);

    for (i = 0; i < lMillisecond / 30; i++) {
        kWaitUsingPIT(MSTOCOUNT(30));
    }

    kWaitUsingPIT(MSTOCOUNT(lMillisecond % 30));
    kEnableInterrupt();

    kPrintf("%d sleep complete\n", lMillisecond);

    kInitializePIT(MSTOCOUNT(1), TRUE);
}
 
// Read Time Stamp Counter
static void kReadTimeStampCounter(const char* pcParameter) {
    QWORD qwTSC;

    qwTSC = kReadTSC();
    kPrintf("Time Stamp Counter Value = %q\n", qwTSC);
}

// Measure Processor Speed
static void kMeasureProcessorSpeed(const char* pcParameter) {
    int i;
    QWORD qwLastTSC, qwTotalTSC = 0;

    kPrintf("Now Measuring.");

    kDisableInterrupt();

    for (i = 0; i < 200; i++) {
        qwLastTSC = kReadTSC();
        kWaitUsingPIT(MSTOCOUNT(50));
        qwTotalTSC += kReadTSC() - qwLastTSC;

        kPrintf(".");
    }

    kInitializePIT(MSTOCOUNT(1), TRUE);

    kEnableInterrupt();
    kPrintf("\nCPU Speed = %d MHz\n", qwTotalTSC / 10000000);
}

// Show Date and Time
static void kShowDateAndTime(const char* pcParameter) {

    BYTE bSecond, bMinute, bHour;
    BYTE bDayOfWeek, bDayOfMonth, bMonth;
    WORD wYear;

    // Read the current date and time from CMOS
    kReadRTCTime(&bHour, &bMinute, &bSecond);
    kReadRTCDate(&wYear, &bMonth, &bDayOfMonth, &bDayOfWeek);

    kPrintf("Date: %d/%d/%d\n", wYear, bMonth, bDayOfMonth);
    kPrintf("Time: %d:%d:%d\n", bHour, bMinute, bSecond);
}

// Define TCB and stack for test task
static TCB gs_vstTask[2] = {0, };
static QWORD gs_vstStack[1024] = {0, };

// Create Test Task
static void kTestTask(void) {
    int i = 0;

    while (1) {
        kPrintf("[%d] This message is from kTestTask. Press any key to switch "
            "kConsoleShell.\n", i++);
        
        kGetCh();

        kSwitchContext(&(gs_vstTask[1].stContext), &(gs_vstTask[0].stContext));
    }
}

// Create Test Task and Excute Multitasking
static void kCreateTestTask(const char* pcParameter) {
    PARAMETERLIST stList;
    char vcType[30];
    char vcCount[30];
    int i = 0;
    int iCount;
    int iClearStartOffset;
    int iClearCount;
    BOOL bPreviousInterruptFlag;
    CHARACTER* pstScreen = (CHARACTER*)CONSOLE_VIDEOMEMORYADDRESS;

    kInitializeParameter(&stList, pcParameter);
    kGetNextParameter(&stList, vcType);
    kGetNextParameter(&stList, vcCount);
    iCount = kAToI(vcCount, 10);

    switch(kAToI(vcType, 10)) {
        case 1:
            for(i=0; i<iCount; i++) {
               if(kCreateTask(TASK_FLAGS_LOW | TASK_FLAGS_THREAD, 0, 0,
                    (QWORD)kTestTask1) == NULL) {
                   break;
               }
            }
            kPrintf("Task1 %d Created\n", i);
            break;
            
        case 2:
        default:
            for(i=0; i<iCount; i++) {
                if(kCreateTask(TASK_FLAGS_LOW | TASK_FLAGS_THREAD, 0, 0,
                    (QWORD)kTestTask2) == NULL) {
                    break;
                }
            }
            
            kPrintf("Task2 %d Created\n", i);
            break;
    }
}

// Task 1
static void kTestTask1(void)
{
    BYTE bData;
    int i = 0, iX = 0, iY = 0, iMargin, j;
    CHARACTER* pstScreen = (CHARACTER*) CONSOLE_VIDEOMEMORYADDRESS;
    TCB* pstRunningTask;


    pstRunningTask = kGetRunningTask();
    iMargin = (pstRunningTask->qwID & 0xFFFFFFFF) % 10;

    for (j = 0; j < 20000; j++)
    {
        switch (i)
        {
        case 0:
            iX++;
            if (iX >= (CONSOLE_WIDTH - iMargin))
            {
                i = 1;
            }
            break;

        case 1:
            iY++;
            if (iY >= (CONSOLE_HEIGHT - iMargin))
            {
                i = 2;
            }
            break;

        case 2:
            iX--;
            if (iX < iMargin)
            {
                i = 3;
            }
            break;

        case 3:
            iY--;
            if (iX < iMargin)
            {
                i = 0;
            }
            break;
        }

        pstScreen[iY * CONSOLE_WIDTH + iX].bCharacter = bData;
        pstScreen[iY * CONSOLE_WIDTH + iX].bAttribute = bData & 0x0F;
        bData++;

        // kSchedule();
    }

    kExitTask();
}


// Task 2
static void kTestTask2(void)
{
    int i = 0, iOffset;
    CHARACTER* pstScreen = (CHARACTER*) CONSOLE_VIDEOMEMORYADDRESS;
    TCB* pstRunningTask;
    char vcData[4] = { '-', '\\', '|', '/' };

    pstRunningTask = kGetRunningTask();
    // Reserve the last row for task activity indicators.  Shell output uses
    // only the rows above it, so scrolling cannot move these indicators.
    iOffset = (CONSOLE_WIDTH * (CONSOLE_HEIGHT - 1)) +
        (((pstRunningTask->qwID & 0xFFFFFFFF) * 2) % CONSOLE_WIDTH);

    while (1)
    {
        pstScreen[iOffset].bCharacter = vcData[i % 4];

        pstScreen[iOffset].bAttribute = (iOffset % 15) + 1;
        i++;

        // kSchedule();
    }
}

// Change Task Priority
static void kChangeTaskPriority(const char* pcParameter) {
    PARAMETERLIST stList;
    char vcID[30];
    char vcPriority[30];
    BYTE bPriority;
    QWORD qwID;

    kInitializeParameter(&stList, pcParameter);
    kGetNextParameter(&stList, vcID);
    kGetNextParameter(&stList, vcPriority);

    if (kMemCmp(vcID, "0x", 2) == 0) {
        qwID = kAToI(vcID + 2, 16);
    } 
    
    else {
        qwID = kAToI(vcID, 10);
    }

    bPriority = kAToI(vcPriority, 10);

    kPrintf("Change Task Priority ID [0x%q] to Priority [%d]\n", qwID, bPriority);

    if (kChangePriority(qwID, bPriority) == TRUE) {
        kPrintf("Change Task Priority Success\n");
    } 
    
    else {
        kPrintf("Change Task Priority Fail\n");
    }
}

// Print Task information
static void kShowTaskList(const char* pcParameter) {
    TCB* pstTask;
    int i = 0;
    int iCount = 0;

    kPrintf("=========== Task Total Count [%d] ===========\n", kGetReadyTaskCount());

    for(i=0; i < TASK_MAXCOUNT; i++) {
        pstTask = kGetTCBInTCBPool(i);
        if(pstTask->qwID >> 32 != 0)
        {
            if ((iCount != 0) && (iCount % 10 == 0)) {
                kPrintf("Press any key to continue... ('q' is exit) : ");
                if (kGetCh() == 'q') {
                    kPrintf("\n");
                    break;
                }
                kPrintf("\n");
            }

            kPrintf("[%d] Task ID[0x%q], Priority[%d], Flags[0x%q], Thread[%d]\n", 1+iCount++,
                pstTask->qwID, GETPRIORITY(pstTask->qwFlags), pstTask->qwFlags,
                list_count(&pstTask->stChildThreadList));
            kPrintf("       Parent PID[0x%q], Memory Address[0x%q], Size[0x%q]\n",
                            pstTask->qwParentProcessID, pstTask->pvMemoryAddress,
                            pstTask->qwMemorySize);
        }
    }
}


static BOOL kParseTaskID(const char* pcBuffer, QWORD* pqwTaskID) {
    QWORD qwValue;
    QWORD qwDigit;
    QWORD qwMaxValue;
    int i;
    int iRadix;

    qwValue = 0;
    qwMaxValue = (QWORD)-1;
    i = 0;
    iRadix = 10;

    if((pcBuffer[0] == '0') &&
       ((pcBuffer[1] == 'x') || (pcBuffer[1] == 'X'))) {
        i = 2;
        iRadix = 16;
    }

    if(pcBuffer[i] == '\0') {
        return FALSE;
    }

    for( ; pcBuffer[i] != '\0'; i++) {
        if((pcBuffer[i] >= '0') && (pcBuffer[i] <= '9')) {
            qwDigit = pcBuffer[i] - '0';
        }
        else if((iRadix == 16) && (pcBuffer[i] >= 'A') &&
                (pcBuffer[i] <= 'F')) {
            qwDigit = pcBuffer[i] - 'A' + 10;
        }
        else if((iRadix == 16) && (pcBuffer[i] >= 'a') &&
                (pcBuffer[i] <= 'f')) {
            qwDigit = pcBuffer[i] - 'a' + 10;
        }
        else {
            return FALSE;
        }

        if(qwDigit >= (QWORD)iRadix) {
            return FALSE;
        }

        if(qwValue > ((qwMaxValue - qwDigit) / iRadix)) {
            return FALSE;
        }

        qwValue = (qwValue * iRadix) + qwDigit;
    }

    *pqwTaskID = qwValue;
    return TRUE;
}


// End child threads first so their result can be printed before the prompt.
static BOOL kEndTaskFromConsoleShell(TCB* pstTask) {
    LISTHEAD* pstThreadLink;
    TCB* pstChildThread;
    QWORD qwTaskID;
    QWORD qwChildThreadID;

    qwTaskID = pstTask->qwID;

    if(pstTask->qwFlags & TASK_FLAGS_PROCESS) {
        while(list_empty(&pstTask->stChildThreadList) == FALSE) {
            pstThreadLink = pstTask->stChildThreadList.pstNext;
            pstChildThread = list_entry(pstThreadLink, TCB, stThreadLink);
            qwChildThreadID = pstChildThread->qwID;

            if(kEndTask(qwChildThreadID) == FALSE) {
                kPrintf("Child Thread ID [0x%q] End Fail\n", qwChildThreadID);
                return FALSE;
            }

            while(kIsTaskExist(qwChildThreadID) == TRUE) {
                kSchedule();
            }

            kPrintf("Child Thread ID [0x%q] End Success\n", qwChildThreadID);
        }
    }

    if(kEndTask(qwTaskID) == FALSE) {
        return FALSE;
    }

    while(kIsTaskExist(qwTaskID) == TRUE) {
        kSchedule();
    }

    return TRUE;
}


// Terminate Task
static void kKillTask(const char* pcParameter) {
    PARAMETERLIST stList;
    char vcID[30];
    QWORD qwID;
    TCB* pstTCB;
    BOOL bProcess;

    kInitializeParameter(&stList, pcParameter);
    if((kGetNextParameter(&stList, vcID) == 0) ||
       (kParseTaskID(vcID, &qwID) == FALSE)) {
        kPrintf("Usage: killtask TaskID | 0xFFFFFFFF\n");
        return;
    }

    if (qwID != 0xFFFFFFFF) {

        pstTCB = kGetTCBInTCBPool(GETTCBOFFSET(qwID));
        if ((pstTCB != NULL) && (pstTCB->qwID >> 32 != 0) &&
            ((pstTCB->qwFlags & TASK_FLAGS_SYSTEM) == 0)) {
            qwID = pstTCB->qwID;
            bProcess = ((pstTCB->qwFlags & TASK_FLAGS_PROCESS) != 0);

            kPrintf("Kill Task ID [0x%q]%s", qwID,
                    (bProcess == TRUE) ? "\n" : " ");

            if(kEndTaskFromConsoleShell(pstTCB) == TRUE) {
                kPrintf("Kill Task Success\n");
            }

            else {
                kPrintf("Kill Task Fail\n");
            }
        }
        else{
            kPrintf("Task does not exist or task is system task\n");
        }
    } 
    else {
        for (int i = 0; i < TASK_MAXCOUNT; i++) {
            TCB* pstTask = kGetTCBInTCBPool(i);
            if ((pstTask->qwID >> 32 != 0) && ((pstTask->qwFlags & TASK_FLAGS_SYSTEM) == 0x00)) {
                qwID = pstTask->qwID;
                bProcess = ((pstTask->qwFlags & TASK_FLAGS_PROCESS) != 0);

                kPrintf("Kill Task ID [0x%q]%s", qwID,
                        (bProcess == TRUE) ? "\n" : " ");
                if(kEndTaskFromConsoleShell(pstTask) == TRUE) {
                    kPrintf("Kill Task Success\n");
                } 
                
                else {
                    kPrintf("Kill Task Fail\n");
                }
            }
        }
    }
}


// Show CPU Load
static void kCPULoad(const char* pcParameter) {
    kPrintf("Processor Load: %d%%\n",kGetProcessorLoad());
}


static MUTEX gs_stMutex;
static volatile QWORD gs_qwAdder;

static void kPrintNumberTask(void) {
    int i;
    int j;
    QWORD qwTickCount;

    qwTickCount = kGetTickCount();
    while (kGetTickCount() - qwTickCount < 50) {
        kSchedule();
    }

    for (i = 0; i < 5; i++) {
        kLock(&gs_stMutex);
        kPrintf("Task ID [0x%q] Value [%d]\n", kGetRunningTask()->qwID, gs_qwAdder);
        gs_qwAdder += 1;
        kUnlock(&gs_stMutex);

        for (j = 0; j < 30000; j++) {
            ;
        }
    }

    qwTickCount = kGetTickCount();
    while (kGetTickCount() - qwTickCount < 1000) {
        kSchedule();
    }

    kExitTask();
}

static void kTestMutex(const char* pcParameter) {
    int i;

    kInitializeMutex(&gs_stMutex);
    gs_qwAdder = 1;

    for (i = 0; i < 3; i++) {
        kCreateTask(TASK_FLAGS_LOW | TASK_FLAGS_THREAD, 0, 0, (QWORD)kPrintNumberTask);
    }

    kPrintf("Wait Util %d Task End...\n", i);
    kGetCh();
}

static void kCreateThreadTask(void) {
    int i;
    for (i = 0; i < 3; i++) {
        kCreateTask(TASK_FLAGS_LOW | TASK_FLAGS_THREAD, 0, 0, (QWORD)kTestTask2);
    }

    while (1) {
        kSleep(1);
    }
}

static void kTestThread(const char* pcParameterBuffer) {
    TCB* pstProcess;

    (void)pcParameterBuffer;

    pstProcess = kCreateTask(TASK_FLAGS_LOW | TASK_FLAGS_PROCESS, (void *)0xEEEEEEEE, 0x1000,
                            (QWORD)kCreateThreadTask);

    if(pstProcess == NULL) {
        kPrintf("Process Create Fail\n");
    }
    else {
        kPrintf("Process Create Success: [0x%q]\n", pstProcess->qwID);
    }
}

static volatile QWORD gs_qwRandomValue = 0;

QWORD kRandom(void) {
    gs_qwRandomValue =
        (gs_qwRandomValue * 412153 + 5571031) >> 16;

    return gs_qwRandomValue;
}

static void kFPUTestTask(void) {
    double dValue1;
    double dValue2;
    TCB* pstRunningTask;
    QWORD qwCount = 0;
    QWORD qwRandomValue;
    int i;
    int iOffset;
    char vcData[4] = {'-', '\\', '|', '/'};
    CHARACTER* pstScreen = (CHARACTER*) CONSOLE_VIDEOMEMORYADDRESS;

    pstRunningTask = kGetRunningTask();

    iOffset = (pstRunningTask->qwID & 0xFFFFFFFF) * 2;
    iOffset = CONSOLE_WIDTH * CONSOLE_HEIGHT - 
        (iOffset % (CONSOLE_WIDTH - CONSOLE_HEIGHT));

    while(1){
        dValue1 = 1;
        dValue2 = 1;

        for(i=0; i<10; i++){
            qwRandomValue = kRandom();
            dValue1 *= (double) qwRandomValue;
            dValue2 *= (double) qwRandomValue;

            kSleep(1);

            qwRandomValue = kRandom();
            dValue1 /= (double) qwRandomValue;
            dValue2 /= (double) qwRandomValue;
        }

        if(dValue1 != dValue2){
            kPrintf("Value is Not same. [%f] != [%f]\n, dValue1, dValue2");
            break;
        }

        qwCount++;

        pstScreen[iOffset].bCharacter = vcData[qwCount % 4];
        pstScreen[iOffset].bAttribute = (iOffset % 15) + 1;
    }
}

static void kTestPIE(const char* pcParameterBuffer){
    double dResult;
    int i;

    kPrintf("PIE Calculation Test\n");
    kPrintf("Result: 355 / 113 = ");
    dResult = (double) 355 / 113;
    kPrintf("%d.%d%d\n", (QWORD)dResult, ((QWORD)(dResult * 10) % 10),
            ((QWORD)(dResult * 100) % 10));

    for(i=0; i<100; i++){
        kCreateTask(TASK_FLAGS_LOW | TASK_FLAGS_THREAD, 0, 0, (QWORD)kFPUTestTask);
    }
}

// show Dynamic memory allocation information
static void kShowDynamicMemoryInformation(const char* pcParameterBuffer){
    QWORD qwStartAddress, qwTotalSize, qwMetaSize, qwUsedSize;

    kGetDynamicMemoryInformation(&qwStartAddress, &qwTotalSize, &qwMetaSize,
            &qwUsedSize);

    kPrintf("========= Dynamic Memory Information ==========\n");
    kPrintf("Start Address: [0x%Q]\n", qwStartAddress);
    kPrintf("Total Size:    [0x%Q]byte, [%d]MB\n", qwTotalSize,
            qwTotalSize / 1024 / 1024);
    kPrintf("Meta Size:     [0x%Q]byte, [%d]KB\n", qwMetaSize,
            qwMetaSize / 1024);
    kPrintf("Used Size      [0x%Q]byte, [%d]KB\n", qwUsedSize, qwUsedSize / 1024);
}

// All block sequential allocation and free test
static void kTestSequentialAllocation(const char* pcParameterBuffer){
    DYNAMICMEMORY* pstMemory;
    long i, j, k;
    QWORD* pqwBuffer;

    kPrintf("============ Dynamic Memory Test =============\n");
    pstMemory = kGetDynamicMemoryManager();

    for(i=0; i<pstMemory->iMaxLevelCount; i++){
        kPrintf("Block List [%d] Test Start\n", i);
        kPrintf("Allocation And Compare: ");

        for(j=0; j < (pstMemory->iBlockCountOfSmallestBlock >> i); j++){
            pqwBuffer = kAllocateMemory(DYNAMICMEMORY_MIN_SIZE << i);
            if(pqwBuffer == NULL){
                kPrintf("\nAllocation Fail\n");
                return;
            }

            for(k=0; k<(DYNAMICMEMORY_MIN_SIZE << i) / 8; k++){
                pqwBuffer[k] = k;
            }

            for(k=0; k<(DYNAMICMEMORY_MIN_SIZE << i) / 8; k++){
                if(pqwBuffer[k] != k){
                    kPrintf("\nCompare Fail\n");
                    return;
                }
            }
            // Print progressbar
            kPrintf(".");
        }

        kPrintf("\nFree: ");
        for(j=0; j<(pstMemory->iBlockCountOfSmallestBlock >> i); j++){
            if(kFreeMemory((void*) (pstMemory->qwStartAddress + 
                        (DYNAMICMEMORY_MIN_SIZE << i) * j)) == FALSE){

                kPrintf("\nFree Fail\n");
                return;
            }
            // Print progressbar
            kPrintf("."); 
        }
        kPrintf("\n");
    }
    kPrintf("Test Complete~!!!\n");
}

// Allocate random-sized blocks, verify matching data in both halves,
// and free each block before repeating the test.
static void kRandomAllocationTask(void){
    TCB* pstTask;
    QWORD qwMemorySize;
    char vcBuffer[200];
    BYTE* pbAllocationBuffer;
    int i, j;
    int iY;

    pstTask = kGetRunningTask();
    iY = (pstTask->qwID) % 15 + 9;

    for(j=0; j<10; j++){
        do{
            qwMemorySize = ((kRandom() % (32 * 1024)) + 1) * 1024;
            pbAllocationBuffer = kAllocateMemory(qwMemorySize);

            if(pbAllocationBuffer == 0){
                kSleep(1);
            }
        } while(pbAllocationBuffer == 0);

        kSPrintf(vcBuffer, "|Address: [0x%Q] Size: [0x%Q] Allocation Success",
                pbAllocationBuffer, qwMemorySize);
        kPrintStringXY(20, iY, vcBuffer);
        kSleep(200);

        kSPrintf(vcBuffer, "|Address: [0x%Q] Size: [0x%Q] Data Write...",
                pbAllocationBuffer, qwMemorySize);
        kPrintStringXY(20, iY, vcBuffer);
        for(i=0; i<qwMemorySize / 2; i++){
            pbAllocationBuffer[i] = kRandom() & 0xFF;
            pbAllocationBuffer[i + (qwMemorySize / 2)] = pbAllocationBuffer[i];
        }
        kSleep(200);

        kSPrintf(vcBuffer, "|Address: [0x%Q] Size: [0x%Q] Data Verify..",
                pbAllocationBuffer, qwMemorySize);
        kPrintStringXY(20, iY, vcBuffer);
        for(i=0; i<qwMemorySize / 2; i++){
            if(pbAllocationBuffer[i] != pbAllocationBuffer[i + (qwMemorySize / 2)]){
                kPrintf("Task ID[0x%Q] Verify Fail\n", pstTask->qwID);
                kExitTask();
            }
        }
        kFreeMemory(pbAllocationBuffer);
        kSleep(200);
    }
    kExitTask();
}

// Create test threads to run the random allocation test concurrently.
static void kTestRandomAllocation(const char* pcParameterBuffer){
    int i;

    for(i=0; i<1000; i++){
        kCreateTask(TASK_FLAGS_LOWEST | TASK_FLAGS_THREAD, 0, 0, (QWORD)kRandomAllocationTask);
    }
}

// Parse the starting LBA and sector count for a disk command
static BOOL kGetHDDSectorParameters(const char* pcParameterBuffer, DWORD* pdwLBA,
        int* piSectorCount) {
    PARAMETERLIST stList;
    char vcParameter[CONSOLESHELL_MAXCOMMANDBUFFERCOUNT];
    QWORD vqwValue[2];
    int i, j;
    int iLength;

    kInitializeParameter(&stList, pcParameterBuffer);
    if (stList.iLength >= sizeof(vcParameter)) {
        return FALSE;
    }

    for (i = 0; i < 2; i++) {
        iLength = kGetNextParameter(&stList, vcParameter);
        if ((iLength == 0) || (iLength > 9)) {
            return FALSE;
        }

        for (j = 0; j < iLength; j++) {
            if ((vcParameter[j] < '0') || (vcParameter[j] > '9')) {
                return FALSE;
            }
        }

        vqwValue[i] = kAToI(vcParameter, 10);
    }

    // Keep the entire request within the driver's 28-bit LBA range
    if ((vqwValue[1] == 0) || (vqwValue[1] > HDD_MAXBULKSECTORCOUNT) ||
        (vqwValue[0] + vqwValue[1] > 0x10000000)) {
        return FALSE;
    }

    *pdwLBA = (DWORD)vqwValue[0];
    *piSectorCount = (int)vqwValue[1];
    return TRUE;
}

// Display sector data in hexadecimal, pausing every 256 bytes
static void kPrintHDDSectorData(DWORD dwLBA, int iSectorCount, const char* pcBuffer) {
    int i, j;
    BYTE bData;

    for (j = 0; j < iSectorCount; j++) {
        for (i = 0; i < 512; i++) {
            if (((j != 0) || (i != 0)) && ((i % 256) == 0)) {
                kPrintf("\nPress any key to continue... ('q' is exit) : ");
                if (kGetCh() == 'q') {
                    kPrintf("\n");
                    return;
                }
            }

            if ((i % 16) == 0) {
                kPrintf("\n[LBA:%d, Offset:%d]\t! ", (int)(dwLBA + j), i);
            }

            bData = (BYTE)pcBuffer[j * 512 + i];
            if (bData < 16) {
                kPrintf("0");
            }
            kPrintf("%X ", (QWORD)bData);
        }
    }
    kPrintf("\n");
}

// Show the primary master HDD information
static void kShowHDDInformation(const char* pcParameterBuffer) {
    HDDINFORMATION stHDD;
    char vcBuffer[100];

    (void)pcParameterBuffer;

    if (kGetHDDInformation(&stHDD) == FALSE) {
        kPrintf("HDD Information Read Fail\n");
        return;
    }

    kPrintf("============ Primary Master HDD Information ============\n");

    kMemCpy(vcBuffer, stHDD.vwModelNumber, sizeof(stHDD.vwModelNumber));
    vcBuffer[sizeof(stHDD.vwModelNumber)] = '\0';
    kPrintf("Model Number:\t %s\n", vcBuffer);

    kMemCpy(vcBuffer, stHDD.vwSerialNumber, sizeof(stHDD.vwSerialNumber));
    vcBuffer[sizeof(stHDD.vwSerialNumber)] = '\0';
    kPrintf("Serial Number:\t %s\n", vcBuffer);

    kPrintf("Head Count:\t %d\n", stHDD.wNumberOfHead);
    kPrintf("Cylinder Count:\t %d\n", stHDD.wNumberOfCylinder);
    kPrintf("Sector Count:\t %d\n", stHDD.wNumberOfSectorPerCylinder);
    kIToA(stHDD.dwTotalSectors, vcBuffer, 10);
    kPrintf("Total Sector:\t %s Sector, %dMB\n", vcBuffer,
            (int)(stHDD.dwTotalSectors / 2 / 1024));
}

// Read and display sectors from the requested LBA
static void kReadSector(const char* pcParameterBuffer) {
    DWORD dwLBA;
    int iSectorCount;
    char* pcBuffer;

    if (kGetHDDSectorParameters(pcParameterBuffer, &dwLBA, &iSectorCount) == FALSE) {
        kPrintf("ex) readsector 0(LBA) 10(count)\n");
        return;
    }

    pcBuffer = kAllocateMemory(iSectorCount * 512);
    if (pcBuffer == NULL) {
        kPrintf("Allocation Fail\n");
        return;
    }

    if (kReadHDDSector(TRUE, TRUE, dwLBA, iSectorCount, pcBuffer) == iSectorCount) {
        kPrintf("LBA [%d], [%d] Sector Read Success~!!", (int)dwLBA, iSectorCount);
        kPrintHDDSectorData(dwLBA, iSectorCount, pcBuffer);
    }
    else {
        kPrintf("Read Fail\n");
    }

    kFreeMemory(pcBuffer);
}

// Write and display a test pattern from the requested LBA
static void kWriteSector(const char* pcParameterBuffer) {
    DWORD dwLBA;
    int iSectorCount;
    char* pcBuffer;
    int i, j;
    static DWORD s_dwWriteCount = 0;

    if (kGetHDDSectorParameters(pcParameterBuffer, &dwLBA, &iSectorCount) == FALSE) {
        kPrintf("ex) writesector 0(LBA) 10(count)\n");
        return;
    }

    pcBuffer = kAllocateMemory(iSectorCount * 512);
    if (pcBuffer == NULL) {
        kPrintf("Allocation Fail\n");
        return;
    }

    // Fill each sector with its LBA and the write count
    s_dwWriteCount++;
    for (j = 0; j < iSectorCount; j++) {
        for (i = 0; i < 512; i += 8) {
            ((DWORD*)(pcBuffer + j * 512 + i))[0] = dwLBA + j;
            ((DWORD*)(pcBuffer + j * 512 + i))[1] = s_dwWriteCount;
        }
    }

    if (kWriteHDDSector(TRUE, TRUE, dwLBA, iSectorCount, pcBuffer) == iSectorCount) {
        kPrintf("LBA [%d], [%d] Sector Write Success~!!", (int)dwLBA, iSectorCount);
        kPrintHDDSectorData(dwLBA, iSectorCount, pcBuffer);
    }
    else {
        kPrintf("Write Fail\n");
    }

    kFreeMemory(pcBuffer);
}

// Mount the HDD file system.
static void kMountHDD(const char* pcParameterBuffer) {
    (void)pcParameterBuffer;

    if (kMount() == FALSE) {
        kPrintf("HDD Mount Fail\n");
        return;
    }

    kPrintf("HDD Mount Success\n");
}

// Format the HDD with a new file system.
static void kFormatHDD(const char* pcParameterBuffer) {
    (void)pcParameterBuffer;

    if (kFormat() == FALSE) {
        kPrintf("HDD Format Fail\n");
        return;
    }

    kPrintf("HDD Format Success\n");
}

// Display the file system information.
static void kShowFileSystemInformation(const char* pcParameterBuffer) {
    FILESYSTEMMANAGER stManager;

    (void)pcParameterBuffer;

    kGetFileSystemInformation(&stManager);

    kPrintf("================== File System Information ==================\n");
    kPrintf("Mounted:\t\t\t\t\t %d\n", stManager.bMounted);
    kPrintf("Reserved Sector Count:\t\t\t %d Sector\n", (int)stManager.dwReservedSectorCount);
    kPrintf("Cluster Link Table Start Address:\t %d Sector\n",
            (int)stManager.dwClusterLinkAreaStartAddress);
    kPrintf("Cluster Link Table Size:\t\t %d Sector\n", (int)stManager.dwClusterLinkAreaSize);
    kPrintf("Data Area Start Address:\t\t %d Sector\n", (int)stManager.dwDataAreaStartAddress);
    kPrintf("Total Cluster Count:\t\t\t %d Cluster\n", (int)stManager.dwTotalClusterCount);
}

// Create an empty file in the root directory.
static void kCreateFileInRootDirectory(const char* pcParameterBuffer) {
    PARAMETERLIST stList;
    char vcFileName[CONSOLESHELL_MAXCOMMANDBUFFERCOUNT];
    int iLength;
    DWORD dwCluster;
    DIRECTORYENTRY stEntry;
    int iOffset;

    kInitializeParameter(&stList, pcParameterBuffer);
    iLength = kGetNextParameter(&stList, vcFileName);
    if ((iLength == 0) || (iLength >= sizeof(stEntry.vcFileName))) {
        kPrintf("Too Long or Too Short File Name\n");
        return;
    }

    dwCluster = kFindFreeCluster();
    if ((dwCluster == FILESYSTEM_LASTCLUSTER) ||
        (kSetClusterLinkData(dwCluster, FILESYSTEM_LASTCLUSTER) == FALSE)) {
        kPrintf("Cluster Allocation Fail\n");
        return;
    }

    iOffset = kFindFreeDirectoryEntry();
    if (iOffset == -1) {
        kSetClusterLinkData(dwCluster, FILESYSTEM_FREECLUSTER);
        kPrintf("Directory Entry is Full\n");
        return;
    }

    kMemSet(&stEntry, 0, sizeof(stEntry));
    kMemCpy(stEntry.vcFileName, vcFileName, iLength + 1);
    stEntry.dwStartClusterIndex = dwCluster;

    if (kSetDirectoryEntryData(iOffset, &stEntry) == FALSE) {
        kSetClusterLinkData(dwCluster, FILESYSTEM_FREECLUSTER);
        kPrintf("Directory Entry Set Fail\n");
        return;
    }

    kPrintf("File Create Success\n");
}

// Delete a file from the root directory.
static void kDeleteFileInRootDirectory(const char* pcParameterBuffer) {
    PARAMETERLIST stList;
    char vcFileName[CONSOLESHELL_MAXCOMMANDBUFFERCOUNT];
    int iLength;
    DIRECTORYENTRY stEntry;
    int iOffset;

    kInitializeParameter(&stList, pcParameterBuffer);
    iLength = kGetNextParameter(&stList, vcFileName);
    if ((iLength == 0) || (iLength >= sizeof(stEntry.vcFileName))) {
        kPrintf("Too Long or Too Short File Name\n");
        return;
    }

    iOffset = kFindDirectoryEntry(vcFileName, &stEntry);
    if ((iOffset == -1) || (stEntry.vcFileName[iLength] != '\0')) {
        kPrintf("File Not Found\n");
        return;
    }

    if (kSetClusterLinkData(stEntry.dwStartClusterIndex, FILESYSTEM_FREECLUSTER) == FALSE) {
        kPrintf("Cluster Free Fail\n");
        return;
    }

    kMemSet(&stEntry, 0, sizeof(stEntry));
    if (kSetDirectoryEntryData(iOffset, &stEntry) == FALSE) {
        kPrintf("Root Directory Update Fail\n");
        return;
    }

    kPrintf("File Delete Success\n");
}

// List the files in the root directory and display their totals.
static void kShowRootDirectory(const char* pcParameterBuffer) {
    FILESYSTEMMANAGER stManager;
    BYTE* pbClusterBuffer;
    DIRECTORYENTRY* pstEntry;
    int i, iCount, iTotalCount;
    char vcBuffer[80];
    char vcTempValue[50];
    DWORD dwTotalByte;

    (void)pcParameterBuffer;

    kGetFileSystemInformation(&stManager);
    if (stManager.bMounted == FALSE) {
        kPrintf("Root Directory Read Fail\n");
        return;
    }

    pbClusterBuffer = kAllocateMemory(FILESYSTEM_CLUSTERSIZE);
    if (pbClusterBuffer == NULL) {
        kPrintf("Allocation Fail\n");
        return;
    }

    if (kReadCluster(0, pbClusterBuffer) == FALSE) {
        kFreeMemory(pbClusterBuffer);
        kPrintf("Root Directory Read Fail\n");
        return;
    }

    pstEntry = (DIRECTORYENTRY*)pbClusterBuffer;
    iTotalCount = 0;
    dwTotalByte = 0;
    for (i = 0; i < FILESYSTEM_MAXDIRECTORYENTRYCOUNT; i++) {
        if (pstEntry[i].dwStartClusterIndex == 0) {
            continue;
        }

        iTotalCount++;
        dwTotalByte += pstEntry[i].dwFileSize;
    }

    iCount = 0;
    for (i = 0; i < FILESYSTEM_MAXDIRECTORYENTRYCOUNT; i++) {
        if (pstEntry[i].dwStartClusterIndex == 0) {
            continue;
        }

        kMemSet(vcBuffer, ' ', sizeof(vcBuffer));
        kMemCpy(vcTempValue, pstEntry[i].vcFileName, sizeof(pstEntry[i].vcFileName));
        vcTempValue[sizeof(pstEntry[i].vcFileName)] = '\0';
        kMemCpy(vcBuffer, vcTempValue, kStrLen(vcTempValue));

        kSPrintf(vcTempValue, "%d Byte", (int)pstEntry[i].dwFileSize);
        kMemCpy(vcBuffer + 30, vcTempValue, kStrLen(vcTempValue));

        kSPrintf(vcTempValue, "0x%X Cluster", (QWORD)pstEntry[i].dwStartClusterIndex);
        kMemCpy(vcBuffer + 55, vcTempValue, kStrLen(vcTempValue) + 1);
        kPrintf("    %s\n", vcBuffer);

        iCount++;
        if (((iCount % 20) == 0) && (iCount < iTotalCount)) {
            kPrintf("Press any key to continue... ('q' is exit) : ");
            if (kGetCh() == 'q') {
                kPrintf("\n");
                break;
            }
        }
    }

    kPrintf("\t Total File Count: %d\t Total File Size: %d Byte\n", iTotalCount,
            (int)dwTotalByte);
    kFreeMemory(pbClusterBuffer);
}
