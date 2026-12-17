#include <Library/CCompat/CCompat.h>
#include <Library/UefiLib.h>
#include <Library/ShellLib.h>
#include <Library/UefiBootServicesTableLib.h> 	//For use gST and gBS
#include <gpiofunction.h>

UINT8
Unicode2AsciiConversion (
	OUT CHAR8    *AsciiStr,
	IN  CHAR16   *UnicodeStr
	)
{
	UINT8   Length = 0;

	while (TRUE) {
	    *AsciiStr = (CHAR8) *(UnicodeStr++);
	    Length++;
	    if (*(AsciiStr++) == '\0') {
	        return Length;
	    }
	}
}	
	
VOID
GetValidSMBIOSString(
	OUT  CHAR8     *AsciiStr,
	IN   CHAR16    *UnicodeStr
	)
{
    CHAR16  TempUnicodeString[MAX_SMBIOS_STRING_SIZE];
    UINTN   Length;

    Length = StrSize (UnicodeStr);

    ZeroMem (&TempUnicodeString[0], Length);

    //
    // Validating string size
    //
    if ( Length >= MAX_SMBIOS_STRING_SIZE ) {

        //
        // Truncate size to maximum allowable
        //
        Length = MAX_SMBIOS_STRING_SIZE - 1;
    }
    StrnCpyS (TempUnicodeString, MAX_SMBIOS_STRING_SIZE, UnicodeStr, Length);
    Unicode2AsciiConversion (AsciiStr, TempUnicodeString);
}

EFI_STATUS
SmbiosGetOptionalStringByIndex(
	IN	CHAR8	*OptionalStrStart,
	IN	UINT8	Index,
	OUT	CHAR8	**String
	)
{
	UINTN          StrSize;

	if (Index == 0) {
		return EFI_INVALID_PARAMETER;
	}

	StrSize = 0;
	do {
		//Print(L"StrSize = %d, Index = %d\n", StrSize, Index);
		Index--;
		OptionalStrStart += StrSize;
		StrSize           = AsciiStrSize (OptionalStrStart); // size includes null terminator
		// SMBIOS strings are NULL terminated, and end of all strings is indicated with NULL
		// loop until at end of all SMBIOS strings (found NULL terminator at string index past string's NULL), and Index != 0
	} while (OptionalStrStart[StrSize] != 0 && Index != 0);

	if ((Index != 0) || (StrSize == 1)) {
		//
		// Meet the end of strings set but Index is non-zero
		return EFI_INVALID_PARAMETER;
	} else {
		//Print(L"OptionalStrStart = %a\n", OptionalStrStart);
		*String = OptionalStrStart;
		//AsciiStrToUnicodeStr (OptionalStrStart, *String);
	}

	return EFI_SUCCESS;
}


EFI_STATUS
SmbiosRead(
	OUT	CHAR8 **String
	)
{
	EFI_STATUS                		Status; 
	EFI_SMBIOS_PROTOCOL             *SmbiosProtocol;
	EFI_SMBIOS_HANDLE               SmbiosHandle = SMBIOS_HANDLE_PI_RESERVED;	
	SMBIOS_TABLE_TYPE1              *Type1Structure;
	EFI_SMBIOS_TYPE                 SmbiosType;
	UINT8                           StrIndex;
	//CHAR16                          *NewString;
	
	// Step1: LocateProtocol with GUID gEfiSmbiosProtocolGuid & Protocol SmbiosProtocol
    Status = gBS->LocateProtocol (
                &gEfiSmbiosProtocolGuid,
                NULL,
                (VOID **) &SmbiosProtocol);

	if( Status != EFI_SUCCESS ){
		Print(L"LocateProtocol = %X\n", Status);
		return Status;
	}
	
	// Step2-1: Fetch SMBIOS data into conpatiable structure with given SmBiosType (Type1)    
    SmbiosType = EFI_SMBIOS_TYPE_SYSTEM_INFORMATION;
    Status = SmbiosProtocol->GetNext( SmbiosProtocol, &SmbiosHandle, &SmbiosType, (EFI_SMBIOS_TABLE_HEADER **) &Type1Structure, NULL);
	if( Status != EFI_SUCCESS ){
		Print(L"SmbiosProtocol->GetNext = %X\n", Status);
		return Status;
	}
	
	// Step3-1: Get Optional String by given index
    //NewString     = AllocateZeroPool (MAX_SMBIOS_STRING_SIZE);  // dont forget to FreePool     
    StrIndex = Type1Structure->ProductName; 
    Status = SmbiosGetOptionalStringByIndex((CHAR8*)((UINT8*)Type1Structure + Type1Structure->Hdr.Length), StrIndex, String);
	
	if( Status != EFI_SUCCESS ){
		Print(L"SmbiosGetOptionalStringByIndex = %X\n", Status);
		return Status;
	}
	
	//*String = (CHAR16 *)NewString;
	return Status;
}

EFI_STATUS
ReadIO_Port32(
	UINT32	Offset,
	UINT32	*Value
  )
{
	UINT32	temp_Value;
	temp_Value = IoRead32( BASE_ADDRESS_MCFG | Offset );
	
	if(temp_Value == 0xFFFFFFFF)
		return EFI_LOAD_ERROR;
	
	//Print(L"Value = %X", temp_Value);
	*Value = temp_Value;
	return EFI_SUCCESS;
}

EFI_STATUS
WriteIO_Port32(
	UINT32	Offset,
	UINT32	*Value
  )
{
	if(Offset == 0xFFFFFFFF)
		return EFI_LOAD_ERROR;
	
	IoWrite32( BASE_ADDRESS_MCFG | Offset , *Value);
	return EFI_SUCCESS;
}

EFI_STATUS 
GetPciVendor ( 
	UINTN 	Bus,
	UINTN	Device,
	UINTN	Function,
	UINT32  *Value
  ) 
{ 
	EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL *PciRootBridgeIo= NULL;
    EFI_PCI_IO_PROTOCOL        		*PciIo;
	UINTN							HandleCount;
	EFI_HANDLE						*HandleBuffer;
    EFI_STATUS                		Status; 
	UINTN							GSeg, GBus, GDev, GFunc;
	UINTN							n = 0;
	
	gBS->LocateProtocol (&gEfiPciRootBridgeIoProtocolGuid, NULL, &PciRootBridgeIo);

	Status = gBS->LocateHandleBuffer (
                 ByProtocol,
                 &gEfiPciIoProtocolGuid,
                 NULL,
                 &HandleCount,
                 &HandleBuffer
                 );
				 
    for (n = 0; n < HandleCount; n++) 
	{
        Status = gBS->HandleProtocol (HandleBuffer[n], &gEfiPciIoProtocolGuid, &PciIo);
        PciIo->GetLocation (
                  PciIo,
                  &GSeg,
                  (UINTN *)&GBus,
                  (UINTN *)&GDev,
                  (UINTN *)&GFunc
                  );

		if(Bus == GBus && Device == GDev && Function == GFunc){
			break;
		}
			
		if(GBus == 0x7F || GBus == 0xFF){
			continue;
		}  
	}
	//read deviceID and vendorID 
	PciIo->Pci.Read( 
		PciIo, 
		EfiPciIoWidthUint32, 
		0,  //Start offset(0 = VendorID, 2 = DeviceID)
		1, 
		Value 
	);
    //Print(L"VendorID: 0x%08x   DeviceID: 0x%08x",lVendorID, lDeviceID);
	//Print(L"Value = %08X", *Value);
	if (HandleBuffer) {
        gBS->FreePool(HandleBuffer);
    }
    return Status; 
}
/*
 Jack_C003 mask +
EFI_STATUS
GetMmio32 (
	UINT32	Offset,
	UINT32	*Value
	)
{
	EFI_PCI_IO_PROTOCOL        		*PciIo;
	EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL *PciRootBridgeIo= NULL;
	EFI_STATUS	Status;
	
	//Print(L"Port_Ofset = %X\r\n", Offset);
	gBS->LocateProtocol (&gEfiPciRootBridgeIoProtocolGuid, NULL, &PciRootBridgeIo);
	Status = PciRootBridgeIo->Mem.Read (
                          PciRootBridgeIo,
                          EfiPciWidthUint32,
                          (UINT64) Offset,
                          1,
                          Value
                          );
	return Status;
}

EFI_STATUS
GetMmio8 (
	UINT32	Offset,
	UINT8	*Value
	)
{
	EFI_PCI_IO_PROTOCOL        		*PciIo;
	EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL *PciRootBridgeIo= NULL;
	EFI_STATUS	Status;
	
	//Print(L"Port_Ofset = %X\r\n", Offset);
	gBS->LocateProtocol (&gEfiPciRootBridgeIoProtocolGuid, NULL, &PciRootBridgeIo);
	Status = PciRootBridgeIo->Mem.Read (
                          PciRootBridgeIo,
                          EfiPciWidthUint8,
                          (UINT64) Offset,
                          1,
                          Value
                          );
	return Status;
}

EFI_STATUS
SetMmio32 (
	UINT32	Offset,
	UINT32	*RegVal
	)
{
	EFI_PCI_IO_PROTOCOL        		*PciIo;
	EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL *PciRootBridgeIo= NULL;
	EFI_STATUS	Status;
	
	//Print(L"Port_Ofset = %X\r\n", Offset);
	gBS->LocateProtocol (&gEfiPciRootBridgeIoProtocolGuid, NULL, &PciRootBridgeIo);
	Status = PciRootBridgeIo->Mem.Write (
                          PciRootBridgeIo,
                          EfiPciWidthUint32,
                          (UINT64) Offset,
                          1,
                          RegVal
                          );
	return Status;
}

EFI_STATUS
SetMmio8 (
	UINT32	Offset,
	UINT8	*RegVal
	)
{
	EFI_PCI_IO_PROTOCOL        		*PciIo;
	EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL *PciRootBridgeIo= NULL;
	EFI_STATUS	Status;
	
	//Print(L"Port_Ofset = %X\r\n", Offset);
	gBS->LocateProtocol (&gEfiPciRootBridgeIoProtocolGuid, NULL, &PciRootBridgeIo);
	Status = PciRootBridgeIo->Mem.Write (
                          PciRootBridgeIo,
                          EfiPciWidthUint8,
                          (UINT64) Offset,
                          1,
                          RegVal
                          );
	return Status;
}




Jack_C003 mask - 
*/


// Jack_C003 +
EFI_STATUS
GetMmio32 (
	UINT32	Offset,
	UINT32	*Value,
	int   	isMMIO
	)
{
	EFI_PCI_IO_PROTOCOL        		*PciIo;
	EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL *PciRootBridgeIo= NULL;
	EFI_STATUS	Status;
	
	if (isMMIO>0){
		
		//printf("Offset: %X\r\n",Offset);
		*Value = MmioRead32(Offset);
		//printf("GetMmio32 Offset: %X\r\n",Offset);
		//printf("Value: %X\r\n",Value);
		//Status = EFI_SUCCESS;
		//return Status;
	}
	else{
	//Print(L"Port_Ofset = %X\r\n", Offset);
	gBS->LocateProtocol (&gEfiPciRootBridgeIoProtocolGuid, NULL, &PciRootBridgeIo);
	Status = PciRootBridgeIo->Mem.Read (
                          PciRootBridgeIo,
                          EfiPciWidthUint32,
                          (UINT64) Offset,
                          1,
                          Value
                          );
}




	return Status;
}

EFI_STATUS
GetMmio8 (
	UINT32	Offset,
	UINT8	*Value,
	int		isMMIO
	)
{
	EFI_PCI_IO_PROTOCOL        		*PciIo;
	EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL *PciRootBridgeIo= NULL;
	EFI_STATUS	Status;
	if (isMMIO>0){
		
		//printf("Offset: %X\r\n",Offset);
		*Value = MmioRead8(Offset);
		//printf("GetMmio8 Offset: %X\r\n",Offset);
		//printf("GetMmio8 Value: %X\r\n",Value);
		//printf("GetMmio8 *Value: %X\r\n",*Value);
		//Status = EFI_SUCCESS;
		//return Status;
	}
	else{
	//Print(L"Port_Ofset = %X\r\n", Offset);
	gBS->LocateProtocol (&gEfiPciRootBridgeIoProtocolGuid, NULL, &PciRootBridgeIo);
	Status = PciRootBridgeIo->Mem.Read (
                          PciRootBridgeIo,
                          EfiPciWidthUint8,
                          (UINT64) Offset,
                          1,
                          Value
                          );
	}
	return Status;
}

EFI_STATUS
SetMmio32 (
	UINT32	Offset,
	UINT32	*RegVal,
	int		isMMIO
	)
{
	EFI_PCI_IO_PROTOCOL        		*PciIo;
	EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL *PciRootBridgeIo= NULL;
	EFI_STATUS	Status;
	if (isMMIO>0){	
		//printf("Offset: %X\r\n",Offset);
		Status = MmioWrite32(Offset, *RegVal);
		//printf("Offset: %X\r\n",Offset);
		//printf("RegVal32: %X\r\n",RegVal);
		//Status = EFI_SUCCESS;
		if (Status != EFI_SUCCESS)
		{
		//printf("SetMmio32 fail\r\n");
		//Print(L"SetMmio32: %r\n",Status);
		//printf("Offset: %X\r\n",Offset);
		//printf("SetMmio32 RegVal32: %X\r\n",RegVal);
		//printf("SetMmio32 *RegVal32: %X\r\n",*RegVal);
		}
		return Status;
	}
	else{
	//Print(L"Port_Ofset = %X\r\n", Offset);
	gBS->LocateProtocol (&gEfiPciRootBridgeIoProtocolGuid, NULL, &PciRootBridgeIo);
	Status = PciRootBridgeIo->Mem.Write (
                          PciRootBridgeIo,
                          EfiPciWidthUint32,
                          (UINT64) Offset,
                          1,
                          RegVal
                          );
	}
	return Status;
}

EFI_STATUS
SetMmio8 (
	UINT32	Offset,
	UINT8	*RegVal,
	int		isMMIO
	)
{
	EFI_PCI_IO_PROTOCOL        		*PciIo;
	EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL *PciRootBridgeIo= NULL;
	EFI_STATUS	Status;
	if (isMMIO>0){	
		//printf("Offset: %X\r\n",Offset);
		Status = MmioWrite8(Offset, *RegVal);
		//printf("\r\n");
		//printf("SetMmio8 Offset: %X\r\n",Offset);
		//printf("SetMmio8 RegVal8: %X\r\n",RegVal);
		//printf("SetMmio8 *RegVal8: %X\r\n",*RegVal);
		//Status = EFI_SUCCESS;
		if (Status != EFI_SUCCESS)
		{
		//printf("SetMmio8 fail\r\n");
		//Print(L"SetMmio8Status: %r \n",Status);
		}
		return Status;
	}
	else{
	//Print(L"Port_Ofset = %X\r\n", Offset);
	gBS->LocateProtocol (&gEfiPciRootBridgeIoProtocolGuid, NULL, &PciRootBridgeIo);
	Status = PciRootBridgeIo->Mem.Write (
                          PciRootBridgeIo,
                          EfiPciWidthUint8,
                          (UINT64) Offset,
                          1,
                          RegVal
                          );
	}
	return Status;
}


// Jack_C003 -
EFI_STATUS 
GetPciGpioBase ( 
	UINTN 	Bus,
	UINTN	Device,
	UINTN	Function,
	UINTN	Seg,
	UINT32  *Value
  ) 
{ 
	EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL *PciRootBridgeIo= NULL;
    EFI_PCI_IO_PROTOCOL        		*PciIo;
	UINTN							HandleCount;
	EFI_HANDLE						*HandleBuffer;
    EFI_STATUS                		Status; 
	UINTN							GSeg, GBus, GDev, GFunc;
	UINTN							n = 0;
	
	gBS->LocateProtocol (&gEfiPciRootBridgeIoProtocolGuid, NULL, &PciRootBridgeIo);

	Status = gBS->LocateHandleBuffer (
                 ByProtocol,
                 &gEfiPciIoProtocolGuid,
                 NULL,
                 &HandleCount,
                 &HandleBuffer
                 );
				 
    for (n = 0; n < HandleCount; n++) 
	{
        Status = gBS->HandleProtocol (HandleBuffer[n], &gEfiPciIoProtocolGuid, &PciIo);
        PciIo->GetLocation (
                  PciIo,
                  &GSeg,
                  (UINTN *)&GBus,
                  (UINTN *)&GDev,
                  (UINTN *)&GFunc
                  );

		if(Bus == GBus && Device == GDev && Function == GFunc){
			break;
		}
			
		if(GBus == 0x7F || GBus == 0xFF){
			continue;
		}  
	}
	//read deviceID and vendorID 
	PciIo->Pci.Read( 
		PciIo, 
		EfiPciIoWidthUint32, 
		Seg,  		//Start offset(0 = VendorID, 2 = DeviceID)
		1, 
		Value 
	);
    //Print(L"VendorID: 0x%08x   DeviceID: 0x%08x",lVendorID, lDeviceID);
	//Print(L"Value = %08X", *Value);
	if (HandleBuffer) {
        gBS->FreePool(HandleBuffer);
    }
    return Status; 
}
