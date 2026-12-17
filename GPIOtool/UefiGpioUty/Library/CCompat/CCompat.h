/** @file
  C standard library compatibility layer implemented on top of UEFI APIs.

  This header provides a small subset of the C standard library (types,
  macros and functions) that the UefiGpioUty tool depends upon, without
  requiring Intel's StdLib package.

  Copyright (c) 2026, Pegatron Corporation. All rights reserved.<BR>
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#ifndef CCOMPAT_H_
#define CCOMPAT_H_

#include <Uefi.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/MemoryAllocationLib.h>

//
// Portable "static inline" keyword (EDK II does not define one).
//
#ifndef CCOMPAT_INLINE
#define CCOMPAT_INLINE  static __inline
#endif

//
// size_t
//
#ifndef CCOMPAT_SIZE_T_DEFINED
#define CCOMPAT_SIZE_T_DEFINED
typedef UINTN size_t;
#endif

//
// FILE  - opaque stream handle. The actual handle stored is a
//         SHELL_FILE_HANDLE (typedef VOID *) obtained from the Shell
//         protocol. The definition is kept opaque so this header does not
//         need to pull in the Shell protocol header.
//
#ifndef CCOMPAT_FILE_DEFINED
#define CCOMPAT_FILE_DEFINED
typedef struct {
  VOID  *Handle;
} FILE;
#endif

//
// C standard constants
//
#ifndef EOF
#define EOF  (-1)
#endif

#ifndef SEEK_SET
#define SEEK_SET  0
#endif

#ifndef SEEK_CUR
#define SEEK_CUR  1
#endif

#ifndef SEEK_END
#define SEEK_END  2
#endif

#ifndef EXIT_SUCCESS
#define EXIT_SUCCESS  0
#endif

#ifndef EXIT_FAILURE
#define EXIT_FAILURE  1
#endif

//
// <limits.h> / <float.h> constants used by cJSON.
//
#ifndef INT_MAX
#define INT_MAX  0x7fffffff
#endif

#ifndef INT_MIN
#define INT_MIN  (-2147483647 - 1)
#endif

#ifndef DBL_EPSILON
#define DBL_EPSILON  2.2204460492503131e-16
#endif

//
// ---------------------------------------------------------------------------
// Inline implementations of the small helper routines.  These are defined
// before the aliasing macros so that the macro bodies can expand to them.
// ---------------------------------------------------------------------------
//

CCOMPAT_INLINE
int
ccompat_isdigit (
  int  c
  )
{
  return (c >= '0' && c <= '9');
}

CCOMPAT_INLINE
int
ccompat_isalpha (
  int  c
  )
{
  return ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'));
}

CCOMPAT_INLINE
int
ccompat_isspace (
  int  c
  )
{
  return (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v');
}

CCOMPAT_INLINE
int
ccompat_tolower (
  int  c
  )
{
  return (c >= 'A' && c <= 'Z') ? (c + ('a' - 'A')) : c;
}

CCOMPAT_INLINE
int
ccompat_toupper (
  int  c
  )
{
  return (c >= 'a' && c <= 'z') ? (c - ('a' - 'A')) : c;
}

CCOMPAT_INLINE
char *
ccompat_strcpy (
  char        *Dest,
  const char  *Src
  )
{
  char  *Result;

  Result = Dest;
  while ((*Dest++ = *Src++) != '\0') {
  }

  return Result;
}

CCOMPAT_INLINE
char *
ccompat_strncpy (
  char        *Dest,
  const char  *Src,
  size_t       Count
  )
{
  char  *Result;

  Result = Dest;
  while (Count != 0) {
    if ((*Dest = *Src) != '\0') {
      Src++;
    }
    Dest++;
    Count--;
  }

  return Result;
}

CCOMPAT_INLINE
char *
ccompat_strcat (
  char        *Dest,
  const char  *Src
  )
{
  char  *Result;

  Result = Dest;
  while (*Dest != '\0') {
    Dest++;
  }
  while ((*Dest++ = *Src++) != '\0') {
  }

  return Result;
}

CCOMPAT_INLINE
char *
ccompat_strchr (
  const char  *Str,
  int          Char
  )
{
  while (*Str != '\0') {
    if (*Str == (char)Char) {
      return (char *)Str;
    }
    Str++;
  }
  if ((char)Char == '\0') {
    return (char *)Str;
  }
  return NULL;
}

CCOMPAT_INLINE
char *
ccompat_strrchr (
  const char  *Str,
  int          Char
  )
{
  const char  *Last;

  Last = NULL;
  while (*Str != '\0') {
    if (*Str == (char)Char) {
      Last = Str;
    }
    Str++;
  }
  if ((char)Char == '\0') {
    return (char *)Str;
  }
  return (char *)Last;
}

// memset is handled by a function-like macro below (MSVC intrinsic conflict).

CCOMPAT_INLINE
int
ccompat_atoi (
  const char  *Str
  )
{
  int  Sign;
  int  Value;

  Sign  = 1;
  Value = 0;
  if (Str == NULL) {
    return 0;
  }
  while (ccompat_isspace ((int)(UINT8)*Str)) {
    Str++;
  }
  if (*Str == '-') {
    Sign = -1;
    Str++;
  } else if (*Str == '+') {
    Str++;
  }
  while (*Str >= '0' && *Str <= '9') {
    Value = Value * 10 + (*Str - '0');
    Str++;
  }
  return Sign * Value;
}

CCOMPAT_INLINE
double
ccompat_fabs (
  double  Value
  )
{
  return (Value < 0.0) ? -Value : Value;
}

CCOMPAT_INLINE
double
ccompat_floor (
  double  Value
  )
{
  INT64  Integer;

  Integer = (INT64)Value;
  if ((double)Integer > Value) {
    Integer--;
  }
  return (double)Integer;
}

/**
  Integer-exponent power. cJSON only ever calls pow() with an integer
  exponent (10^(integer)), so a simple exponentiation-by-squaring is enough.
**/
CCOMPAT_INLINE
double
ccompat_pow (
  double  Base,
  int     Exp
  )
{
  double  Result;
  int     NegExp;

  Result = 1.0;
  NegExp = 0;
  if (Exp < 0) {
    NegExp = 1;
    Exp    = -Exp;
  }
  while (Exp != 0) {
    if ((Exp & 1) != 0) {
      Result *= Base;
    }
    Base *= Base;
    Exp >>= 1;
  }
  return NegExp ? (1.0 / Result) : Result;
}

//
// ---------------------------------------------------------------------------
// Macro aliases.  Object-like macros are used where possible so that taking
// the address of the routine also works (cJSON assigns malloc/free to
// function pointers).
// ---------------------------------------------------------------------------
//

//
// Allocation: map directly onto the UEFI memory allocation routines.
//
#ifndef malloc
#define malloc  AllocatePool
#endif

#ifndef free
#define free  FreePool
#endif

//
// String / memory routines provided by BaseLib / BaseMemoryLib.
//
#ifndef strcmp
#define strcmp  AsciiStrCmp
#endif

#ifndef strncmp
#define strncmp  AsciiStrnCmp
#endif

#ifndef strlen
#define strlen  AsciiStrLen
#endif

#ifndef memcpy
#define memcpy  CopyMem
#endif

//
// Routines implemented as inline helpers.
//
#define memset(d, v, n)  SetMem (d, (UINTN)(n), (UINT8)(v))

#ifndef strcpy
#define strcpy  ccompat_strcpy
#endif

#ifndef strncpy
#define strncpy  ccompat_strncpy
#endif

#ifndef strcat
#define strcat  ccompat_strcat
#endif

#ifndef strchr
#define strchr  ccompat_strchr
#endif

#ifndef strrchr
#define strrchr  ccompat_strrchr
#endif

#ifndef isdigit
#define isdigit  ccompat_isdigit
#endif

#ifndef isalpha
#define isalpha  ccompat_isalpha
#endif

#ifndef isspace
#define isspace  ccompat_isspace
#endif

#ifndef tolower
#define tolower  ccompat_tolower
#endif

#ifndef toupper
#define toupper  ccompat_toupper
#endif

#ifndef atoi
#define atoi  ccompat_atoi
#endif

#ifndef fabs
#define fabs  ccompat_fabs
#endif

#ifndef floor
#define floor  ccompat_floor
#endif

#ifndef pow
#define pow(Base, Exp)  ccompat_pow ((Base), (Exp))
#endif

//
// Functions implemented in CCompat.c.
//
int EFIAPI
printf (
  const char  *Format,
  ...
  );

int EFIAPI
fprintf (
  FILE        *Stream,
  const char  *Format,
  ...
  );

int EFIAPI
sprintf (
  char        *Buffer,
  const char  *Format,
  ...
  );

FILE *
fopen (
  const char  *FileName,
  const char  *Mode
  );

int
fclose (
  FILE  *Stream
  );

size_t
fread (
  void   *Ptr,
  size_t  Size,
  size_t  Count,
  FILE   *Stream
  );

size_t
fwrite (
  const void  *Ptr,
  size_t       Size,
  size_t       Count,
  FILE        *Stream
  );

int
fseek (
  FILE  *Stream,
  long   Offset,
  int    Origin
  );

long
ftell (
  FILE  *Stream
  );

int
fputs (
  const char  *Str,
  FILE        *Stream
  );

void
perror (
  const char  *Str
  );

void
exit (
  int  Status
  );

unsigned long
strtoul (
  const char  *Nptr,
  char       **EndPtr,
  int          Base
  );

char *
strdup (
  const char  *Str
  );

#endif // CCOMPAT_H_
