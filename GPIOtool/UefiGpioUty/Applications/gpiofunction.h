#include <IndustryStandard/SmBios.h>			//For Product Name
#include <Protocol/Smbios.h>					//For Product Name
#include <Library/IoLib.h>						//For PciRead16
#include <Protocol/PciIo.h>						//For EFI_PCI_IO_PROTOCOL
#include <Protocol/PciRootBridgeIo.h>			//For use EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL

#define	BASE_ADDRESS_MCFG	0x80000000    	//Port Mapping Base Address
#define PCH_PCR_ADDRESS(Community, PADCFG)	(UINT32)((Community << 16) | PADCFG)
#define	PCI_PCIE_ADDR(bus, dev, func, reg) \
	(UINT64) ( \
	(((UINTN) bus) & 0xff) << 20)	| \
	(((UINTN) dev) & 0x1f) << 15)	| \
	(((UINTN) func) & 0x07) << 12)	| \
	((UINTN) reg) & 0xfff))

#define EFI_PCI_ADDRESS(bus, dev, func, reg) \
  (UINT64) ( \
  (((UINTN) bus) << 16) | \
  (((UINTN) dev) << 11) | \
  (((UINTN) func) << 8) | \
  (((UINTN) (reg)) < 256 ? ((UINTN) (reg)) : (UINT64) (LShiftU64 ((UINT64) (reg), 32))))

#define EFI_SMBIOS_TABLE_GUID \
 { \
    0xeb9d2d31, 0x2d88, 0x11d3, {0x9a, 0x16, 0x0, 0x90, 0x27, 0x3f, 0xc1, 0x4d} \
 }
 
#define MAX_SMBIOS_STRING_SIZE   0x300

extern EFI_GUID gEfiSmbiosTableGuid;

UINT8
Unicode2AsciiConversion (
	  OUT CHAR8    *AsciiStr,
	  IN  CHAR16   *UnicodeStr );

EFI_STATUS
SmbiosGetOptionalStringByIndex (
  IN      CHAR8                   *OptionalStrStart,
  IN      UINT8                   Index,
  OUT     CHAR16                  **String
  );
  
EFI_STATUS
SmbiosRead(
	OUT	CHAR16 **String
	);

EFI_STATUS
ReadIO_Port32(
	UINT32	Offset,
	UINT32	*Value
	);

EFI_STATUS
WriteIO_Port32(
	UINT32	Offset,
	UINT32	*Value
  );
	
EFI_STATUS
GetMmio32 (                  
	UINT32	Offset,
	UINT32	*Value
	);

EFI_STATUS
SetMmio32 (
	UINT32	Offset,
	UINT32	*RegVal
	);

EFI_STATUS 
GetPciVendor ( 
	UINTN 	Bus,
	UINTN	Dev,
	UINTN	Func,
	UINT16  *value
	);
	
EFI_STATUS 
GetPciGpioBase ( 
	UINTN 	Bus,
	UINTN	Device,
	UINTN	Function,
	UINTN	Seg,
	UINT32  *Value
  ) ;