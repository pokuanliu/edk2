// OemNVRAMAttrDemo.c
//   UEFI Shell application that creates one UEFI variable per major
//   EFI_VARIABLE_* attribute combination, then reads them back and prints
//   the actual stored attribute bitmap so the difference is observable.
//
//   Only the three combinations that OVMF reference firmware actually accepts
//   (NV+BS+RT, volatile BS-only, NV+BS+RT with APPEND) are demonstrated.
//   HER / RT-only-no-BS / AUTH combinations are rejected by OVMF with
//   EFI_INVALID_PARAMETER at SetVariable time, so they are not exercised here.
//
// Build:
//   This file is paired with OemNVRAMAttrDemo.inf.
//
// Run from UEFI Shell:
//   FS0:\> OemNVRAMAttrDemo.efi
//
// Attribute tokens used (decoded at the call sites, NOT a CLI parser):
//   NV       = EFI_VARIABLE_NON_VOLATILE
//   BS       = EFI_VARIABLE_BOOTSERVICE_ACCESS
//   RT       = EFI_VARIABLE_RUNTIME_ACCESS
//   APPEND   = EFI_VARIABLE_APPEND_WRITE

#include <Uefi.h>
#include <Library/UefiLib.h>
#include <Library/ShellCEntryLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PrintLib.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>

// A project-local GUID so the demo variables don't collide with anything
// in the global namespace.
//
// NOTE: deliberately NOT declared CONST -- gRT->SetVariable / GetVariable
// take EFI_GUID *VendorGuid (non-const), and MSVC with /WX rejects passing
// CONST EFI_GUID* through a non-const pointer parameter with C4090
// ("different const qualifiers"). The contents of the GUID are not
// modified, so this is just a typing-level adjustment.
STATIC EFI_GUID gDemoGuid = {
    0xC0FFEEDE, 0x1234, 0x5678,
    { 0x9A, 0xBC, 0xDE, 0xF0, 0x11, 0x22, 0x33, 0x44 }
};

//
// Decode a UINT32 attribute bitmap into a human-readable token list.
// Uses the same flag names the OEM tool prints, so a "before/after" diff
// against OemNVRAM.c output is direct.
//
STATIC
VOID
PrintAttrs (
    IN UINT32 Attrs
    )
{
    Print(L"  [0x%08x] ", Attrs);
    if (Attrs & EFI_VARIABLE_NON_VOLATILE)                       Print(L"NV ");
    if (Attrs & EFI_VARIABLE_BOOTSERVICE_ACCESS)                Print(L"BS ");
    if (Attrs & EFI_VARIABLE_RUNTIME_ACCESS)                    Print(L"RT ");
    if (Attrs & EFI_VARIABLE_HARDWARE_ERROR_RECORD)             Print(L"HER ");
    if (Attrs & EFI_VARIABLE_TIME_BASED_AUTHENTICATED_WRITE_ACCESS) Print(L"AUTH ");
    if (Attrs & EFI_VARIABLE_APPEND_WRITE)                      Print(L"APPEND ");
    Print(L"\n");
}

//
// Case 1: NV + BS + RT -- the most common combo.
//   Persists across power-cycle (NV); readable+writeable during Boot Services
//   (BS) and after ExitBootServices (RT). Used for Boot####, BootOrder,
//   PlatformLang, etc.
//
STATIC
EFI_STATUS
DemoNvBsRt (
    VOID
    )
{
    CHAR16 Name[] = L"DemoAttr_NV_BS_RT";
    UINT8 Data[] = { 0xDE, 0xAD, 0xBE, 0xEF };
    UINT32 Attrs = EFI_VARIABLE_NON_VOLATILE
                 | EFI_VARIABLE_BOOTSERVICE_ACCESS
                 | EFI_VARIABLE_RUNTIME_ACCESS;

    EFI_STATUS st = gRT->SetVariable(
        Name, &gDemoGuid, Attrs, sizeof(Data), Data);
    Print(L"[Case 1] NV+BS+RT  write -> %r\n", st);
    return st;
}

//
// Case 2: BS only (NO NV) -- purely volatile.
//   Lives only in RAM. Lost the moment firmware powers off. Most firmware
//   implementations back this with the same cache as NV, but skip the
//   SPI/NVRAM store. Used for transient boot-time bookkeeping that must
//   not survive a reset.
//
STATIC
EFI_STATUS
DemoVolatileBs (
    VOID
    )
{
    CHAR16 Name[] = L"DemoAttr_Volatile_BS";
    UINT8 Data[] = { 0x01, 0x02, 0x03 };
    UINT32 Attrs = EFI_VARIABLE_BOOTSERVICE_ACCESS;   // No NV bit

    EFI_STATUS st = gRT->SetVariable(
        Name, &gDemoGuid, Attrs, sizeof(Data), Data);
    Print(L"[Case 2] Volatile BS only  write -> %r\n", st);
    return st;
}

//
// Case 3: NV + BS + RT, written twice -- second write uses APPEND flag.
//   First write replaces. Second write with APPEND *adds* bytes onto the
//   existing payload (no read-modify-write required by the caller). The
//   final stored DataSize is sum of both writes. Used by OS-side tooling
//   that incrementally grows a structure (e.g. collecting crashdump blobs,
//   building up BootOrder across multiple Boot#### appends).
//
STATIC
EFI_STATUS
DemoAppend (
    VOID
    )
{
    CHAR16 Name[] = L"DemoAttr_Append";
    UINT8 Data1[] = { 0xAA };
    UINT8 Data2[] = { 0xBB, 0xCC };
    UINT32 Attrs = EFI_VARIABLE_NON_VOLATILE
                 | EFI_VARIABLE_BOOTSERVICE_ACCESS
                 | EFI_VARIABLE_RUNTIME_ACCESS;

    Print(L"[Case 3] APPEND -- two writes to the same variable\n");
    EFI_STATUS st1 = gRT->SetVariable(
        Name, &gDemoGuid, Attrs, sizeof(Data1), Data1);
    EFI_STATUS st2 = gRT->SetVariable(
        Name, &gDemoGuid, Attrs | EFI_VARIABLE_APPEND_WRITE,
        sizeof(Data2), Data2);
    Print(L"          write#1 (replace)    -> %r\n", st1);
    Print(L"          write#2 (APPEND bit) -> %r   (final size should be 3)\n",
          st2);
    return st2;
}

//
// Read each demo variable back, print the attribute bitmap that the
// firmware actually stored. This is the row that mirrors what OemNVRAM.c
// prints when you run "read <Name> <Guid>".
//
STATIC
VOID
ReadBackAndPrint (
    VOID
    )
{
    //
    // Mutable CHAR16 buffer per name (max 40 chars covers all entries below).
    // Declared as a 2-D array so each row is a writable CHAR16[] that decays
    // to CHAR16* at the call site -- no const-vs-non-const mismatch against
    // gRT->GetVariable's CHAR16* parameter.
    //
    STATIC CHAR16 Names[][40] = {
        L"DemoAttr_NV_BS_RT",
        L"DemoAttr_Volatile_BS",
        L"DemoAttr_Append"
    };

    Print(L"\n=== Read-back (firmware-stored attribute bitmap) ===\n");
    for (UINTN i = 0; i < ARRAY_SIZE(Names); i++) {
        UINTN  sz = 0;
        UINT32 attrs = 0;
        EFI_STATUS st = gRT->GetVariable(
            Names[i], &gDemoGuid, &attrs, &sz, NULL);

        if (st == EFI_BUFFER_TOO_SMALL) {
            UINT8 *buf = AllocateZeroPool(sz);
            if (buf == NULL) { Print(L"%s: OOM\n", Names[i]); continue; }
            st = gRT->GetVariable(
                Names[i], &gDemoGuid, &attrs, &sz, buf);
            if (!EFI_ERROR(st)) {
                Print(L"%s  size=%u\n", Names[i], (UINT32)sz);
                PrintAttrs(attrs);
            } else {
                Print(L"%s  GetVariable -> %r\n", Names[i], st);
            }
            FreePool(buf);
        } else if (st == EFI_NOT_FOUND) {
            // Should not happen for the three cases below (all succeed in
            // OVMF), but kept as a defensive branch in case the write was
            // somehow rejected on a different firmware build.
            Print(L"%s  NOT FOUND  ", Names[i]);
            PrintAttrs(attrs);
        } else {
            Print(L"%s  GetVariable -> %r\n", Names[i], st);
        }
    }
}

INTN
EFIAPI
ShellAppMain (
    IN UINTN    Argc,
    IN CHAR16** Argv
    )
{
    Print(L"=== UEFI Variable Attribute Demo ===\n");
    Print(L"GUID: %g\n\n", &gDemoGuid);

    DemoNvBsRt();
    DemoVolatileBs();
    DemoAppend();

    ReadBackAndPrint();
    return EFI_SUCCESS;
}
