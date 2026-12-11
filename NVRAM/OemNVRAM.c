// OemNVRAM.c - UEFI Shell application for reading/writing UEFI Variables (NVRAM)
// Build with EDK II (MdePkg + ShellPkg).
//
// Commands:
//   list [VendorGuid]
//   read <Name> <VendorGuid>
//   write-hex <Name> <VendorGuid> <Attrs> <hex bytes...>
//   write-str <Name> <VendorGuid> <Attrs> "<UCS2 string>"
//   delete <Name> <VendorGuid>
//
// Attrs example: NV+BS+RT or just NV  (supported flags: NV, BS, RT, AUTH, APPEND)
//
// NOTE:
// - UEFI variables are binary blobs. write-str 會把字串轉為 UCS-2 (CHAR16) 並包含結尾 0。
// - 刪除：SetVariable(DataSize=0)。
//
// Common useful GUIDs:
//   EFI_GLOBAL_VARIABLE: 8BE4DF61-93CA-11d2-AA0D-00E098032B8C
//   EFI_IMAGE_SECURITY_DATABASE (db/dbx/kek/pk):
//     d719b2cb-3d3a-4596-a3bc-dad00e67656f

#include <Uefi.h>
#include <Library/UefiLib.h>
#include <Library/ShellCEntryLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PrintLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/BaseLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>

STATIC
BOOLEAN ParseGuid(IN CONST CHAR16* Str, OUT EFI_GUID* Guid) {
    return (Str != NULL && Guid != NULL && !EFI_ERROR(StrToGuid(Str, Guid)));
}

STATIC
UINT32 ParseAttrs(IN CONST CHAR16* Str) {
    // Supported tokens: NV, BS, RT, AUTH, APPEND
    UINT32 A = 0;
    if (Str == NULL) return EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS | EFI_VARIABLE_RUNTIME_ACCESS;
    if (StrStr(Str, L"NV"))     A |= EFI_VARIABLE_NON_VOLATILE;
    if (StrStr(Str, L"BS"))     A |= EFI_VARIABLE_BOOTSERVICE_ACCESS;
    if (StrStr(Str, L"RT"))     A |= EFI_VARIABLE_RUNTIME_ACCESS;
    if (StrStr(Str, L"AUTH"))   A |= EFI_VARIABLE_TIME_BASED_AUTHENTICATED_WRITE_ACCESS;
    if (StrStr(Str, L"APPEND")) A |= EFI_VARIABLE_APPEND_WRITE;
    if (A == 0) A = EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS | EFI_VARIABLE_RUNTIME_ACCESS;
    return A;
}

STATIC
VOID HexDump(IN CONST VOID* Data, IN UINTN Size) {
    CONST UINT8* p = (CONST UINT8*)Data;
    for (UINTN i = 0; i < Size; i += 16) {
        Print(L"%04x: ", (UINT32)i);
        for (UINTN j = 0; j < 16 && i + j < Size; ++j) Print(L"%02x ", p[i + j]);
        Print(L" | ");
        for (UINTN j = 0; j < 16 && i + j < Size; ++j) {
            CHAR16 c = (p[i + j] >= 32 && p[i + j] < 127) ? (CHAR16)p[i + j] : L'.';
            Print(L"%c", c);
        }
        Print(L"\n");
    }
}

STATIC
EFI_STATUS ReadVar(IN CHAR16* Name, IN EFI_GUID* Guid) {
    EFI_STATUS st;
    UINTN      sz = 0;
    UINT32     attrs = 0;

    st = gRT->GetVariable(Name, Guid, &attrs, &sz, NULL);
    if (st == EFI_NOT_FOUND) {
        Print(L"[NOT FOUND] %s\n", Name);
        return st;
    }
    if (st != EFI_BUFFER_TOO_SMALL) {
        Print(L"GetVariable failed: %r\n", st);
        return st;
    }
    VOID* buf = AllocateZeroPool(sz);
    if (!buf) return EFI_OUT_OF_RESOURCES;

    st = gRT->GetVariable(Name, Guid, &attrs, &sz, buf);
    if (EFI_ERROR(st)) {
        Print(L"GetVariable failed: %r\n", st);
        FreePool(buf);
        return st;
    }

    Print(L"Name: %s\n", Name);
    Print(L"Guid: %g\n", Guid);
    Print(L"Size: %u bytes\n", (UINT32)sz);
    Print(L"Attr: 0x%08x  [", attrs);
    if (attrs & EFI_VARIABLE_NON_VOLATILE) Print(L"NV ");
    if (attrs & EFI_VARIABLE_BOOTSERVICE_ACCESS) Print(L"BS ");
    if (attrs & EFI_VARIABLE_RUNTIME_ACCESS) Print(L"RT ");
    if (attrs & EFI_VARIABLE_TIME_BASED_AUTHENTICATED_WRITE_ACCESS) Print(L"AUTH ");
    if (attrs & EFI_VARIABLE_APPEND_WRITE) Print(L"APPEND ");
    Print(L"]\nData:\n");
    HexDump(buf, sz);

    FreePool(buf);
    return EFI_SUCCESS;
}

STATIC
EFI_STATUS ListVars(OPTIONAL EFI_GUID* Filter) {
    EFI_STATUS st;
    UINTN      nameSz = 0;
    EFI_GUID   guid;
    CHAR16* name = NULL;

    // New variables for buffer management
    UINTN      bufferSz = 256;
    CHAR16*    newName;

    // Allocate initial buffer
    name = AllocateZeroPool(bufferSz);
    if (!name) return EFI_OUT_OF_RESOURCES;

    // Empty name means start enumeration
    name[0] = L'\0';
    ZeroMem(&guid, sizeof(guid));

    while (1) {

        // nameSz must be the actual buffer capacity
        nameSz = bufferSz;

        st = gRT->GetNextVariableName(&nameSz, name, &guid);

        // Buffer is too small for the next variable name
        if (st == EFI_BUFFER_TOO_SMALL) {

            newName = ReallocatePool(
                bufferSz,
                nameSz,
                name
            );

            if (newName == NULL) {
                FreePool(name);
                return EFI_OUT_OF_RESOURCES;
            }

            name = newName;
            bufferSz = nameSz;

            // Retry with larger buffer
            continue;
        }

        // No more variables
        if (st == EFI_NOT_FOUND) {
            break;
        }

        // Other errors
        if (EFI_ERROR(st)) {
            Print(L"GetNextVariableName failed: %r\n", st);
            FreePool(name);
            return st;
        }

        // Print variable if GUID matches filter
        if (!Filter || CompareGuid(&guid, Filter)) {
            Print(L"%g  %s\n", &guid, name);
        }

        // Keep name and guid for the next call
    }

    FreePool(name);
    return EFI_SUCCESS;
}

STATIC
EFI_STATUS WriteHex(IN CHAR16* Name, IN EFI_GUID* Guid, IN UINT32 Attrs, IN UINTN Argc, IN CHAR16** Argv, IN UINTN StartIdx) {
    // HEX bytes from Argv[StartIdx..]
    UINTN count = Argc - StartIdx;
    if (count == 0) { Print(L"No hex bytes\n"); return EFI_INVALID_PARAMETER; }
    VOID* buf = AllocateZeroPool(count);
    if (!buf) return EFI_OUT_OF_RESOURCES;
    for (UINTN i = 0; i < count; i++) {
        UINTN v;
        if (EFI_ERROR(StrHexToUintnS(Argv[StartIdx + i], NULL, &v)) || v > 0xFF) {
            Print(L"Bad byte: %s\n", Argv[StartIdx + i]);
            FreePool(buf);
            return EFI_INVALID_PARAMETER;
        }
        ((UINT8*)buf)[i] = (UINT8)v;
    }
    EFI_STATUS st = gRT->SetVariable(Name, Guid, Attrs, count, buf);
    Print(L"SetVariable -> %r (size=%u)\n", st, (UINT32)count);
    FreePool(buf);
    return st;
}

STATIC
EFI_STATUS WriteStr(IN CHAR16* Name, IN EFI_GUID* Guid, IN UINT32 Attrs, IN CHAR16* Str) {
    // Store as CHAR16 (UCS-2) including NUL terminator
    UINTN sz = (StrLen(Str) + 1) * sizeof(CHAR16);
    EFI_STATUS st = gRT->SetVariable(Name, Guid, Attrs, sz, Str);
    Print(L"SetVariable -> %r (size=%u)\n", st, (UINT32)sz);
    return st;
}

STATIC
EFI_STATUS DeleteVar(IN CHAR16* Name, IN EFI_GUID* Guid) {
    EFI_STATUS st = gRT->SetVariable(Name, Guid, 0, 0, NULL);
    Print(L"Delete -> %r\n", st);
    return st;
}

INTN EFIAPI ShellAppMain(IN UINTN Argc, IN CHAR16** Argv) {
    if (Argc < 2) {
        Print(L"Usage:\n");
        Print(L"  %s list [VendorGuid]\n", Argv[0]);
        Print(L"  %s read <Name> <VendorGuid>\n", Argv[0]);
        Print(L"  %s write-hex <Name> <VendorGuid> <Attrs> <hex bytes...>\n", Argv[0]);
        Print(L"  %s write-str <Name> <VendorGuid> <Attrs> \"text...\"\n", Argv[0]);
        Print(L"  %s delete <Name> <VendorGuid>\n", Argv[0]);
        Print(L"\nAttr tokens: NV BS RT AUTH APPEND (e.g., NV+BS+RT)\n");
        return EFI_SUCCESS;
    }

    if (!StrCmp(Argv[1], L"list")) {
        if (Argc >= 3) { EFI_GUID g; if (!ParseGuid(Argv[2], &g)) { Print(L"Bad GUID\n"); return EFI_INVALID_PARAMETER; } return ListVars(&g); }
        return ListVars(NULL);
    }

    if (!StrCmp(Argv[1], L"read") && Argc >= 4) {
        EFI_GUID g; if (!ParseGuid(Argv[3], &g)) { Print(L"Bad GUID\n"); return EFI_INVALID_PARAMETER; }
        return ReadVar(Argv[2], &g);
    }

    if (!StrCmp(Argv[1], L"write-hex") && Argc >= 6) {
        EFI_GUID g; if (!ParseGuid(Argv[3], &g)) { Print(L"Bad GUID\n"); return EFI_INVALID_PARAMETER; }
        UINT32 attrs = ParseAttrs(Argv[4]);
        return WriteHex(Argv[2], &g, attrs, Argc, Argv, 5);
    }

    if (!StrCmp(Argv[1], L"write-str") && Argc >= 6) {
        EFI_GUID g; if (!ParseGuid(Argv[3], &g)) { Print(L"Bad GUID\n"); return EFI_INVALID_PARAMETER; }
        UINT32 attrs = ParseAttrs(Argv[4]);
        return WriteStr(Argv[2], &g, attrs, Argv[5]);
    }

    if (!StrCmp(Argv[1], L"delete") && Argc >= 4) {
        EFI_GUID g; if (!ParseGuid(Argv[3], &g)) { Print(L"Bad GUID\n"); return EFI_INVALID_PARAMETER; }
        return DeleteVar(Argv[2], &g);
    }

    Print(L"Unknown command\n");
    return EFI_INVALID_PARAMETER;
}
