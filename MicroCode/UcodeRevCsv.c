#include <Uefi.h>
#include <Pi/PiDxeCis.h> // Fix Bug: 編譯環境在讀取 MpService.h 時，尚未取得 EFI_AP_PROCEDURE 這個型別定義，因此發生語法錯誤。
#include <Protocol/MpService.h>
#include <Library/UefiLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/BaseLib.h>

#define IA32_BIOS_SIGN_ID 0x8B   // MSR for microcode revision

// Structure to store per-CPU microcode info
typedef struct {
  UINTN  CpuIndex;
  UINT32 CpuSig;
  UINT32 UcodeRev;
} CPU_UCODE_INFO;

STATIC EFI_MP_SERVICES_PROTOCOL *mMp = NULL;

// This function executes on the target CPU to read its microcode revision
STATIC
VOID EFIAPI
ReadUcodeOnThisCpu(IN VOID *Buffer) {
  CPU_UCODE_INFO *Info = (CPU_UCODE_INFO *)Buffer;
  UINT32 eax, ebx, ecx, edx;

  // Per Intel SDM: clear MSR 0x8B, execute CPUID(1), then read MSR 0x8B
  AsmWriteMsr64(IA32_BIOS_SIGN_ID, 0);
  AsmCpuid(1, &eax, &ebx, &ecx, &edx);
  UINT64 msr = AsmReadMsr64(IA32_BIOS_SIGN_ID);

  Info->CpuSig   = eax;               // CPUID.1:EAX = CPU signature
  Info->UcodeRev = (UINT32)(msr >> 32); // Microcode revision in high 32 bits
}

EFI_STATUS
EFIAPI
UefiMain(IN EFI_HANDLE ImageHandle, IN EFI_SYSTEM_TABLE *SystemTable) {
  EFI_STATUS Status;
  UINTN ProcessorCount = 0, EnabledProcessorCount = 0;

  // Locate the MP Services protocol (needed for multi-core enumeration)
  Status = gBS->LocateProtocol(&gEfiMpServiceProtocolGuid, NULL, (VOID **)&mMp);
  if (EFI_ERROR(Status)) {
    // If MP Services is not available, at least read BSP once
    CPU_UCODE_INFO info = {0};
    ReadUcodeOnThisCpu(&info);
    Print(L"%u,0x%08x,0x%08x\n", (UINT32)0, info.CpuSig, info.UcodeRev);
    return EFI_SUCCESS;
  }

  // Get total number of processors
  Status = mMp->GetNumberOfProcessors(mMp, &ProcessorCount, &EnabledProcessorCount);
  // if (EFI_ERROR(Status) || ProcessorCount == 0) ProcessorCount = 1;
  // Fix Bug: 當 GetNumberOfProcessors() 失敗時，程式直接假設 ProcessorCount = 1; 但是不知道系統是否真的只有一個 CPU。
  if (EFI_ERROR(Status)) {
    Print(L"GetNumberOfProcessors failed: %r\n", Status);
    return Status;
  }

  if (ProcessorCount == 0) {
    Print(L"No processors reported\n");
    return EFI_DEVICE_ERROR;
  }

  // Identify BSP index
  UINTN BspIndex = 0;
  // mMp->WhoAmI(mMp, &BspIndex);取得真正的 BSP Index。
  // Fix Bug: 如果 WhoAmI() 失敗，程式應該報錯並返回，而不是假設 BSP index 為 0。
  Status = mMp->WhoAmI(mMp, &BspIndex);
  if (EFI_ERROR(Status)) {
    Print(L"WhoAmI failed: %r\n", Status);
    return Status;
  }

  // Collect microcode revision on BSP
  CPU_UCODE_INFO Bsp = {.CpuIndex = BspIndex};
  ReadUcodeOnThisCpu(&Bsp);
  Print(L"%u,0x%08x,0x%08x\n", (UINT32)Bsp.CpuIndex, Bsp.CpuSig, Bsp.UcodeRev);

  // Iterate over APs (Application Processors)
  for (UINTN i = 0; i < ProcessorCount; i++) {
    if (i == BspIndex) continue; // Skip BSP

    EFI_PROCESSOR_INFORMATION P = {0};
    if (EFI_ERROR(mMp->GetProcessorInfo(mMp, i, &P))) continue;
    if ((P.StatusFlag & PROCESSOR_ENABLED_BIT) == 0) continue;

    CPU_UCODE_INFO Ap = {.CpuIndex = i};
    EFI_STATUS st = mMp->StartupThisAP(
      mMp,
      ReadUcodeOnThisCpu, // Function to run on this AP
      i,                  // CPU index
      NULL,               // WaitEvent (not used, synchronous call)
      0,                  // Timeout (0 = wait forever)
      &Ap,                // Parameter passed to AP
      NULL                // FinishedState (unused)
    );
    if (EFI_ERROR(st)) continue;

    // Print result in CSV format: CpuIndex, CpuSignature, UcodeRevision
    Print(L"%u,0x%08x,0x%08x\n",
          (UINT32)Ap.CpuIndex, Ap.CpuSig, Ap.UcodeRev);
  }

  return EFI_SUCCESS;
}
