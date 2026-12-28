#include "Types.h"
#include "Keyboard.h"
#include "Descriptor.h"
#include "AssemblyUtility.h"
#include "PIC.h"
#include "Console.h"
#include "ConsoleShell.h"
#include "Utility.h"
#include "Task.h"
#include "PIT.h"
#include "DynamicMemory.h"
#include "HardDisk.h"
#include "FileSystem.h"

void kPrintString(int iX, int iY, const char* pcString)
{
    CHARACTER* pstScreen = (CHARACTER*) 0xB8000;
    int i;

    pstScreen += (iY * 80) + iX;

    for (i = 0; pcString[i] != 0; i++)
    {
        pstScreen[i].bCharacter = pcString[i];
    }
}

// Fill the current boot status field and advance to the next line
static void kPrintInitializationResult(BOOL bSuccess)
{
    int iX, iY;

    kGetCursor(&iX, &iY);
    kSetCursor(iX - (sizeof("    ]") - 1), iY);
    kPrintf("%s]\n", bSuccess ? "PASS" : "FAIL");
}

void Main(void)
{
    BOOL bKeyboardReady;

    kInitializeConsole(0, 13);
    kPrintf("Switch To IA-32e Mode Success~!!\n");
    kPrintf("IA-32e C Language Kernel Start....................[PASS]\n");

    kPrintf("GDT Initialize And Switch For IA-32e Mode ........[    ]");
    kInitializeGDTTablesAndTSS();
    kLoadGDTR(GDTR_STARTADDRESS);
    kPrintInitializationResult(TRUE);

    kPrintf("TSS Segment Load..................................[    ]");
    kLoadTR(GDT_TSSSEGMENT);
    kPrintInitializationResult(TRUE);

    kPrintf("IDT Initialize....................................[    ]");
    kInitializeIDTTables();
    kLoadIDTR(IDTR_STARTADDRESS);
    kPrintInitializationResult(TRUE);

    kPrintf("Total RAM Size check.............. [");
    kCheckTotalRAMSize();
    kPrintf("PASS, Size = %d MB]\n", kGetTotalRAMSize());

    kPrintf("TCB Pool And Scheduler Initialize.................[    ]");
    kInitializeScheduler();
    kPrintInitializationResult(TRUE);

    kPrintf("Dynamic Memory Initialize.........................[    ]");
    kInitializeDynamicMemory();
    kPrintInitializationResult(TRUE);

    kInitializePIT(MSTOCOUNT(1), 1);

    kPrintf("Keyboard Activate and Queue Initialize............[    ]");
    bKeyboardReady = kInitializeKeyboard();
    kPrintInitializationResult(bKeyboardReady);
    if (bKeyboardReady == FALSE)
    {
        while (1)
        {
            ;
        }
    }
    kChangeKeyboardLED(FALSE, FALSE, FALSE);

    kPrintf("PIC Controller And Interrupt Initialize...........[    ]");
    kInitializePIC();
    kMaskPICInterrupt(0);
    kEnableInterrupt();
    kPrintInitializationResult(TRUE);

    kPrintf("HDD Initialize....................................[    ]");
    kPrintInitializationResult(kInitializeHDD());

    kPrintf("File System Initialize............................[    ]");
    kPrintInitializationResult(kInitializeFileSystem());

    kCreateTask(TASK_FLAGS_LOWEST | TASK_FLAGS_THREAD | TASK_FLAGS_SYSTEM | TASK_FLAGS_IDLE,
                0, 0, (QWORD) kIdleTask);

    kStartConsoleShell();
}
