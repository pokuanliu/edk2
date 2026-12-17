/** @file
  Implementation of the C standard library compatibility layer for
  UefiGpioUty.  Console output and file I/O are mapped onto UEFI boot
  services and the UEFI Shell protocol.

  Copyright (c) 2026, Pegatron Corporation. All rights reserved.<BR>
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <Library/CCompat/CCompat.h>
#include <Protocol/Shell.h>
#include <Protocol/SimpleFileSystem.h>

//
// Disable code-gen optimizations that emit MSVC library-helper references
// (e.g. memset) which cannot be resolved in a UEFI /NODEFAULTLIB link.
//
#pragma optimize("", off)

#define CCOMPAT_PRINTF_BUFFER_SIZE   1024
#define CCOMPAT_FPRINTF_BUFFER_SIZE  1024
#define CCOMPAT_SPRINTF_BUFFER_SIZE  512
#define CCOMPAT_FILENAME_MAX         512

//
// Cached Shell protocol instance.
//
STATIC EFI_SHELL_PROTOCOL  *mCcompatShell = NULL;

STATIC
EFI_SHELL_PROTOCOL *
CcompatGetShell (
  VOID
  )
{
  if (mCcompatShell == NULL) {
    gBS->LocateProtocol (&gEfiShellProtocolGuid, NULL, (VOID **)&mCcompatShell);
  }
  return mCcompatShell;
}

//
// Write an ASCII string to the UEFI console.
//
STATIC
VOID
CcompatConsoleWrite (
  IN CONST CHAR8  *AsciiStr
  )
{
  UINTN   Len;
  CHAR16  *Unicode;

  if (AsciiStr == NULL) {
    return;
  }

  Len = AsciiStrLen (AsciiStr);
  if (gST->ConOut == NULL) {
    return;
  }

  Unicode = (CHAR16 *)AllocatePool ((Len + 1) * sizeof (CHAR16));
  if (Unicode == NULL) {
    return;
  }

  AsciiStrToUnicodeStrS (AsciiStr, Unicode, Len + 1);
  gST->ConOut->OutputString (gST->ConOut, Unicode);
  FreePool (Unicode);
}

//
// ---------------------------------------------------------------------------
// Minimal printf-style formatter.
//
// The EDK II PrintLib uses "%a" for ASCII strings and "%s" for Unicode
// strings, which is incompatible with the C library semantics ("%s" = char*)
// used throughout UefiGpioUty.  PrintLib also does not support floating
// point.  A small self-contained formatter is therefore implemented here.
// It supports: %d %i %u %x %X %c %s %p %% and %f %e %g together with the
// '-' '+' ' ' '0' flags, field width and precision.
// ---------------------------------------------------------------------------
//

typedef struct {
  CHAR8  *Buffer;
  UINTN   Capacity;
  UINTN   Length;
} CCOMPAT_OUT;

STATIC
VOID
CcompatEmitChar (
  IN OUT CCOMPAT_OUT  *Out,
  IN     CHAR8         Ch
  )
{
  if ((Out->Capacity > 0) && (Out->Length < (Out->Capacity - 1))) {
    Out->Buffer[Out->Length] = Ch;
    Out->Length++;
  }
}

STATIC
VOID
CcompatEmitRepeat (
  IN OUT CCOMPAT_OUT  *Out,
  IN     CHAR8         Ch,
  IN     UINTN         Count
  )
{
  while (Count-- != 0) {
    CcompatEmitChar (Out, Ch);
  }
}

STATIC
VOID
CcompatEmitStringN (
  IN OUT CCOMPAT_OUT  *Out,
  IN     CONST CHAR8  *Str,
  IN     UINTN         Count
  )
{
  UINTN  Index;

  for (Index = 0; Index < Count; Index++) {
    CcompatEmitChar (Out, Str[Index]);
  }
}

//
// Build the digits (no sign, no width) of an unsigned value in the given base.
//
STATIC
UINTN
CcompatBuildUnsigned (
  OUT CHAR8   *Body,
  IN  UINT64   Value,
  IN  UINTN    Base,
  IN  BOOLEAN  Upper,
  IN  UINTN    Precision
  )
{
  STATIC CONST CHAR8  LowerDigits[] = "0123456789abcdefghijklmnopqrstuvwxyz";
  STATIC CONST CHAR8  UpperDigits[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
  CONST CHAR8         *Digits;
  CHAR8                Reverse[32];
  UINTN                ReverseLen;
  UINTN                Length;
  UINTN                Pad;
  UINTN                Index;

  Digits = Upper ? UpperDigits : LowerDigits;

  ReverseLen = 0;
  if (Value == 0) {
    Reverse[ReverseLen++] = '0';
  }
  while (Value != 0) {
    Reverse[ReverseLen++] = Digits[Value % Base];
    Value /= Base;
  }

  Length = 0;
  Pad    = (Precision > ReverseLen) ? (Precision - ReverseLen) : 0;
  for (Index = 0; Index < Pad; Index++) {
    Body[Length++] = '0';
  }
  while (ReverseLen != 0) {
    Body[Length++] = Reverse[--ReverseLen];
  }

  return Length;
}

//
// Build the magnitude string of a floating point value.
//
STATIC
UINTN
CcompatBuildFloat (
  OUT CHAR8  *Body,
  IN  double  AbsValue,
  IN  CHAR8   Conv,
  IN  UINTN   Precision
  )
{
  UINTN    Length;
  UINTN    Index;
  INT64    IntPart;
  double   Frac;
  CHAR8    Reverse[32];
  UINTN    ReverseLen;
  double   Mantissa;
  int      Exponent;
  int      Digit;
  int      AbsExponent;

  Length = 0;

  if (Conv == 'f') {
    if (AbsValue < 9.0e18) {
      IntPart = (INT64)AbsValue;
      Frac    = AbsValue - (double)IntPart;

      ReverseLen = 0;
      if (IntPart == 0) {
        Reverse[ReverseLen++] = '0';
      }
      while (IntPart > 0) {
        Reverse[ReverseLen++] = (CHAR8)('0' + (int)(IntPart % 10));
        IntPart /= 10;
      }
      while (ReverseLen != 0) {
        Body[Length++] = Reverse[--ReverseLen];
      }

      if (Precision > 0) {
        Body[Length++] = '.';
        for (Index = 0; Index < Precision; Index++) {
          Frac *= 10.0;
          Digit = (int)Frac;
          if (Digit < 0) {
            Digit = 0;
          } else if (Digit > 9) {
            Digit = 9;
          }
          Body[Length++] = (CHAR8)('0' + Digit);
          Frac          -= (double)Digit;
        }
      }
      return Length;
    }
    //
    // Very large integral values fall back to scientific notation.
    //
  }

  //
  // Scientific notation: d.dddddde+XX
  //
  Mantissa = AbsValue;
  Exponent = 0;
  if (Mantissa != 0.0) {
    while (Mantissa >= 10.0) {
      Mantissa /= 10.0;
      Exponent++;
    }
    while (Mantissa < 1.0) {
      Mantissa *= 10.0;
      Exponent--;
    }
  }

  Digit = (int)Mantissa;
  Body[Length++] = (CHAR8)('0' + Digit);
  Frac = Mantissa - (double)Digit;

  if (Precision > 0) {
    Body[Length++] = '.';
    for (Index = 0; Index < Precision; Index++) {
      Frac *= 10.0;
      Digit = (int)Frac;
      if (Digit < 0) {
        Digit = 0;
      } else if (Digit > 9) {
        Digit = 9;
      }
      Body[Length++] = (CHAR8)('0' + Digit);
      Frac          -= (double)Digit;
    }
  }

  Body[Length++] = 'e';
  Body[Length++] = (Exponent < 0) ? '-' : '+';
  AbsExponent    = (Exponent < 0) ? -Exponent : Exponent;
  if (AbsExponent >= 100) {
    Body[Length++] = (CHAR8)('0' + (AbsExponent / 100) % 10);
  }
  Body[Length++] = (CHAR8)('0' + (AbsExponent / 10) % 10);
  Body[Length++] = (CHAR8)('0' + AbsExponent % 10);

  return Length;
}

//
// Emit a prepared numeric body with sign and field width.
//
STATIC
VOID
CcompatEmitNumber (
  IN OUT CCOMPAT_OUT  *Out,
  IN     CONST CHAR8  *Body,
  IN     UINTN         BodyLen,
  IN     BOOLEAN       Negative,
  IN     CHAR8         SignChar,
  IN     UINTN         Width,
  IN     BOOLEAN       LeftJustify,
  IN     BOOLEAN       ZeroPad
  )
{
  CHAR8  Sign;
  UINTN  SignLen;
  UINTN  TotalLen;
  UINTN  Pad;

  Sign    = 0;
  SignLen = 0;
  if (Negative) {
    Sign    = '-';
    SignLen = 1;
  } else if (SignChar != 0) {
    Sign    = SignChar;
    SignLen = 1;
  }

  TotalLen = SignLen + BodyLen;
  Pad      = (Width > TotalLen) ? (Width - TotalLen) : 0;

  if (!LeftJustify && !ZeroPad) {
    CcompatEmitRepeat (Out, ' ', Pad);
  }
  if (Sign != 0) {
    CcompatEmitChar (Out, Sign);
  }
  if (!LeftJustify && ZeroPad) {
    CcompatEmitRepeat (Out, '0', Pad);
  }
  CcompatEmitStringN (Out, Body, BodyLen);
  if (LeftJustify) {
    CcompatEmitRepeat (Out, ' ', Pad);
  }
}

//
// Emit a string with width / precision / left justification.
//
STATIC
VOID
CcompatEmitStringField (
  IN OUT CCOMPAT_OUT  *Out,
  IN     CONST CHAR8  *Str,
  IN     UINTN         Width,
  IN     BOOLEAN       HasPrecision,
  IN     UINTN         Precision,
  IN     BOOLEAN       LeftJustify
  )
{
  UINTN  Len;
  UINTN  Pad;

  if (Str == NULL) {
    Str = "(null)";
  }

  Len = 0;
  while (Str[Len] != '\0') {
    if (HasPrecision && (Len >= Precision)) {
      break;
    }
    Len++;
  }

  Pad = (Width > Len) ? (Width - Len) : 0;

  if (!LeftJustify) {
    CcompatEmitRepeat (Out, ' ', Pad);
  }
  CcompatEmitStringN (Out, Str, Len);
  if (LeftJustify) {
    CcompatEmitRepeat (Out, ' ', Pad);
  }
}

STATIC
UINTN
CcompatFormatV (
  OUT CHAR8        *Buffer,
  IN  UINTN         BufferSize,
  IN  CONST CHAR8  *Format,
  IN  VA_LIST       Marker
  )
{
  CCOMPAT_OUT   Out;
  CONST CHAR8  *Walk;
  BOOLEAN       LeftJustify;
  BOOLEAN       ZeroPad;
  BOOLEAN       ForceSign;
  BOOLEAN       SpaceSign;
  BOOLEAN       HasPrecision;
  UINTN         Width;
  UINTN         Precision;
  CHAR8         Conv;
  CHAR8         SignChar;
  CHAR8         Body[160];
  UINTN         BodyLen;
  UINTN         Index;

  if ((Buffer == NULL) || (BufferSize == 0)) {
    return 0;
  }

  Out.Buffer   = Buffer;
  Out.Capacity = BufferSize;
  Out.Length   = 0;

  Walk = Format;
  while (*Walk != '\0') {
    if (*Walk != '%') {
      CcompatEmitChar (&Out, *Walk);
      Walk++;
      continue;
    }

    Walk++;
    if (*Walk == '%') {
      CcompatEmitChar (&Out, '%');
      Walk++;
      continue;
    }

    LeftJustify = FALSE;
    ZeroPad     = FALSE;
    ForceSign   = FALSE;
    SpaceSign   = FALSE;
    for ( ; ;) {
      if (*Walk == '-') {
        LeftJustify = TRUE;
      } else if (*Walk == '0') {
        ZeroPad = TRUE;
      } else if (*Walk == '+') {
        ForceSign = TRUE;
      } else if (*Walk == ' ') {
        SpaceSign = TRUE;
      } else if (*Walk == '#') {
        //
        // Alternate form is ignored.
        //
      } else {
        break;
      }
      Walk++;
    }

    Width = 0;
    while (*Walk >= '0' && *Walk <= '9') {
      Width = Width * 10 + (UINTN)(*Walk - '0');
      Walk++;
    }

    HasPrecision = FALSE;
    Precision    = 0;
    if (*Walk == '.') {
      HasPrecision = TRUE;
      Walk++;
      while (*Walk >= '0' && *Walk <= '9') {
        Precision = Precision * 10 + (UINTN)(*Walk - '0');
        Walk++;
      }
    }

    while ((*Walk == 'l') || (*Walk == 'h') || (*Walk == 'z') ||
           (*Walk == 'j') || (*Walk == 't') || (*Walk == 'L')) {
      Walk++;
    }

    Conv = *Walk;
    if (Conv != '\0') {
      Walk++;
    }

    SignChar = 0;
    if (ForceSign) {
      SignChar = '+';
    } else if (SpaceSign) {
      SignChar = ' ';
    }

    switch (Conv) {
      case 'd':
      case 'i':
      {
        int      Value;
        INT64    Wide;
        BOOLEAN  Negative;
        UINT64   Magnitude;

        Value     = VA_ARG (Marker, int);
        Wide      = (INT64)Value;
        Negative  = (BOOLEAN)(Wide < 0);
        Magnitude = Negative ? (UINT64)(-Wide) : (UINT64)Wide;
        BodyLen   = CcompatBuildUnsigned (Body, Magnitude, 10, FALSE, HasPrecision ? Precision : 0);
        CcompatEmitNumber (&Out, Body, BodyLen, Negative, SignChar, Width, LeftJustify, (BOOLEAN)(ZeroPad && !HasPrecision));
        break;
      }

      case 'u':
      {
        UINT64  Value;

        Value   = (UINT64)VA_ARG (Marker, unsigned int);
        BodyLen = CcompatBuildUnsigned (Body, Value, 10, FALSE, HasPrecision ? Precision : 0);
        CcompatEmitNumber (&Out, Body, BodyLen, FALSE, 0, Width, LeftJustify, (BOOLEAN)(ZeroPad && !HasPrecision));
        break;
      }

      case 'x':
      case 'X':
      {
        UINT64  Value;

        Value   = (UINT64)VA_ARG (Marker, unsigned int);
        BodyLen = CcompatBuildUnsigned (Body, Value, 16, (BOOLEAN)(Conv == 'X'), HasPrecision ? Precision : 0);
        CcompatEmitNumber (&Out, Body, BodyLen, FALSE, 0, Width, LeftJustify, (BOOLEAN)(ZeroPad && !HasPrecision));
        break;
      }

      case 'p':
      {
        UINT64  Value;

        Value       = (UINT64)(UINTN)VA_ARG (Marker, void *);
        Body[0]     = '0';
        Body[1]     = 'x';
        BodyLen     = 2 + CcompatBuildUnsigned (&Body[2], Value, 16, FALSE, 0);
        CcompatEmitNumber (&Out, Body, BodyLen, FALSE, 0, Width, LeftJustify, ZeroPad);
        break;
      }

      case 'c':
      {
        CHAR8  CharBuffer[1];
        int    Value;

        Value         = VA_ARG (Marker, int);
        CharBuffer[0] = (CHAR8)Value;
        CcompatEmitStringN (&Out, CharBuffer, 1);
        break;
      }

      case 's':
      {
        CHAR8  *Str;

        Str = VA_ARG (Marker, CHAR8 *);
        CcompatEmitStringField (&Out, Str, Width, HasPrecision, Precision, LeftJustify);
        break;
      }

      case 'f':
      case 'F':
      case 'e':
      case 'E':
      case 'g':
      case 'G':
      {
        double   Value;
        BOOLEAN  Negative;
        double   Absolute;
        UINTN    EffectivePrecision;
        CHAR8    FloatConv;

        Value              = VA_ARG (Marker, double);
        Negative           = (BOOLEAN)(Value < 0.0);
        Absolute           = Negative ? -Value : Value;
        EffectivePrecision = HasPrecision ? Precision : 6;

        FloatConv = Conv;
        if (FloatConv == 'F') {
          FloatConv = 'f';
        } else if (FloatConv == 'E') {
          FloatConv = 'e';
        } else if ((FloatConv == 'g') || (FloatConv == 'G')) {
          FloatConv = 'e';
        }

        BodyLen = CcompatBuildFloat (Body, Absolute, FloatConv, EffectivePrecision);
        if ((Conv == 'E') || (Conv == 'G')) {
          for (Index = 0; Index < BodyLen; Index++) {
            if (Body[Index] == 'e') {
              Body[Index] = 'E';
            }
          }
        }
        CcompatEmitNumber (&Out, Body, BodyLen, Negative, SignChar, Width, LeftJustify, ZeroPad);
        break;
      }

      default:
      {
        if (Conv != '\0') {
          CcompatEmitChar (&Out, Conv);
        }
        break;
      }
    }
  }

  Out.Buffer[Out.Length < Out.Capacity ? Out.Length : (Out.Capacity - 1)] = '\0';
  return Out.Length;
}

//
// ---------------------------------------------------------------------------
// Public C standard library entry points.
// ---------------------------------------------------------------------------
//

int EFIAPI
printf (
  IN CONST CHAR8  *Format,
  ...
  )
{
  CHAR8    Buffer[CCOMPAT_PRINTF_BUFFER_SIZE];
  VA_LIST  Marker;
  UINTN    Length;

  if (Format == NULL) {
    return 0;
  }

  VA_START (Marker, Format);
  Length = CcompatFormatV (Buffer, sizeof (Buffer), Format, Marker);
  VA_END (Marker);

  CcompatConsoleWrite (Buffer);

  return (int)Length;
}

int EFIAPI
sprintf (
  OUT CHAR8        *Buffer,
  IN  CONST CHAR8  *Format,
  ...
  )
{
  VA_LIST  Marker;
  UINTN    Length;

  if (Buffer == NULL) {
    return 0;
  }
  if (Format == NULL) {
    Buffer[0] = '\0';
    return 0;
  }

  VA_START (Marker, Format);
  Length = CcompatFormatV (Buffer, CCOMPAT_SPRINTF_BUFFER_SIZE, Format, Marker);
  VA_END (Marker);

  return (int)Length;
}

int EFIAPI
fprintf (
  IN FILE         *Stream,
  IN CONST CHAR8  *Format,
  ...
  )
{
  CHAR8               Buffer[CCOMPAT_FPRINTF_BUFFER_SIZE];
  VA_LIST             Marker;
  UINTN               Size;
  EFI_STATUS          Status;
  EFI_SHELL_PROTOCOL  *Shell;

  if ((Stream == NULL) || (Format == NULL)) {
    return -1;
  }

  Shell = CcompatGetShell ();
  if (Shell == NULL) {
    return -1;
  }

  VA_START (Marker, Format);
  CcompatFormatV (Buffer, sizeof (Buffer), Format, Marker);
  VA_END (Marker);

  Size   = AsciiStrLen (Buffer);
  Status = Shell->WriteFile (Stream->Handle, &Size, Buffer);
  if (EFI_ERROR (Status)) {
    return -1;
  }

  return (int)Size;
}

FILE *
fopen (
  IN CONST CHAR8  *FileName,
  IN CONST CHAR8  *Mode
  )
{
  EFI_SHELL_PROTOCOL  *Shell;
  CHAR16               UnicodeName[CCOMPAT_FILENAME_MAX];
  SHELL_FILE_HANDLE    Handle;
  UINT64               OpenMode;
  EFI_STATUS           Status;
  FILE                 *Result;
  CHAR8                ModeChar;

  if ((FileName == NULL) || (Mode == NULL)) {
    return NULL;
  }

  Shell = CcompatGetShell ();
  if (Shell == NULL) {
    return NULL;
  }

  if (AsciiStrToUnicodeStrS (FileName, UnicodeName, CCOMPAT_FILENAME_MAX) != RETURN_SUCCESS) {
    return NULL;
  }

  Handle   = NULL;
  ModeChar = Mode[0];
  switch (ModeChar) {
    case 'w':
      //
      // Truncate any existing file so that leftover bytes cannot corrupt the
      // freshly written content.
      //
      Shell->DeleteFileByName (UnicodeName);
      OpenMode = EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE | EFI_FILE_MODE_CREATE;
      break;

    case 'a':
      OpenMode = EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE | EFI_FILE_MODE_CREATE;
      break;

    case 'r':
    default:
      OpenMode = EFI_FILE_MODE_READ;
      break;
  }

  Status = Shell->OpenFileByName (UnicodeName, &Handle, OpenMode);
  if (EFI_ERROR (Status) || (Handle == NULL)) {
    return NULL;
  }

  if (ModeChar == 'a') {
    UINT64  Size;

    Size = 0;
    Shell->GetFileSize (Handle, &Size);
    Shell->SetFilePosition (Handle, Size);
  }

  Result = (FILE *)AllocatePool (sizeof (FILE));
  if (Result == NULL) {
    Shell->CloseFile (Handle);
    return NULL;
  }

  Result->Handle = Handle;
  return Result;
}

int
fclose (
  IN FILE  *Stream
  )
{
  EFI_SHELL_PROTOCOL  *Shell;

  if (Stream == NULL) {
    return EOF;
  }

  Shell = CcompatGetShell ();
  if ((Shell != NULL) && (Stream->Handle != NULL)) {
    Shell->CloseFile (Stream->Handle);
  }

  FreePool (Stream);
  return 0;
}

size_t
fread (
  OUT VOID    *Ptr,
  IN  size_t   Size,
  IN  size_t   Count,
  IN  FILE    *Stream
  )
{
  EFI_SHELL_PROTOCOL  *Shell;
  UINTN                Total;
  EFI_STATUS           Status;

  if ((Stream == NULL) || (Ptr == NULL)) {
    return 0;
  }

  Shell = CcompatGetShell ();
  if (Shell == NULL) {
    return 0;
  }

  Total = Size * Count;
  if (Total == 0) {
    return 0;
  }

  Status = Shell->ReadFile (Stream->Handle, &Total, Ptr);
  if (EFI_ERROR (Status)) {
    return 0;
  }

  return (Size != 0) ? (Total / Size) : 0;
}

size_t
fwrite (
  IN CONST VOID  *Ptr,
  IN size_t       Size,
  IN size_t       Count,
  IN FILE        *Stream
  )
{
  EFI_SHELL_PROTOCOL  *Shell;
  UINTN                Total;
  EFI_STATUS           Status;

  if ((Stream == NULL) || (Ptr == NULL)) {
    return 0;
  }

  Shell = CcompatGetShell ();
  if (Shell == NULL) {
    return 0;
  }

  Total = Size * Count;
  if (Total == 0) {
    return 0;
  }

  Status = Shell->WriteFile (Stream->Handle, &Total, (VOID *)Ptr);
  if (EFI_ERROR (Status)) {
    return 0;
  }

  return (Size != 0) ? (Total / Size) : 0;
}

int
fseek (
  IN FILE  *Stream,
  IN long   Offset,
  IN int    Origin
  )
{
  EFI_SHELL_PROTOCOL  *Shell;
  UINT64               Position;
  EFI_STATUS           Status;

  if (Stream == NULL) {
    return -1;
  }

  Shell = CcompatGetShell ();
  if (Shell == NULL) {
    return -1;
  }

  switch (Origin) {
    case SEEK_SET:
      Position = (UINT64)(INT64)Offset;
      break;

    case SEEK_CUR:
    {
      UINT64  Current;

      Current = 0;
      Shell->GetFilePosition (Stream->Handle, &Current);
      Position = (UINT64)((INT64)Current + (INT64)Offset);
      break;
    }

    case SEEK_END:
    {
      UINT64  Size;

      Size = 0;
      Shell->GetFileSize (Stream->Handle, &Size);
      Position = (UINT64)((INT64)Size + (INT64)Offset);
      break;
    }

    default:
      return -1;
  }

  Status = Shell->SetFilePosition (Stream->Handle, Position);
  return EFI_ERROR (Status) ? -1 : 0;
}

long
ftell (
  IN FILE  *Stream
  )
{
  EFI_SHELL_PROTOCOL  *Shell;
  UINT64               Position;

  if (Stream == NULL) {
    return -1;
  }

  Shell = CcompatGetShell ();
  if (Shell == NULL) {
    return -1;
  }

  Position = 0;
  if (EFI_ERROR (Shell->GetFilePosition (Stream->Handle, &Position))) {
    return -1;
  }

  return (long)Position;
}

int
fputs (
  IN CONST CHAR8  *Str,
  IN FILE         *Stream
  )
{
  EFI_SHELL_PROTOCOL  *Shell;
  UINTN                Size;

  if ((Stream == NULL) || (Str == NULL)) {
    return EOF;
  }

  Shell = CcompatGetShell ();
  if (Shell == NULL) {
    return EOF;
  }

  Size = AsciiStrLen (Str);
  if (EFI_ERROR (Shell->WriteFile (Stream->Handle, &Size, (VOID *)Str))) {
    return EOF;
  }

  return 0;
}

void
perror (
  IN CONST CHAR8  *Str
  )
{
  CHAR8        Buffer[256];
  CONST CHAR8  *Message;
  UINTN        Length;
  UINTN        Index;

  Length = 0;

  if (Str != NULL) {
    for (Index = 0; (Str[Index] != '\0') && (Length < (sizeof (Buffer) - 1)); Index++) {
      Buffer[Length++] = Str[Index];
    }
    if (Length < (sizeof (Buffer) - 3)) {
      Buffer[Length++] = ':';
      Buffer[Length++] = ' ';
    }
  }

  Message = "Unknown error\r\n";
  for (Index = 0; (Message[Index] != '\0') && (Length < (sizeof (Buffer) - 1)); Index++) {
    Buffer[Length++] = Message[Index];
  }
  Buffer[Length] = '\0';

  CcompatConsoleWrite (Buffer);
}

void
exit (
  IN int  Status
  )
{
  //
  // StdLib's exit() terminated the process.  A no-op here would let error
  // paths that call exit() fall through into code that assumes valid data
  // (e.g. CheckJsonIsExist() when the JSON file is missing), so terminate
  // the application image instead.
  //
  gBS->Exit (gImageHandle, (Status == 0) ? EFI_SUCCESS : EFI_ABORTED, 0, NULL);
}

unsigned long
strtoul (
  IN  CONST CHAR8  *Nptr,
  OUT CHAR8       **EndPtr,
  IN  int           Base
  )
{
  CONST CHAR8     *Walk;
  unsigned long    Accumulator;
  int              Any;
  int              Negative;
  int              Current;
  int              Radix;

  Accumulator = 0;
  Any         = 0;
  Negative    = 0;
  Walk        = Nptr;

  if (Nptr == NULL) {
    if (EndPtr != NULL) {
      *EndPtr = (CHAR8 *)Nptr;
    }
    return 0;
  }

  while (ccompat_isspace ((int)(UINT8)*Walk)) {
    Walk++;
  }

  if (*Walk == '-') {
    Negative = 1;
    Walk++;
  } else if (*Walk == '+') {
    Walk++;
  }

  Radix = Base;
  if (((Radix == 0) || (Radix == 16)) && (Walk[0] == '0') && ((Walk[1] == 'x') || (Walk[1] == 'X'))) {
    Walk += 2;
    Radix = 16;
  } else if (Radix == 0) {
    Radix = (Walk[0] == '0') ? 8 : 10;
  }

  for ( ; ;) {
    Current = (UINT8)*Walk;
    if ((Current >= '0') && (Current <= '9')) {
      Current -= '0';
    } else if ((Current >= 'a') && (Current <= 'z')) {
      Current = Current - 'a' + 10;
    } else if ((Current >= 'A') && (Current <= 'Z')) {
      Current = Current - 'A' + 10;
    } else {
      break;
    }

    if (Current >= Radix) {
      break;
    }

    Accumulator = Accumulator * (unsigned long)Radix + (unsigned long)Current;
    Any         = 1;
    Walk++;
  }

  if (EndPtr != NULL) {
    *EndPtr = (CHAR8 *)(Any ? Walk : Nptr);
  }

  return Negative ? (unsigned long)(-(long)Accumulator) : Accumulator;
}

char *
strdup (
  IN CONST CHAR8  *Str
  )
{
  UINTN  Length;
  CHAR8  *Copy;

  if (Str == NULL) {
    return NULL;
  }

  Length = AsciiStrLen (Str) + 1;
  Copy   = (CHAR8 *)AllocatePool (Length);
  if (Copy != NULL) {
    CopyMem (Copy, Str, Length);
  }

  return Copy;
}

//
// ---------------------------------------------------------------------------
// MSVC CRT compatibility: satisfy the _fltused symbol that the compiler
// emits when floating-point operations are present.
// ---------------------------------------------------------------------------
//
int _fltused = 0;


