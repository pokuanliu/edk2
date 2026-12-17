#include  <Uefi.h>
#include  <Library/UefiLib.h>
#include  <Library/ShellCEntryLib.h>
#include  <Library/IoLib.h>
//----------------------------------
#include  <Library/CCompat/CCompat.h>
//#include  <string.h>
//#include  <ctype.h>
//----------------------------------
#include  <Library/GUI.h>
#include  <gpiofunction.h>
#include  <cjsonfunction.h>

#define		VERSION				"1.3b.15"
#define		DEVELOPER 			"[Allen_dbg]"
#define     AMD_DEVELOPER       "James"
#define		DATE    			"2022/03/31"
#define		PLATFORM_SPACE		10
#define		GROUP_SPACE			20
#define		FAMILY_SPACE		10
#define		DEVID_SPACE			50

VOID HelpDialog(VOID)
{
	int	 infoCols = 20;
	
	GUI_SetColor(0x1F);
	GUI_SetPosition(infoCols, 3);
	//printf("                                                                                \r\n");space x 80
	printf("             - HELP MENU -             \r\n");
	GUI_SetPosition(infoCols, 4);
	printf("                                       \r\n");
	GUI_SetPosition(infoCols, 5);
	printf("[MAIN Frame]                           \r\n");
	GUI_SetPosition(infoCols, 6);
	printf(" F1        : Show this menu            \r\n");
	GUI_SetPosition(infoCols, 7);
	printf(" F2        : Show Platform List        \r\n");
	GUI_SetPosition(infoCols, 8);
	printf(" F3        : Dump file                 \r\n");
	GUI_SetPosition(infoCols, 9);
	printf(" F4        : Load file                 \r\n");
	GUI_SetPosition(infoCols, 10);
	printf(" PgDn      : Next Group                \r\n");
	GUI_SetPosition(infoCols, 11);
	printf(" PgUp      : Previous Group            \r\n");
	GUI_SetPosition(infoCols, 12);
	printf(" ENTER     : Change Any States         \r\n");
	GUI_SetPosition(infoCols, 13);
	printf(" ESC       : Exit Tool                 \r\n");
	GUI_SetPosition(infoCols, 14);
	printf("                                       \r\n");
}

VOID DisplayPlatformInfo(Common_Information c, GPIO_Platform_Table p, GPIO_Group_Attribute g)
{
	GUI_SetColor(0x0F);
	GUI_ScreenClean();
	// Jack_C004 +
		if(p.AMD_GPIO_BaseAddress != NULL)
	{
		printf("TABLE_VERSION = %s\r\n", c.Table_Version);
		printf("PCH_ChipName = %s\r\n", c.PCH_ChipName);
		printf("PCH_Device_ID = 0x%08X\r\n", c.PCH_Device_ID);
		printf("Product_Name = %s\r\n", c.Product_Name);
		printf("GPIO_Bus = %X\r\n", p.GPIO_Bus);
		printf("GPIO_Device = %X\r\n", p.GPIO_Device);
		printf("GPIO_Function = %X\r\n", p.GPIO_Function);
		printf("AMD_GPIO_BASE_ADDRESS = 0x%08X\r\n", p.AMD_GPIO_BaseAddress);
		printf("\r\n");
		printf("Group_Size = %d\r\n", g.Group_Size);
		printf("SHIFT_MODE = %d\r\n",g.PADSHF.ModeSHF);
		printf("SHIFT_TxDisable = %d\r\n", g.PADSHF.TxDisableSHF);
		printf("SHIFT_RXSTS = %d\r\nSHIFT_TXSTS = %d\r\n", g.PADSHF.RxStatusSHF, g.PADSHF.TxStatusSHF);
		printf("Gname  GCount  GComm  PADCFG  NPAD\r\n");
		for(int i = 0; i < g.Group_Size; i++)
		{
			printf("%5s  %6d  %5X  %6X  %4X\r\n", g.Group_Name[i], g.Group_Count[i], g.Group_Community[i], g.Group_PADCFG[i], g.NextPADCFG[i]);
		}
	}
	else
	{
	// Jack_C004 -
	printf("TABLE_VERSION = %s\r\n", c.Table_Version);
	printf("PCH_ChipName = %s\r\n", c.PCH_ChipName);
	printf("PCH_Device_ID = 0x%08X\r\n", c.PCH_Device_ID);
	printf("Product_Name = %s\r\n", c.Product_Name);
	printf("GPIO_Bus = %X\r\n", p.GPIO_Bus);
	printf("GPIO_Device = %X\r\n", p.GPIO_Device);
	printf("GPIO_Function = %X\r\n", p.GPIO_Function);
	printf("PORT_GPIOBASE = %X\r\n", p.IO_GPIOBASE);
	printf("PCH_PCR_BASE_ADDRESS = 0x%08X\r\n", p.PCH_PCR_BaseAddress);
	printf("\r\n");
	printf("Group_Size = %d\r\n", g.Group_Size);
	printf("SHIFT_MODE = %d\r\n",g.PADSHF.ModeSHF);
	printf("SHIFT_RxDisable = %d, SHIFT_TxDisable = %d\r\n", g.PADSHF.RxDisableSHF, g.PADSHF.TxDisableSHF);
	printf("SHIFT_RXSTS = %d, SHIFT_TXSTS = %d\r\n", g.PADSHF.RxStatusSHF, g.PADSHF.TxStatusSHF);
	printf("Gname  GCount  GComm  PADCFG  NPAD\r\n");
	for(int i = 0; i < g.Group_Size; i++)
	{
		printf("%5s  %6d  %5X  %6X  %4X\r\n", g.Group_Name[i], g.Group_Count[i], g.Group_Community[i],
										g.Group_PADCFG[i], g.NextPADCFG[i]);
	}
// Jack_C004 +
  }
// Jack_C004 -
}

int IdentifyPlatform(Common_Information *c, GPIO_Platform_Table *p, int *BoardNum)
{
	int	flag = 0;
	UINT32	Value;
	int	Table_Number = c->Table_Number;
    
	for(int i = 0; i < Table_Number; i++)
	{
		UINTN	bus = p[i].GPIO_Bus;
		UINTN	dev = p[i].GPIO_Device;
		UINTN	fun = p[i].GPIO_Function;
		
		if(GetPciVendor(bus, dev, fun, &Value) == EFI_SUCCESS){
			for(int j = 0; j < p[i].Family_Number; j++)
			{
				if(flag == 1)	break;
				if(p[i].Family_DevID[j] != NULL){
					for(int k = 0; k < p[i].Family_DevID_Number[j]; k++)
					{
						//printf("%X\r\n", p[i].Family_DevID[j][k]);
						//printf("%s\r\n", p[i].Family_DevID_Name[j][k]);
						if(p[i].Family_DevID[j][k] == Value){
							*BoardNum = i;
							c->PCH_ChipName = p[i].Family_DevID_Name[j][k];
							c->PCH_Device_ID = Value;
							//printf("ChipName = %s\r\n", c->PCH_ChipName);
							flag = 1;
							break;
						}
					}
				}
				if(flag == 1)	break;
				if(p[i].Family_Range[j] != NULL){
					for(int k = 0; k < p[i].Family_Range_Number[j]; k++)
					{
						for(int l = 0; l < 16; l++)
						{
							if((p[i].Family_Range[j][k] + l * 0x00010000) == Value){
								*BoardNum = i;
								c->PCH_ChipName = p[i].Family_Name[j];
								//printf("Family_Name = %s\r\n", c->PCH_ChipName);
								flag = 1;
								break;
							}
						}
					}
				}
				if(flag == 1)	break;
			}	//Family
		}
		else{
			printf("GetPciVendor Error.\r\n");
			return 1;
		}
	}
	
	if(flag == 0)	{printf("No Support this platform!\r\n");	return 1;}
	
	//GPIOBASE Init
	if(p[*BoardNum].IO_GPIOBASE != NULL)
	{
		UINT32	readvar;
		EFI_STATUS	Status;
		Status = GetPciGpioBase(p[*BoardNum].GPIO_Bus,  p[*BoardNum].GPIO_Device,  p[*BoardNum].GPIO_Function, p[*BoardNum].IO_GPIOBASE, &readvar);
		if( Status != EFI_SUCCESS ){
			printf("Get GPIOBASE Fail...\r\n");
			return 1;
		}
		else{
			p[*BoardNum].IO_GPIOBASE = readvar & 0x0000FF80 ;
			//printf("readvar = %X\r\n", p[*BoardNum].IO_GPIOBASE);
		}
	}
	return 0;
}

int GetPinValue(GPIO_Platform_Table p, GPIO_Group_Attribute g, GPIO_PAD_Information *pin)
{
	EFI_STATUS	Status;
	// Jack_C004_mask UINT32		readvar, Port_Ofset;
	// Jack_C004 +
	UINT32		readvar, Port_Ofset, iomux_Port_Ofset, iomux_readvar;
	// Jack_C004 -
	UINT32		Value;
	
	
	int		Count = 0;
	// Jack_C003 +
	int isMMIO = 0;
	// Jack_C003 -
	// Jack_C004_mask +
	/*
	if(p.IO_GPIOBASE == NULL)	//MMIO
	{	
		// Jack_C003 +
			isMMIO = 1;
		// Jack_C003 -
		UINT32		GPIOBase = p.PCH_PCR_BaseAddress;
		for(int i = 0; i < g.Group_Size; i++)
		{
			if ( g.Group_Count[i] == 0 )
			{
				break;
			}
			
			Port_Ofset = PCH_PCR_ADDRESS(g.Group_Community[i], g.Group_PADCFG[i]);
			//printf("Port_Ofset = %X\r\n", Port_Ofset);
			for(int j = 0; j < g.Group_Count[i]; j++) 
			{	

				// Jack_C003_mask Status = GetMmio32( GPIOBase | Port_Ofset , &readvar);
				// Jack_C003 +
				Status = GetMmio32( GPIOBase | Port_Ofset , &readvar, isMMIO);
				// Jack_C003 -
				if( Status != EFI_SUCCESS ) return 1;
				pin[Count].GPIO_Mode = ( (readvar >> g.PADSHF.ModeSHF)  & 3 ) ;
				pin[Count].GPIO_RxDisable = ( (readvar >> g.PADSHF.RxDisableSHF)  & 0x1 ) ;
				pin[Count].GPIO_TxDisable = ( (readvar >> g.PADSHF.TxDisableSHF)  & 0x1 ) ;
				pin[Count].GPIO_RXSTS = ( (readvar >> g.PADSHF.RxStatusSHF)  & 0x1  ) ;
				pin[Count].GPIO_TXSTS = ( (readvar >> g.PADSHF.TxStatusSHF)  & 0x1  ) ;
				pin[Count].PinNumber = Count;
				pin[Count].PinOffset = Port_Ofset;			
				//pin[Count].utility_X299.GPIO_NMI = ( (readvar >> 17)  & 0x1  ) ;							 
				//pin[Count].utility_X299.GPIO_SMI = ( (readvar >> 18)  & 0x1  ) ;							 
				//pin[Count].utility_X299.GPIO_SCI = ( (readvar >> 19)  & 0x1  ) ;							 
				//pin[Count].utility_X299.GPIO_APIC = ( (readvar >> 20)  & 0x1  ) ;							 
				//pin[Count].utility_X299.GPIO_Inv = ( (readvar >> 23)  & 0x1  ) ;	
				//printf("%4s_%2d   %5s %6s %6s %6s %6s %3s %3s %3s %3s   %6s \n" , usertype_GPIO_X299_ing[GPCom].GP_typein , GPAM  ,i7_ch[utility_X299.GPIO_mode] , i6_ch[utility_X299.GPIO_In] , i4_ch[utility_X299.GPIO_Out] , i5_ch[utility_X299.GPIO_RX_Level] , i3_ch[utility_X299.GPIO_TX_Level] , i2_ch[utility_X299.GPIO_NMI] , i1_ch[utility_X299.GPIO_SMI] , i0_ch[utility_X299.GPIO_SCI], i8_ch[utility_X299.GPIO_APIC], i9_ch[utility_X299.GPIO_Inv] );
				Port_Ofset += g.NextPADCFG[i];
				Count++; 
			}
		}
	}
	else		//Port IO
	{
		UINT32	GPIOBase = p.IO_GPIOBASE;
		for(int i = 0; i < g.Group_Size; i++)
		{
			if ( g.Group_Count[i] == 0 )
			{
				break;
			}
			
			Port_Ofset = GPIOBase + g.Group_Community[i];
			Status = ReadIO_Port32( Port_Ofset , &readvar);
			if( Status != EFI_SUCCESS ) return 1;
			for(int j = 0; j < g.Group_Count[i]; j++)
			{
				pin[Count + j].GPIO_Mode = ( (readvar >> j)  & 0x1 ) ;
				pin[Count + j].PinOffset = Port_Ofset;
			}
			
			Port_Ofset = GPIOBase + g.Group_PADCFG[i];
			Status = ReadIO_Port32( Port_Ofset , &readvar);
			if( Status != EFI_SUCCESS ) return 1;
			for(int j = 0; j < g.Group_Count[i]; j++)
			{
				if(( (readvar >> j)  & 0x1 ) == 1){		//input
					pin[Count + j].GPIO_TxDisable = 0;
					pin[Count + j].GPIO_RxDisable = 1;
				}
				else{									//output
					pin[Count + j].GPIO_TxDisable = 1;
					pin[Count + j].GPIO_RxDisable = 0;
				}
			}
			
			Port_Ofset = GPIOBase + g.NextPADCFG[i];
			Status = ReadIO_Port32( Port_Ofset , &readvar);
			if( Status != EFI_SUCCESS ) return 1;
			for(int j = 0; j < g.Group_Count[i]; j++)
			{
				if(pin[Count + j].GPIO_TxDisable == 1){
					pin[Count + j].GPIO_TXSTS = (readvar >> j)  & 0x1 ;
				}
				
				if(pin[Count + j].GPIO_RxDisable == 1){
					pin[Count + j].GPIO_RXSTS = (readvar >> j)  & 0x1 ;
				}
			}
			
			for(int j = 0; j < g.Group_Count[i]; j++)
			{
				pin[Count + j].PinNumber = Count + j;
			}
			
			Count += g.Group_Count[i];
		}	// For GroupSize
	}	//	For IO Mapped
	return 0;
	*/
	// Jack_C004_mask -
	// Jack_C004 +
	int     Count_temp = 0;
	if(p.AMD_GPIO_BaseAddress != NULL)   //AMD_MMIO
	{	
		isMMIO = 1;
		UINT32     GPIOBase = p.AMD_GPIO_BaseAddress;
		UINT8 	   TxEnableBuffer, RxEnableBuffer;
		for(int i = 0; i < g.Group_Size; i++)
		{
			Count_temp = 0;
			if ( g.Group_Count[i] == 0 )
			{
				break;
			}
			Port_Ofset = PCH_PCR_ADDRESS(g.Group_Community[i], g.Group_PADCFG[i]);
			iomux_Port_Ofset = PCH_PCR_ADDRESS(g.Group_Community[i], g.IOMUX_Group_PADCFG[i]);
			for(int j = 0; j < g.Group_Count[i]; j++)
			{	
				Status = GetMmio32( GPIOBase | Port_Ofset , &readvar, isMMIO);
				if( Status != EFI_SUCCESS ) return 1;
				Status = GetMmio8( GPIOBase | iomux_Port_Ofset , &iomux_readvar ,isMMIO);
				if( Status != EFI_SUCCESS ) return 1;
				pin[Count].GPIO_Mode = ( (iomux_readvar >> g.PADSHF.ModeSHF)  & 3 ) ;
				// Jack_C006 +
				TxEnableBuffer = ( (readvar >> g.PADSHF.TxDisableSHF)  & 0x1 );
				RxEnableBuffer = ( (readvar >> g.PADSHF.RxDisableSHF)  & 0x1 );
				if (TxEnableBuffer == 1)
				{
				 	pin[Count].GPIO_RxDisable = 1;
					pin[Count].GPIO_TxDisable = 0;
				}
				else if (RxEnableBuffer == 1)
				{
				 	pin[Count].GPIO_RxDisable = 0;
				 	pin[Count].GPIO_TxDisable = 1;
				}
				else
				{
					pin[Count].GPIO_RxDisable = 0;
					pin[Count].GPIO_TxDisable = 0;
				}
				pin[Count].GPIO_RXSTS = 0 ;
				// Jack_C006 -

				
				pin[Count].GPIO_TXSTS = ( (readvar >> g.PADSHF.TxStatusSHF)  & 0x1  ) ;
				pin[Count].PinNumber = Count_temp;
				pin[Count].PinOffset = Port_Ofset;	
				Port_Ofset += g.NextPADCFG[i];
				iomux_Port_Ofset += g.IOMUX_NextPADCFG[i];
				Count++;
                Count_temp++;				
			}
		}
	}
	if(p.PCH_PCR_BaseAddress != NULL)	//MMIO
	{	
		isMMIO = 1;
		UINT32		GPIOBase = p.PCH_PCR_BaseAddress;
		for(int i = 0; i < g.Group_Size; i++)
		{
			if ( g.Group_Count[i] == 0 )
			{
				break;
			}
			
			Port_Ofset = PCH_PCR_ADDRESS(g.Group_Community[i], g.Group_PADCFG[i]);
			//printf("Port_Ofset = %X\r\n", Port_Ofset);
			for(int j = 0; j < g.Group_Count[i]; j++) 
			{	

				Status = GetMmio32( GPIOBase | Port_Ofset , &readvar, isMMIO);
				if( Status != EFI_SUCCESS ) return 1;
				pin[Count].GPIO_Mode = ( (readvar >> g.PADSHF.ModeSHF)  & 3 ) ;
				pin[Count].GPIO_RxDisable = ( (readvar >> g.PADSHF.RxDisableSHF)  & 0x1 ) ;
				pin[Count].GPIO_TxDisable = ( (readvar >> g.PADSHF.TxDisableSHF)  & 0x1 ) ;
				pin[Count].GPIO_RXSTS = ( (readvar >> g.PADSHF.RxStatusSHF)  & 0x1  ) ;
				pin[Count].GPIO_TXSTS = ( (readvar >> g.PADSHF.TxStatusSHF)  & 0x1  ) ;
				pin[Count].PinNumber = Count;
				pin[Count].PinOffset = Port_Ofset;			
				Port_Ofset += g.NextPADCFG[i];
				Count++; 
			}
		}
	}
	if(p.IO_GPIOBASE != NULL)		//Port IO
	{
		UINT32	GPIOBase = p.IO_GPIOBASE;
		for(int i = 0; i < g.Group_Size; i++)
		{
			if ( g.Group_Count[i] == 0 )
			{
				break;
			}
			
			Port_Ofset = GPIOBase + g.Group_Community[i];
			Status = ReadIO_Port32( Port_Ofset , &readvar);
			if( Status != EFI_SUCCESS ) return 1;
			for(int j = 0; j < g.Group_Count[i]; j++)
			{
				pin[Count + j].GPIO_Mode = ( (readvar >> j)  & 0x1 ) ;
				pin[Count + j].PinOffset = Port_Ofset;
			}
			
			Port_Ofset = GPIOBase + g.Group_PADCFG[i];
			Status = ReadIO_Port32( Port_Ofset , &readvar);
			if( Status != EFI_SUCCESS ) return 1;
			for(int j = 0; j < g.Group_Count[i]; j++)
			{
				if(( (readvar >> j)  & 0x1 ) == 1){		//input
					pin[Count + j].GPIO_TxDisable = 0;
					pin[Count + j].GPIO_RxDisable = 1;
				}
				else{									//output
					pin[Count + j].GPIO_TxDisable = 1;
					pin[Count + j].GPIO_RxDisable = 0;
				}
			}
			
			Port_Ofset = GPIOBase + g.NextPADCFG[i];
			Status = ReadIO_Port32( Port_Ofset , &readvar);
			if( Status != EFI_SUCCESS ) return 1;
			for(int j = 0; j < g.Group_Count[i]; j++)
			{
				if(pin[Count + j].GPIO_TxDisable == 1){
					pin[Count + j].GPIO_TXSTS = (readvar >> j)  & 0x1 ;
				}
				
				if(pin[Count + j].GPIO_RxDisable == 1){
					pin[Count + j].GPIO_RXSTS = (readvar >> j)  & 0x1 ;
				}
			}
			
			for(int j = 0; j < g.Group_Count[i]; j++)
			{
				pin[Count + j].PinNumber = Count + j;
			}
			
			Count += g.Group_Count[i];
		}	// For GroupSize
	}	//	For IO Mapped
	return 0;
	// Jack_C004 -
}

VOID SetPinValue(GPIO_Platform_Table p, GPIO_Group_Attribute g, int currGroup, int selectNumber, int func, int value)
{
	EFI_INPUT_KEY 	*Key;
	EFI_STATUS      Status;
	// Jack_C005_mask +
	/*
	if(p.IO_GPIOBASE != NULL)	//PortIO
	{
		UINT32			readvar, writevar;
		UINT32	GPIOBase = p.IO_GPIOBASE;
		UINT32	Port_Ofset;
		switch(func)
		{
			case 0:	//Mode
			{
				Port_Ofset = GPIOBase + g.Group_Community[currGroup];
				Status = ReadIO_Port32( Port_Ofset , &readvar);
				if( Status != EFI_SUCCESS ) return 1;
				
				writevar = readvar;
				if(value == 1){			//Native
					UINT32 temp = 0x1 << selectNumber;
					//printf("temp = %8X\r\n", temp);
					writevar |= temp;
				}
				else if(value == 0){	//GPIO
					UINT32 temp = 0x1 << selectNumber;
					temp = temp ^ 0xFFFFFFFF;
					//printf("temp = %8X\r\n", temp);
					writevar &= temp;
				}
				Status = WriteIO_Port32(Port_Ofset , &writevar);
				break;
			}
			case 1:	//Input/Output
			{
				Port_Ofset = GPIOBase + g.Group_PADCFG[currGroup];
				Status = ReadIO_Port32( Port_Ofset , &readvar);
				if( Status != EFI_SUCCESS ) return 1;
				
				writevar = readvar;
				if(value == 1){
					UINT32 temp = 0x1 << selectNumber;
					writevar |= temp;
				}
				else if(value == 0){
					UINT32 temp = 0x1 << selectNumber;
					temp = temp ^ 0xFFFFFFFF;
					writevar &= temp;
				}
				Status = WriteIO_Port32(Port_Ofset , &writevar);
				break;
			}
			case 2:		//LEVEL
			{
				Port_Ofset = GPIOBase + g.NextPADCFG[currGroup];
				Status = ReadIO_Port32( Port_Ofset , &readvar);
				if( Status != EFI_SUCCESS ) return 1;
				
				writevar = readvar;
				if(value == 1){
					UINT32 temp = 0x1 << selectNumber;
					writevar |= temp;
				}
				else if(value == 0){
					UINT32 temp = 0x1 << selectNumber;
					temp = temp ^ 0xFFFFFFFF;
					writevar &= temp;
				}
				Status = WriteIO_Port32(Port_Ofset , &writevar);
				break;
			}
			default :
			{
				//printf("Not have this function!\n");
				break;
			}
		}
	}
	else						//MMIO
	{
		UINT32	GPIOBase = p.PCH_PCR_BaseAddress;
		UINT32	Port_Ofset;
		UINT8	readvar, writevar;
		//UINT32	readvar, writevar;
		Port_Ofset = PCH_PCR_ADDRESS(g.Group_Community[currGroup], g.Group_PADCFG[currGroup]);
		Port_Ofset += selectNumber * g.NextPADCFG[currGroup];
		// Jack_C003 +
		int isMMIO = 0;
		if(p.IO_GPIOBASE == NULL)	
		{	
			isMMIO = 1;
		}
		// Jack_C003 -
		
		switch(func)
		{
			case 0:	//Mode
			{
				Port_Ofset += 1; //Mode in 10 bit
				// Jack_C003_mask Status = GetMmio8( GPIOBase | Port_Ofset , &readvar);
				// Jack_C003 +
				Status = GetMmio8( GPIOBase | Port_Ofset , &readvar, isMMIO);
				// Jack_C003 -
				writevar = readvar;
				if(value == 0)		writevar &= 0xF3;
				else if(value == 1){	writevar &= 0xF7;	writevar |= 0x04;}
				else if(value == 2){	writevar &= 0xFB;	writevar |= 0x08;}
				else if(value == 3)	writevar |= 0x0C;
				// Jack_C003_mask Status = SetMmio8( GPIOBase | Port_Ofset , &writevar);
				// Jack_C003 +
				Status = SetMmio8( GPIOBase | Port_Ofset , &writevar, isMMIO);
				// Jack_C003 +
				break;
			}
			case 1:
			{
				Port_Ofset += 1; //TX_Disable in 9 bit
				// Jack_C003_mask Status = GetMmio8( GPIOBase | Port_Ofset , &readvar);
				// Jack_C003 +
				Status = GetMmio8( GPIOBase | Port_Ofset , &readvar, isMMIO);
				// Jack_C003 -
				writevar = readvar;
				if(value == 0)	writevar &= 0xFE;
				else if(value == 1)	writevar |= 0x01;
				// Jack_C003_mask Status = SetMmio8( GPIOBase | Port_Ofset , &writevar);
				// Jack_C003 +
				Status = SetMmio8( GPIOBase | Port_Ofset , &writevar, isMMIO);
				// Jack_C003 +
				break;
			}
			case 2:
			{
				Port_Ofset += 1; //RX_Disable in 8 bit
				// Jack_C003_mask Status = GetMmio8( GPIOBase | Port_Ofset , &readvar);
				// Jack_C003 +
				Status = GetMmio8( GPIOBase | Port_Ofset , &readvar, isMMIO);
				// Jack_C003 -
				writevar = readvar;
				if(value == 0)	writevar &= 0xFD;
				else if(value == 1)	writevar |= 0x02;
				// Jack_C003_mask Status = SetMmio8( GPIOBase | Port_Ofset , &writevar);
				// Jack_C003 +
				Status = SetMmio8( GPIOBase | Port_Ofset , &writevar, isMMIO);
				// Jack_C003 +
				break;
			}
			case 3:		//TX_STS
			{
				//RX->Disable avoid  
				/*Port_Ofset += 1; 
				Status = GetMmio8( GPIOBase | Port_Ofset , &readvar);
				writevar = readvar |= 0x02;
				Status = SetMmio8( GPIOBase | Port_Ofset , &writevar);
				
				Port_Ofset -= 1;
				Status = GetMmio8( GPIOBase | Port_Ofset , &readvar);
				writevar = readvar;
				if(value == 0)	writevar &= 0xFE;
				else if(value == 1)	writevar |= 0x01;
				Status = SetMmio8( GPIOBase | Port_Ofset , &writevar);*/
	//			break;
	//		}
	//	}
	//}
	//*/

	// Jack_C005_mask -
	// Jack_C005 +
	if(p.IO_GPIOBASE != NULL)	//PortIO
	{
		UINT32			readvar, writevar;
		UINT32	GPIOBase = p.IO_GPIOBASE;
		UINT32	Port_Ofset;
		switch(func)
		{
			case 0:	//Mode
			{
				Port_Ofset = GPIOBase + g.Group_Community[currGroup];
				Status = ReadIO_Port32( Port_Ofset , &readvar);
				if( Status != EFI_SUCCESS ) return 1;
				
				writevar = readvar;
				if(value == 1){			//Native
					UINT32 temp = 0x1 << selectNumber;
					//printf("temp = %8X\r\n", temp);
					writevar |= temp;
				}
				else if(value == 0){	//GPIO
					UINT32 temp = 0x1 << selectNumber;
					temp = temp ^ 0xFFFFFFFF;
					//printf("temp = %8X\r\n", temp);
					writevar &= temp;
				}
				Status = WriteIO_Port32(Port_Ofset , &writevar);
				break;
			}
			case 1:	//Input/Output
			{
				Port_Ofset = GPIOBase + g.Group_PADCFG[currGroup];
				Status = ReadIO_Port32( Port_Ofset , &readvar);
				if( Status != EFI_SUCCESS ) return 1;
				
				writevar = readvar;
				if(value == 1){
					UINT32 temp = 0x1 << selectNumber;
					writevar |= temp;
				}
				else if(value == 0){
					UINT32 temp = 0x1 << selectNumber;
					temp = temp ^ 0xFFFFFFFF;
					writevar &= temp;
				}
				Status = WriteIO_Port32(Port_Ofset , &writevar);
				break;
			}
			case 2:		//LEVEL
			{
				Port_Ofset = GPIOBase + g.NextPADCFG[currGroup];
				Status = ReadIO_Port32( Port_Ofset , &readvar);
				if( Status != EFI_SUCCESS ) return 1;
				
				writevar = readvar;
				if(value == 1){
					UINT32 temp = 0x1 << selectNumber;
					writevar |= temp;
				}
				else if(value == 0){
					UINT32 temp = 0x1 << selectNumber;
					temp = temp ^ 0xFFFFFFFF;
					writevar &= temp;
				}
				Status = WriteIO_Port32(Port_Ofset , &writevar);
				break;
			}
			default :
			{
				//printf("Not have this function!\n");
				break;
			}
		}
	}
	if(p.PCH_PCR_BaseAddress != NULL)						//MMIO
	{
		UINT32	GPIOBase = p.PCH_PCR_BaseAddress;
		UINT32	Port_Ofset;
		UINT32			readvar, writevar;
		Port_Ofset = PCH_PCR_ADDRESS(g.Group_Community[currGroup], g.Group_PADCFG[currGroup]);
		Port_Ofset += selectNumber * g.NextPADCFG[currGroup];
		int isMMIO = 0;
		if(p.PCH_PCR_BaseAddress != NULL)	
		{	
			isMMIO = 1;
		}
		switch(func)
		{
			case 0:	//Mode
			{
				Status = GetMmio32( GPIOBase | Port_Ofset , &readvar, isMMIO);
				writevar = readvar;
				//printf("GetMmio32 readvar: %X\n\r",readvar);
				if(value == 0)		writevar &= 0xFFFFF3FF;
				else if(value == 1){	writevar &= 0xFFFFF7FF;	writevar |= 0x00000400;}
				else if(value == 2){	writevar &= 0xFFFFFBFF;	writevar |= 0x00000800;}
				else if(value == 3)	writevar |= 0x00000C00;
				//printf("writevar: %X\n\r",writevar);
				Status = SetMmio32( GPIOBase | Port_Ofset , &writevar, isMMIO);
				break; 
			}
			case 1:
			{	
				Status = GetMmio32( GPIOBase | Port_Ofset , &readvar, isMMIO);
				writevar = readvar;
				//printf("GetMmio32 readvar: %X\n\r",readvar);
				if(value == 0)	writevar &= 0xFFFFFEFF;
				else if(value == 1)	writevar |= 0x00000100;
				//printf("writevar: %X\n\r",writevar);
				Status = SetMmio32( GPIOBase | Port_Ofset , &writevar, isMMIO);
				break;
			}
			case 2:
			{	
				Status = GetMmio32( GPIOBase | Port_Ofset , &readvar, isMMIO);
				writevar = readvar;
				//printf("GetMmio32 readvar: %X\n\r",readvar);
				if(value == 0)	writevar &= 0xFFFFFDFF;
				else if(value == 1)	writevar |= 0x00000200;
				//printf("writevar: %X\n\r",writevar);
				Status = SetMmio32( GPIOBase | Port_Ofset , &writevar, isMMIO);
				break;
			}
			case 3:		//TX_STS
			{
				//RX->Disable avoid  
				/*Port_Ofset += 1; 
				Status = GetMmio8( GPIOBase | Port_Ofset , &readvar);
				writevar = readvar |= 0x02;
				Status = SetMmio8( GPIOBase | Port_Ofset , &writevar);
				
				Port_Ofset -= 1;
				Status = GetMmio8( GPIOBase | Port_Ofset , &readvar);
				writevar = readvar;
				if(value == 0)	writevar &= 0xFE;
				else if(value == 1)	writevar |= 0x01;
				Status = SetMmio8( GPIOBase | Port_Ofset , &writevar);*/
				break;
			}
		}
	}
	if(p.AMD_GPIO_BaseAddress != NULL)						//AMD_MMIO
	{
		UINT32	GPIOBase = p.AMD_GPIO_BaseAddress;
		UINT32	Port_Ofset, iomux_Port_Ofset;
		UINT8			readvar8, writevar8;
		UINT32			readvar, writevar;
		int 	isMMIO;
		Port_Ofset = PCH_PCR_ADDRESS(g.Group_Community[currGroup], g.Group_PADCFG[currGroup]);
		Port_Ofset += selectNumber * g.NextPADCFG[currGroup];
		iomux_Port_Ofset = PCH_PCR_ADDRESS(g.Group_Community[currGroup], g.IOMUX_Group_PADCFG[currGroup]);
		iomux_Port_Ofset += selectNumber * g.IOMUX_NextPADCFG[currGroup];
		if(p.AMD_GPIO_BaseAddress != NULL)
		{
			isMMIO = 1;
		}
		switch(func)
		{
			case 0:	//Mode in 0 bit
			{	
				Status = GetMmio8( GPIOBase | iomux_Port_Ofset , &readvar8, isMMIO);
				writevar8 = readvar8;
				//printf("AMD_Mode_readvar8: %X\n\r",readvar8);
				if(value == 0)		writevar8 &= 0xFC;
				else if(value == 1){	writevar8 &= 0xFD;	writevar8 |= 0x01;}
				else if(value == 2){	writevar8 &= 0xFE;	writevar8 |= 0x02;}
				else if(value == 3)	writevar8 |= 0x03;
				//printf("AMD_Mode_writevar8: %X\n\r",writevar8);
				Status = SetMmio8( GPIOBase | iomux_Port_Ofset , &writevar8, isMMIO);
				break;
			}
			case 1:
			{
				Status = GetMmio32( GPIOBase | Port_Ofset , &readvar, isMMIO);
				writevar = readvar;
				//printf("AMD_OutputEnable_readvar: %X\n\r",readvar);
				if(value == 0)	writevar &= 0xFF7FFFFF;
				else if(value == 1)	writevar |= 0x00800000;
				//printf("AMD_OutputEnable_writevar: %X\n\r",writevar);
				Status = SetMmio32( GPIOBase | Port_Ofset , &writevar, isMMIO);
				break;
			}
			case 2:		//OutputValue
			{  

				Status = GetMmio32( GPIOBase | Port_Ofset , &readvar, isMMIO);
				writevar = readvar;
				//printf("AMD_OutputValue_readvar: %X\n\r",readvar);
				if(value == 0) writevar &= 0xFFBFFFFF;
				else if(value == 1) writevar |= 0x00400000;
				//printf("AMD_OutputValue_writevar: %X\n\r",writevar);
				Status = SetMmio32( GPIOBase | Port_Ofset , &writevar, isMMIO);
				break;
			}
		}
	}
	// Jack_C005 -

}

VOID DisplayPinInformation(GPIO_PAD_Information pin, PAD_Description pinInfo)
{
	UINTN	infoCols = 45;
	UINTN	i;
	CHAR8	Wrap[22];

	GUI_ShowCursor(FALSE);	//Disable Cursor FALSE or TRUE
	GUI_SetColor(0x0F);
	GUI_SetPosition(infoCols, 3);
	printf("GPIO Information              \r\n");
	
	GUI_SetPosition(infoCols, 5);
	printf("Number    :                   \r\n");
	GUI_SetPosition(infoCols, 6);
	printf("Offset    :                   \r\n");
	GUI_SetColor(0x07);
	GUI_SetPosition(infoCols + 12, 5);
	printf("%03d\r\n", pin.PinNumber);
	GUI_SetPosition(infoCols + 12, 6);
	printf("%X\r\n", pin.PinOffset);
	
	GUI_SetColor(0x0F);
	for(i = 0; i < MAX_DISPLAY_LINE; i++)
	{
		if(pinInfo.GPIO_Display[i] != NULL){
			GUI_SetPosition(infoCols, 7 + i);
			printf("%-10s:                      \r\n", pinInfo.GPIO_Display[i]);
		}
		else{
			GUI_SetPosition(infoCols, 7 + i);
			printf("                                 \r\n");
		}
	}
	
	GUI_SetColor(0x07);
	for(i = 0; i < MAX_DISPLAY_LINE; i++)
	{
		if(pinInfo.GPIO_Value[i] != NULL){
			strncpy(Wrap, pinInfo.GPIO_Value[i], 20);
			Wrap[21] = '\0';
			GUI_SetPosition(infoCols + 12, 7 + i);
			printf("%s\n", Wrap);
		}
	}
}

//---------------------------------------------MMIO---------------------------------------------
int SeletDialog(GPIO_Platform_Table p, GPIO_Group_Attribute g, int currGroup, int selectNumber, int y, int x, int func)
{
	EFI_INPUT_KEY 	*Key;
	EFI_STATUS      Status;
	UINT32			readvar, writevar;
	//[Allen_dbg]if(y > 19)	y = 19;		//Dialog Shift
	UINT32	GPIOBase = p.PCH_PCR_BaseAddress;
	UINT32	Port_Ofset;
	// Jack_C003 +
	int isMMIO = 0;
	if(p.IO_GPIOBASE == NULL)	
	{	
		isMMIO = 1;
	}
	// Jack_C003 -


	
    if(y > 19)	y = 19;		//Dialog Shift [Allen_dbg]
    
	Port_Ofset = PCH_PCR_ADDRESS(g.Group_Community[currGroup], g.Group_PADCFG[currGroup]);
	Port_Ofset += selectNumber * g.NextPADCFG[currGroup];
	// Jack_C003_mask Status = GetMmio32( GPIOBase | Port_Ofset , &readvar);
	// Jack_C003 +
	Status = GetMmio32( GPIOBase | Port_Ofset , &readvar, isMMIO);
	// Jack_C003 -
	writevar = readvar;
	switch(func)
	{
		case 1:	//Mode
		{
			int	 MenuNum = 1;
			while(1)
			{
				GUI_SetColor(0x2E);
				GUI_SetPosition(x * 3, y);
				printf(" Func Menu \r\n");
				GUI_SetPosition(x * 3, y + 1);
				printf("   GPIO    \r\n");
				GUI_SetPosition(x * 3, y + 2);
				printf("   Func 1  \r\n");
				GUI_SetPosition(x * 3, y + 3);
				printf("   Func 2  \r\n");
				GUI_SetPosition(x * 3, y + 4);
				printf("   Func 3  \r\n");
				GUI_SetColor(0xE2);
				GUI_SetPosition(x * 3, y + MenuNum);
				if(MenuNum == 1)
					printf("   GPIO    \r\n");
				else
					printf("   Func %d  \r\n", MenuNum - 1);
				
				GUI_WaitKey(Key);
				//printf("%d\r\n", Key->ScanCode);
				if(Key->ScanCode == 23){	//ESC
					//Print(L"Leave Loop!.\r\n");
					return 1;
				}
				if(Key->UnicodeChar == 13){	//Enter
					break;
				}
				if(Key->ScanCode == 1){		//↑
					if(MenuNum > 1)	MenuNum -= 1;
					else	MenuNum = 1;
				}
				if(Key->ScanCode == 2){		//↓
					if(MenuNum < 4)	MenuNum += 1;
					else	MenuNum = 4;
				}		
			}
			
			if(MenuNum == 1)		writevar &= 0xFFFFF3FF;
			else if(MenuNum == 2){	writevar &= 0xFFFFF7FF;	writevar |= 0x00000400;}
			else if(MenuNum == 3){	writevar &= 0xFFFFFBFF;	writevar |= 0x00000800;}
			else if(MenuNum == 4)	writevar |= 0x00000C00;
			// Jack_C003_mask Status = SetMmio32( GPIOBase | Port_Ofset , &writevar);
			// Jack_C003 +
			Status = SetMmio32( GPIOBase | Port_Ofset , &writevar, isMMIO);
			// Jack_C003 
			break;
		}
		case 2:	//TX_Disable
		{
			int MenuNum = 1;
			while(1)
			{
				GUI_SetColor(0x2E);
				GUI_SetPosition(x * 3, y);
				printf(" Disable Menu \r\n");
				GUI_SetPosition(x * 3, y + 1);
				printf("    Enable    \r\n");
				GUI_SetPosition(x * 3, y + 2);
				printf("    Disable   \r\n");

				GUI_SetColor(0xE2);
				GUI_SetPosition(x * 3, y + MenuNum);
				if(MenuNum == 1)
					printf("    Enable    \r\n");
				else
					printf("    Disable   \r\n");
				
				GUI_WaitKey(Key);
				//printf("%d\r\n", Key->ScanCode);
				if(Key->ScanCode == 23){	//ESC
					//Print(L"Leave Loop!.\r\n");
					return 1;
				}
				if(Key->UnicodeChar == 13){	//Enter
					break;
				}
				if(Key->ScanCode == 1){		//↑
					if(MenuNum == 2)	MenuNum -= 1;
					else	MenuNum = 1;
				}
				if(Key->ScanCode == 2){		//↓
					if(MenuNum == 1)	MenuNum += 1;
					else	MenuNum = 2;
				}		
			}
			if(MenuNum == 1)	writevar &= 0xFFFFFEFF;
			else if(MenuNum == 2)	writevar |= 0x00000100;
			// Jack_C003_mask Status = SetMmio32( GPIOBase | Port_Ofset , &writevar);
			// Jack_C003 +
			Status = SetMmio32( GPIOBase | Port_Ofset , &writevar, isMMIO);
			// Jack_C003 
			break;
		}
		case 3:	//RX_Disable
		{
			int MenuNum = 1;
			while(1)
			{
				GUI_SetColor(0x2E);
				GUI_SetPosition(x * 3, y);
				printf(" Disable Menu \r\n");
				GUI_SetPosition(x * 3, y + 1);
				printf("    Enable    \r\n");
				GUI_SetPosition(x * 3, y + 2);
				printf("    Disable   \r\n");

				GUI_SetColor(0xE2);
				GUI_SetPosition(x * 3, y + MenuNum);
				if(MenuNum == 1)
					printf("    Enable    \r\n");
				else
					printf("    Disable   \r\n");
				
				GUI_WaitKey(Key);
				//printf("%d\r\n", Key->ScanCode);
				if(Key->ScanCode == 23){	//ESC
					//Print(L"Leave Loop!.\r\n");
					return 1;
				}
				if(Key->UnicodeChar == 13){	//Enter
					break;
				}
				if(Key->ScanCode == 1){		//↑
					if(MenuNum == 2)	MenuNum -= 1;
					else	MenuNum = 1;
				}
				if(Key->ScanCode == 2){		//↓
					if(MenuNum == 1)	MenuNum += 1;
					else	MenuNum = 2;
				}		
			}
			if(MenuNum == 1)	writevar &= 0xFFFFFDFF;
			else if(MenuNum == 2)	writevar |= 0x00000200;
			// Jack_C003_mask Status = SetMmio32( GPIOBase | Port_Ofset , &writevar);
			// Jack_C003 +
			Status = SetMmio32( GPIOBase | Port_Ofset , &writevar, isMMIO);
			// Jack_C003 
			break;
		}
		case 4:	//TX_STS
		{
			int MenuNum = 1;
			while(1)
			{
				GUI_SetColor(0x2E);
				GUI_SetPosition(x * 3, y);
				printf(" PULL H/L \r\n");
				GUI_SetPosition(x * 3, y + 1);
				printf("   HIGH   \r\n");
				GUI_SetPosition(x * 3, y + 2);
				printf("   LOW    \r\n");

				GUI_SetColor(0xE2);
				GUI_SetPosition(x * 3, y + MenuNum);
				if(MenuNum == 1)
					printf("   HIGH   \r\n");
				else
					printf("   LOW    \r\n");
				
				GUI_WaitKey(Key);
				//printf("%d\r\n", Key->ScanCode);
				if(Key->ScanCode == 23){	//ESC
					//Print(L"Leave Loop!.\r\n");
					return 1;
				}
				if(Key->UnicodeChar == 13){	//Enter
					break;
				}
				if(Key->ScanCode == 1){		//↑
					if(MenuNum == 2)	MenuNum -= 1;
					else	MenuNum = 1;
				}
				if(Key->ScanCode == 2){		//↓
					if(MenuNum == 1)	MenuNum += 1;
					else	MenuNum = 2;
				}		
			}
			if(MenuNum == 1)	writevar |= 0x00000001;
			else if(MenuNum == 2)	writevar &= 0xFFFFFFFE;
			// Jack_C003_mask Status = SetMmio32( GPIOBase | Port_Ofset , &writevar);
			// Jack_C003 +
			Status = SetMmio32( GPIOBase | Port_Ofset , &writevar, isMMIO);
			// Jack_C003 
			break;
		}
	}
	return 0;
}

VOID LightBarSelect(int cols, int rows, int temp_cols, int temp_rows, int selectNumber, int temp_selectNumber, int CommStart)
{
	GUI_ShowCursor(TRUE);	//Disable Cursor FALSE or TRUE
	if(cols >= 6) cols += 1;
	if(temp_cols >= 6) temp_cols += 1;
	//Clean LightBar
	GUI_SetPosition(3 * temp_cols, 3 + temp_rows);
	GUI_SetColor(0x07);
	if((temp_cols % 7) == 0)
		printf("%03d\r\n",temp_selectNumber);
	else if((temp_cols % 7) == 6)
		printf("   \r\n");
	else
		printf("[ ]\r\n");
	
	//Set LightBar
	GUI_SetPosition(3 * cols, 3 + rows);
	GUI_SetColor(0x1F);
	if((cols % 7) == 0)
		printf("%03d\r\n",selectNumber);
	else if((cols % 7) == 6)
		printf("   \r\n");
	else
		printf("[ ]\r\n");
}

VOID InitDisplay(int PinNumber, int CommCurr, char **GroupName, char* PlatformName)
{
	int temp_PinNumber, temp_cols = 0, temp_Count = 0;
	//char* GroupName[] = {"GPP_A", "GPP_B", "GPP_C", "GPP_D", "GPP_E", "GPP_F", "GPP_G", "GPP_H", "GPP_I", "pin"};
	GUI_ShowCursor(FALSE);	//Disable Cursor FALSE or TRUE
	GUI_ScreenClean();
	GUI_SetColor(0x0A);
	//printf("                                                                                \r\n");space x 80
	printf("                   GPIO Tool Ver: %s - %s  <by %s>                  \r\n", VERSION, DATE, DEVELOPER);
	GUI_SetColor(0x0E);
	GUI_SetPosition(47, 1);
	printf("<F1 for Help>\r\n");
	
	GUI_SetColor(0x0F);
	GUI_SetPosition(0, 1);
	printf("%s - %s     \r\n", PlatformName, GroupName[CommCurr]);

	GUI_SetColor(0x03);
	printf("PAD[Mode][TxDIS][RxDIS][TxSTS][RxSTS]\r\n");
	GUI_SetColor(0x07);
	temp_PinNumber = PinNumber;
	while(temp_PinNumber > 0)
	{
		if(temp_PinNumber > 40)	temp_PinNumber = 40;
		
		if(temp_PinNumber >= 20){
			for(int i = 0; i < 20; i++){
				GUI_SetPosition(temp_cols, i + 3);
				printf("%03d[ ][ ][ ][ ][ ]\r\n",i + temp_Count);
			}
		}
		else{
			for(int i = 0; i < temp_PinNumber; i++){
				GUI_SetPosition(temp_cols, i + 3);
				printf("%03d[ ][ ][ ][ ][ ]\r\n",i + temp_Count);
			}
		}
		temp_cols += 21;
		temp_Count += 20;
		temp_PinNumber -= 20;
	}
}

VOID DisplayPinValue(GPIO_PAD_Information *pin, int CurrGroupStart, int GroupNumber)
{
	int	temp_GroupNumber, temp_cols, temp_Count;
	
	//GPIO/Native
	GUI_ShowCursor(FALSE);	//Disable Cursor FALSE or TRUE
	temp_GroupNumber = GroupNumber;
	temp_cols = 4;
	temp_Count = CurrGroupStart;
	GUI_SetColor(0x0E);
	while(temp_GroupNumber > 0)
	{
		if(temp_GroupNumber > 40)	temp_GroupNumber = 40;
		
		if(temp_GroupNumber >= 20){
			for(int i = 0; i < 20; i++){
				GUI_SetPosition(temp_cols, i + 3);
				printf("%d\r\n",pin[i + temp_Count].GPIO_Mode);
			}
		}
		else{
			for(int i = 0; i < temp_GroupNumber; i++){
				GUI_SetPosition(temp_cols, i + 3);
				printf("%d\r\n",pin[i + temp_Count].GPIO_Mode);
			}
		}
		temp_Count +=20;
		temp_cols += 21;
		temp_GroupNumber -=20;
	}
	
	//TX_Disable
	temp_GroupNumber = GroupNumber;
	temp_cols = 7;
	temp_Count = CurrGroupStart;
	while(temp_GroupNumber > 0)
	{
		if(temp_GroupNumber > 40)	temp_GroupNumber = 40;
		
		if(temp_GroupNumber >= 20){
			for(int i = 0; i < 20; i++){
				GUI_SetPosition(temp_cols, i + 3);
				if(pin[i + temp_Count].GPIO_TxDisable == 0){
					GUI_SetColor(0x0B);
					printf("E\r\n");
				}
				else{
					GUI_SetColor(0x07);
					printf("D\r\n");
				}
					//printf("%d\r\n",IO_Info[i + temp_Count].utility_X299.GPIO_In);
			}
		}
		else{
			for(int i = 0; i < temp_GroupNumber; i++){
				GUI_SetPosition(temp_cols, i + 3);
				if(pin[i + temp_Count].GPIO_TxDisable == 0){
					GUI_SetColor(0x0B);
					printf("E\r\n");
				}
				else{
					GUI_SetColor(0x07);
					printf("D\r\n");
				}
				//printf("%d\r\n",IO_Info[i + temp_Count].utility_X299.GPIO_In);
			}
		}
		temp_Count +=20;
		temp_cols += 21;
		temp_GroupNumber -=20;
	}
	
	//RX_Disable
	temp_GroupNumber = GroupNumber;
	temp_cols = 10;
	temp_Count = CurrGroupStart;
	while(temp_GroupNumber > 0)
	{
		if(temp_GroupNumber > 40)	temp_GroupNumber = 40;
		
		if(temp_GroupNumber >= 20){
			for(int i = 0; i < 20; i++){
				GUI_SetPosition(temp_cols, i + 3);
				if(pin[i + temp_Count].GPIO_RxDisable == 0){
					GUI_SetColor(0x0B);
					printf("E\r\n");
				}
				else{
					GUI_SetColor(0x07);
					printf("D\r\n");
				}
					//printf("%d\r\n",IO_Info[i + temp_Count].utility_X299.GPIO_In);
			}
		}
		else{
			for(int i = 0; i < temp_GroupNumber; i++){
				GUI_SetPosition(temp_cols, i + 3);
				if(pin[i + temp_Count].GPIO_RxDisable == 0){
					GUI_SetColor(0x0B);
					printf("E\r\n");
				}
				else{
					GUI_SetColor(0x07);
					printf("D\r\n");
				}
				//printf("%d\r\n",IO_Info[i + temp_Count].utility_X299.GPIO_In);
			}
		}
		temp_Count +=20;
		temp_cols += 21;
		temp_GroupNumber -=20;
	}
	
	//Tx_STS
	temp_GroupNumber = GroupNumber;
	temp_cols = 13;
	temp_Count = CurrGroupStart;
	while(temp_GroupNumber > 0)
	{
		if(temp_GroupNumber > 40)	temp_GroupNumber = 40;
		
		if(temp_GroupNumber >= 20){
			for(int i = 0; i < 20; i++){
				GUI_SetPosition(temp_cols, i + 3);
				if(pin[i + temp_Count].GPIO_TXSTS == 0){
					GUI_SetColor(0x0A);
					printf("L\r\n");
				}
				else{
					GUI_SetColor(0x04);
					printf("H\r\n");
				}
					//printf("%d\r\n",IO_Info[i + temp_Count].utility_X299.GPIO_In);
			}
		}
		else{
			for(int i = 0; i < temp_GroupNumber; i++){
				GUI_SetPosition(temp_cols, i + 3);
				if(pin[i + temp_Count].GPIO_TXSTS == 0){
					GUI_SetColor(0x0A);
					printf("L\r\n");
				}
				else{
					GUI_SetColor(0x04);
					printf("H\r\n");
				}
				//printf("%d\r\n",IO_Info[i + temp_Count].utility_X299.GPIO_In);
			}
		}
		temp_Count +=20;
		temp_cols += 21;
		temp_GroupNumber -=20;
	}
	
	//Rx_STS
	temp_GroupNumber = GroupNumber;
	temp_cols = 16;
	temp_Count = CurrGroupStart;
	while(temp_GroupNumber > 0)
	{
		if(temp_GroupNumber > 40)	temp_GroupNumber = 40;
		
		if(temp_GroupNumber >= 20){
			for(int i = 0; i < 20; i++){
				GUI_SetPosition(temp_cols, i + 3);
				if(pin[i + temp_Count].GPIO_RXSTS == 0){
					GUI_SetColor(0x0A);
					printf("L\r\n");
				}
				else{
					GUI_SetColor(0x04);
					printf("H\r\n");
				}
					//printf("%d\r\n",IO_Info[i + temp_Count].utility_X299.GPIO_In);
			}
		}
		else{
			for(int i = 0; i < temp_GroupNumber; i++){
				GUI_SetPosition(temp_cols, i + 3);
				if(pin[i + temp_Count].GPIO_RXSTS == 0){
					GUI_SetColor(0x0A);
					printf("L\r\n");
				}
				else{
					GUI_SetColor(0x04);
					printf("H\r\n");
				}
				//printf("%d\r\n",IO_Info[i + temp_Count].utility_X299.GPIO_In);
			}
		}
		temp_Count +=20;
		temp_cols += 21;
		temp_GroupNumber -=20;
	}
}

//---------------------------------------------Port IO---------------------------------------------
VOID InitDisplay_S(int PinNumber, int CommCurr, char **GroupName, char* PlatformName)
{
	int temp_PinNumber, temp_cols = 0, temp_Count = 0;
	//char* GroupName[] = {"GPP_A", "GPP_B", "GPP_C", "GPP_D", "GPP_E", "GPP_F", "GPP_G", "GPP_H", "GPP_I", "pin"};
	GUI_ShowCursor(FALSE);	//Disable Cursor FALSE or TRUE
	GUI_ScreenClean();
	GUI_SetColor(0x0A);
	//printf("                                                                                \r\n");space x 80
	printf("                    GPIO Tool %s - %s  <by %s>                    \r\n", VERSION, DATE, DEVELOPER);
	GUI_SetColor(0x0E);
	GUI_SetPosition(47, 1);
	printf("<F1 for Help>\r\n");
	
	GUI_SetColor(0x0F);
	GUI_SetPosition(0, 1);
	printf("%s - %s     \r\n", PlatformName, GroupName[CommCurr]);

	GUI_SetColor(0x03);
	printf("PAD[GPIO/Native][IN/OUT][LEVEL]\r\n");
	GUI_SetColor(0x07);
	temp_PinNumber = PinNumber;
	while(temp_PinNumber > 0)
	{
		if(temp_PinNumber > 40)	temp_PinNumber = 40;
		
		if(temp_PinNumber >= 20){
			for(int i = 0; i < 20; i++){
				GUI_SetPosition(temp_cols, i + 3);
				printf("%03d[ ][ ][ ]\r\n",i + temp_Count);
			}
		}
		else{
			for(int i = 0; i < temp_PinNumber; i++){
				GUI_SetPosition(temp_cols, i + 3);
				printf("%03d[ ][ ][ ]\r\n",i + temp_Count);
			}
		}
		temp_cols += 21;
		temp_Count += 20;
		temp_PinNumber -= 20;
	}
}

VOID LightBarSelect_S(int cols, int rows, int temp_cols, int temp_rows, int selectNumber, int temp_selectNumber, int CommStart)
{
	//Clean LightBar
	GUI_ShowCursor(FALSE);	//Disable Cursor FALSE or TRUE
	if(temp_cols > 2)
		temp_cols += 4;
	GUI_SetPosition(3 + 3 * temp_cols, 3 + temp_rows);
	GUI_SetColor(0x07);
	printf("[ ]\r\n");
	
	//Set LightBar
	if(cols > 2)
		cols += 4;
	GUI_SetPosition(3 + 3 * cols, 3 + rows);
	GUI_SetColor(0x1F);
	printf("[ ]\r\n");
}

VOID DisplayPinValue_S(GPIO_PAD_Information *pin, int CurrGroupStart, int GroupNumber)
{
	int	temp_GroupNumber, temp_cols, temp_Count;
	
	//GPIO/Native
	GUI_ShowCursor(FALSE);	//Disable Cursor FALSE or TRUE
	temp_GroupNumber = GroupNumber;
	temp_cols = 4;
	temp_Count = CurrGroupStart;
	GUI_SetColor(0x0E);
	while(temp_GroupNumber > 0)
	{
		if(temp_GroupNumber > 40)	temp_GroupNumber = 40;
		
		if(temp_GroupNumber >= 20){
			for(int i = 0; i < 20; i++){
				GUI_SetPosition(temp_cols, i + 3);
				if(pin[i + temp_Count].GPIO_Mode == 0)
					printf("N\r\n");
				else
					printf("G\r\n");
			}
		}
		else{
			for(int i = 0; i < temp_GroupNumber; i++){
				GUI_SetPosition(temp_cols, i + 3);
				if(pin[i + temp_Count].GPIO_Mode == 0)
					printf("N\r\n");
				else
					printf("G\r\n");
			}
		}
		temp_Count +=20;
		temp_cols += 21;
		temp_GroupNumber -=20;
	}
	
	//IN/OUT
	temp_GroupNumber = GroupNumber;
	temp_cols = 7;
	temp_Count = CurrGroupStart;
	GUI_SetColor(0x0F);
	while(temp_GroupNumber > 0)
	{
		if(temp_GroupNumber > 40)	temp_GroupNumber = 40;
		
		if(temp_GroupNumber >= 20){
			for(int i = 0; i < 20; i++){
				GUI_SetPosition(temp_cols, i + 3);
				
				if(pin[i + temp_Count].GPIO_TxDisable == 1){
					printf("O\r\n");
				}
				else if(pin[i + temp_Count].GPIO_RxDisable == 1){
					printf("I\r\n");
				}
					//printf("%d\r\n",IO_Info[i + temp_Count].utility_X299.GPIO_In);
			}
		}
		else{
			for(int i = 0; i < temp_GroupNumber; i++){
				GUI_SetPosition(temp_cols, i + 3);
				if(pin[i + temp_Count].GPIO_TxDisable == 1){
					printf("O\r\n");
				}
				else if(pin[i + temp_Count].GPIO_RxDisable == 1){
					printf("I\r\n");
				}
				//printf("%d\r\n",IO_Info[i + temp_Count].utility_X299.GPIO_In);
			}
		}
		temp_Count +=20;
		temp_cols += 21;
		temp_GroupNumber -=20;
	}
	
	//LEVEL
	temp_GroupNumber = GroupNumber;
	temp_cols = 10;
	temp_Count = CurrGroupStart;
	while(temp_GroupNumber > 0)
	{
		if(temp_GroupNumber > 40)	temp_GroupNumber = 40;
		
		if(temp_GroupNumber >= 20){
			for(int i = 0; i < 20; i++){
				GUI_SetPosition(temp_cols, i + 3);
				if(pin[i + temp_Count].GPIO_TxDisable == 1){
					if(pin[i + temp_Count].GPIO_TXSTS == 0){
						GUI_SetColor(0x0A);
						printf("L\r\n");
					}
					else{
						GUI_SetColor(0x04);
						printf("H\r\n");
					}
				}
				else if(pin[i + temp_Count].GPIO_RxDisable == 1){
					if(pin[i + temp_Count].GPIO_RXSTS == 0){
						GUI_SetColor(0x0A);
						printf("L\r\n");
					}
					else{
						GUI_SetColor(0x04);
						printf("H\r\n");
					}
				}
					//printf("%d\r\n",IO_Info[i + temp_Count].utility_X299.GPIO_In);
			}
		}
		else{
			for(int i = 0; i < temp_GroupNumber; i++){
				GUI_SetPosition(temp_cols, i + 3);
				if(pin[i + temp_Count].GPIO_TxDisable == 1){
					if(pin[i + temp_Count].GPIO_TXSTS == 0){
						GUI_SetColor(0x0A);
						printf("L\r\n");
					}
					else{
						GUI_SetColor(0x04);
						printf("H\r\n");
					}
				}
				else if(pin[i + temp_Count].GPIO_RxDisable == 1){
					if(pin[i + temp_Count].GPIO_RXSTS == 0){
						GUI_SetColor(0x0A);
						printf("L\r\n");
					}
					else{
						GUI_SetColor(0x04);
						printf("H\r\n");
					}
				}
				//printf("%d\r\n",IO_Info[i + temp_Count].utility_X299.GPIO_In);
			}
		}
		temp_Count +=20;
		temp_cols += 21;
		temp_GroupNumber -=20;
	}
}

int SeletDialog_S(GPIO_Platform_Table p, GPIO_Group_Attribute g, int currGroup, int selectNumber, int y, int x, int func)
{
	EFI_INPUT_KEY 	*Key;
	EFI_STATUS      Status;
	UINT32			readvar, writevar;
	//[Allen_dbg] if(y > 19)	y = 19;		//Dialog Shift
	UINT32	GPIOBase = p.IO_GPIOBASE;
	UINT32	Port_Ofset;

    if(y > 19)	y = 19;		//Dialog Shift [Allen_dbg]
    
	switch(func)
	{
		case 1:	//Mode
		{
			int	 MenuNum = 1;
			while(1)
			{
				GUI_SetColor(0x2E);
				GUI_SetPosition(x * 3, y);
				printf(" Mode Menu \r\n");
				GUI_SetPosition(x * 3, y + 1);
				printf("   GPIO    \r\n");
				GUI_SetPosition(x * 3, y + 2);
				printf("   Native  \r\n");

				GUI_SetColor(0xE2);
				GUI_SetPosition(x * 3, y + MenuNum);
				if(MenuNum == 1)
					printf("   GPIO    \r\n");
				else
					printf("   Native  \r\n");

				GUI_WaitKey(Key);
				//printf("%d\r\n", Key->ScanCode);
				if(Key->ScanCode == 23){	//ESC
					//Print(L"Leave Loop!.\r\n");
					return 1;
				}
				if(Key->UnicodeChar == 13){	//Enter
					break;
				}
				if(Key->ScanCode == 1){		//↑
					if(MenuNum == 2)	MenuNum -= 1;
					else	MenuNum = 1;
				}
				if(Key->ScanCode == 2){		//↓
					if(MenuNum == 1)	MenuNum += 1;
					else	MenuNum = 2;
				}
			}
			Port_Ofset = GPIOBase + g.Group_Community[currGroup];
			Status = ReadIO_Port32( Port_Ofset , &readvar);
			if( Status != EFI_SUCCESS ) return 1;
			
			writevar = readvar;
			if(MenuNum == 1){
				UINT32 temp = 0x1 << selectNumber;
				//printf("temp = %8X\r\r\n", temp);
				writevar |= temp;
			}
			else if(MenuNum == 2){
				UINT32 temp = 0x1 << selectNumber;
				temp = temp ^ 0xFFFFFFFF;
				//printf("temp = %8X\r\r\n", temp);
				writevar &= temp;
			}
			Status = WriteIO_Port32(Port_Ofset , &writevar);
			break;
		}
		case 2:	//IN/OUT
		{
			int MenuNum = 1;
			while(1)
			{
				GUI_SetColor(0x2E);
				GUI_SetPosition(x * 3, y);
				printf("  I/O Menu \r\n");
				GUI_SetPosition(x * 3, y + 1);
				printf("   Input   \r\n");
				GUI_SetPosition(x * 3, y + 2);
				printf("   Output  \r\n");

				GUI_SetColor(0xE2);
				GUI_SetPosition(x * 3, y + MenuNum);
				if(MenuNum == 1)
					printf("   Input   \r\n");
				else
					printf("   Output  \r\n");
				
				GUI_WaitKey(Key);
				//printf("%d\r\n", Key->ScanCode);
				if(Key->ScanCode == 23){	//ESC
					//Print(L"Leave Loop!.\r\n");
					return 1;
				}
				if(Key->UnicodeChar == 13){	//Enter
					break;
				}
				if(Key->ScanCode == 1){		//↑
					if(MenuNum == 2)	MenuNum -= 1;
					else	MenuNum = 1;
				}
				if(Key->ScanCode == 2){		//↓
					if(MenuNum == 1)	MenuNum += 1;
					else	MenuNum = 2;
				}		
			}
			Port_Ofset = GPIOBase + g.Group_PADCFG[currGroup];
			Status = ReadIO_Port32( Port_Ofset , &readvar);
			if( Status != EFI_SUCCESS ) return 1;
			
			writevar = readvar;
			if(MenuNum == 1){
				UINT32 temp = 0x1 << selectNumber;
				writevar |= temp;
			}
			else if(MenuNum == 2){
				UINT32 temp = 0x1 << selectNumber;
				temp = temp ^ 0xFFFFFFFF;
				writevar &= temp;
			}
			Status = WriteIO_Port32(Port_Ofset , &writevar);
			break;
		}
		case 3:	//LEVEL
		{
			int MenuNum = 1;
			while(1)
			{
				GUI_SetColor(0x2E);
				GUI_SetPosition(x * 3, y);
				printf(" PULL H/L \r\n");
				GUI_SetPosition(x * 3, y + 1);
				printf("   HIGH   \r\n");
				GUI_SetPosition(x * 3, y + 2);
				printf("   LOW    \r\n");

				GUI_SetColor(0xE2);
				GUI_SetPosition(x * 3, y + MenuNum);
				if(MenuNum == 1)
					printf("   HIGH   \r\n");
				else
					printf("   LOW    \r\n");
				
				GUI_WaitKey(Key);
				//printf("%d\r\n", Key->ScanCode);
				if(Key->ScanCode == 23){	//ESC
					//Print(L"Leave Loop!.\r\n");
					return 1;
				}
				if(Key->UnicodeChar == 13){	//Enter
					break;
				}
				if(Key->ScanCode == 1){		//↑
					if(MenuNum == 2)	MenuNum -= 1;
					else	MenuNum = 1;
				}
				if(Key->ScanCode == 2){		//↓
					if(MenuNum == 1)	MenuNum += 1;
					else	MenuNum = 2;
				}		
			}
			Port_Ofset = GPIOBase + g.NextPADCFG[currGroup];
			Status = ReadIO_Port32( Port_Ofset , &readvar);
			if( Status != EFI_SUCCESS ) return 1;
			
			writevar = readvar;
			if(MenuNum == 1){
				UINT32 temp = 0x1 << selectNumber;
				writevar |= temp;
			}
			else if(MenuNum == 2){
				UINT32 temp = 0x1 << selectNumber;
				temp = temp ^ 0xFFFFFFFF;
				writevar &= temp;
			}
			Status = WriteIO_Port32(Port_Ofset , &writevar);
			break;
		}
	}
	return 0;
}

// Jack_C004 +
//---------------------------------------------AMD_MMIO---------------------------------------------
int SeletDialog_AMD(GPIO_Platform_Table p, GPIO_Group_Attribute g, int currGroup, int selectNumber, int y, int x, int func)
{
	EFI_INPUT_KEY 	*Key;
	EFI_STATUS      Status;
	UINT32			readvar, writevar;
	UINT32          iomux_readvar, iomux_writevar;
	//jack debug if(y > 19)	y = 19;		//Dialog Shift
	UINT32	GPIOBase = p.AMD_GPIO_BaseAddress;
	UINT32	Port_Ofset, iomux_Port_Ofset;
	// Jack_C003_AMD +
	int				isMMIO;
	if(p.AMD_GPIO_BaseAddress != NULL)   //AMD_MMIO
	{	
		isMMIO = 1;
	}
	// Jack_C003_AMD -

	if(y > 19)	y = 19;		//Dialog Shift
	Port_Ofset = PCH_PCR_ADDRESS(g.Group_Community[currGroup], g.Group_PADCFG[currGroup]);
	Port_Ofset += selectNumber * g.NextPADCFG[currGroup];
	iomux_Port_Ofset = PCH_PCR_ADDRESS(g.Group_Community[currGroup], g.IOMUX_Group_PADCFG[currGroup]);
	iomux_Port_Ofset += selectNumber * g.IOMUX_NextPADCFG[currGroup];
	// Jack_C003_AMD_mask Status = GetMmio32( GPIOBase | Port_Ofset , &readvar);
	// Jack_C003_AMD +
	Status = GetMmio32( GPIOBase | Port_Ofset , &readvar, isMMIO);
	// Jack_C003_AMD -
	writevar = readvar;
	// Jack_C003_AMD_mask Status = GetMmio8( GPIOBase | iomux_Port_Ofset , &iomux_readvar);
	// Jack_C003_AMD +
	Status = GetMmio8( GPIOBase | iomux_Port_Ofset , &iomux_readvar, isMMIO);
	// Jack_C003_AMD -
    iomux_writevar = iomux_readvar;	
	switch(func)
	{
		case 1:	//Mode
		{
			int	 MenuNum = 1;
			while(1)
			{
				GUI_SetColor(0x2E);
				GUI_SetPosition(x * 3, y);
				printf(" Func Menu \r\n");
				GUI_SetPosition(x * 3, y + 1);
				printf("   Func 0  \r\n");
				GUI_SetPosition(x * 3, y + 2);
				printf("   Func 1  \r\n");
				GUI_SetPosition(x * 3, y + 3);
				printf("   Func 2  \r\n");
				GUI_SetPosition(x * 3, y + 4);
				printf("   Func 3  \r\n");
				GUI_SetColor(0xE2);
				GUI_SetPosition(x * 3, y + MenuNum);
				printf("   Func %d  \r\n", MenuNum - 1);
				
				GUI_WaitKey(Key);
				//printf("%d\r\n", Key->ScanCode);
				if(Key->ScanCode == 23){	//ESC
					//Print(L"Leave Loop!.\r\n");
					return 1;
				}
				if(Key->UnicodeChar == 13){	//Enter
					break;
				}
				if(Key->ScanCode == 1){		//↑
					if(MenuNum > 1)	MenuNum -= 1;
					else	MenuNum = 1;
				}
				if(Key->ScanCode == 2){		//↓
					if(MenuNum < 4)	MenuNum += 1;
					else	MenuNum = 4;
				}		
			}
			
			if(MenuNum == 1)		iomux_writevar &= 0xFC;
			else if(MenuNum == 2){	iomux_writevar &= 0xFD;	iomux_writevar |= 0x01;}
			else if(MenuNum == 3){	iomux_writevar &= 0xFE;	iomux_writevar |= 02;}
			else if(MenuNum == 4)	iomux_writevar |= 0x03;
			// Jack_C003_mask Status = SetMmio8( GPIOBase | iomux_Port_Ofset , &iomux_writevar);
			// Jack_C003 +
			Status = SetMmio8( GPIOBase | iomux_Port_Ofset , &iomux_writevar, isMMIO);
			// Jack_C003 -
			break;
		}
		case 2:	//bit23, outputenable
		{
			int MenuNum = 1;
			while(1)
			{
				GUI_SetColor(0x2E);
				GUI_SetPosition(x * 3, y);
				printf(" OutputEnable \r\n");
				GUI_SetPosition(x * 3, y + 1);
				printf("    Disable   \r\n");
				GUI_SetPosition(x * 3, y + 2);
				printf("    Enable    \r\n");

				GUI_SetColor(0xE2);
				GUI_SetPosition(x * 3, y + MenuNum);
				if(MenuNum == 1)
					printf("    Disable   \r\n");
				else
					printf("    Enable    \r\n");
				
				GUI_WaitKey(Key);
				//printf("%d\r\n", Key->ScanCode);
				if(Key->ScanCode == 23){	//ESC
					//Print(L"Leave Loop!.\r\n");
					return 1;
				}
				if(Key->UnicodeChar == 13){	//Enter
					break;
				}
				if(Key->ScanCode == 1){		//↑
					if(MenuNum == 2)	MenuNum -= 1;
					else	MenuNum = 1;
				}
				if(Key->ScanCode == 2){		//↓
					if(MenuNum == 1)	MenuNum += 1;
					else	MenuNum = 2;
				}		
			}
			if(MenuNum == 1)	writevar &= 0xFF7FFFFF;
			else if(MenuNum == 2)	writevar |= 0x00800000;
			// Jack_C003_AMD_mask Status = SetMmio32( GPIOBase | Port_Ofset , &writevar);
			// Jack_C003_AMD +
			Status = SetMmio32( GPIOBase | Port_Ofset , &writevar, isMMIO);
			// Jack_C003_AMD -
			break;
		}
		case 3:	//bit22, outputvalue
		{
			int MenuNum = 1;
			while(1)
			{
				GUI_SetColor(0x2E);
				GUI_SetPosition(x * 3, y);
				printf(" PULL H/L \r\n");
				GUI_SetPosition(x * 3, y + 1);
				printf("   HIGH   \r\n");
				GUI_SetPosition(x * 3, y + 2);
				printf("   LOW    \r\n");

				GUI_SetColor(0xE2);
				GUI_SetPosition(x * 3, y + MenuNum);
				if(MenuNum == 1)
					printf("   HIGH   \r\n");
				else
					printf("   LOW    \r\n");
				
				GUI_WaitKey(Key);
				//printf("%d\r\n", Key->ScanCode);
				if(Key->ScanCode == 23){	//ESC
					//Print(L"Leave Loop!.\r\n");
					return 1;
				}
				if(Key->UnicodeChar == 13){	//Enter
					break;
				}
				if(Key->ScanCode == 1){		//↑
					if(MenuNum == 2)	MenuNum -= 1;
					else	MenuNum = 1;
				}
				if(Key->ScanCode == 2){		//↓
					if(MenuNum == 1)	MenuNum += 1;
					else	MenuNum = 2;
				}		
			}
			if(MenuNum == 1)	writevar |= 0x00400000;
			else if(MenuNum == 2)	writevar &= 0xFFBFFFFF;
			// Jack_C003_AMD_mask Status = SetMmio32( GPIOBase | Port_Ofset , &writevar);
			// Jack_C003_AMD +
			Status = SetMmio32( GPIOBase | Port_Ofset , &writevar, isMMIO);
			// Jack_C003_AMD -
			break;
		}
	}
	return 0;
}
VOID LightBarSelect_AMD(int cols, int rows, int temp_cols, int temp_rows, int selectNumber, int temp_selectNumber, int CommStart, int PageNum)
{
	GUI_ShowCursor(FALSE);	//Disable Cursor FALSE or TRUE
	if(cols >= 5) cols += 1;
	if(temp_cols >= 5) temp_cols += 1;
	//Clean LightBar
	GUI_SetPosition(3 * temp_cols, 3 + temp_rows);
	GUI_SetColor(0x07);
	if((temp_cols % 6) == 0)
		printf("%03d\r\n",temp_selectNumber + 40*(PageNum-1));
	else if((temp_cols % 6) == 5)
		printf("   \r\n");
	else
		printf("[ ]\r\n");
	
	//Set LightBar
	GUI_SetPosition(3 * cols, 3 + rows);
	GUI_SetColor(0x1F);
	if((cols % 6) == 0)
		printf("%03d\r\n",selectNumber + 40*(PageNum-1));
	else if((cols % 6) == 5)
		printf("   \r\n");
	else
		printf("[ ]\r\n");
}
VOID InitDisplay_AMD(int PinNumber, int CommCurr, char **GroupName, char* PlatformName, int PageNum)
{
	int temp_PinNumber, temp_cols = 0, temp_Count = 0;
	GUI_ShowCursor(FALSE);	//Disable Cursor FALSE or TRUE
	GUI_ScreenClean();
	GUI_SetColor(0x0A);
	//printf("                                                                                \r\n");space x 80
	printf("                   GPIO Tool Ver: %s - %s  <by %s>                  \r\n", VERSION, DATE, AMD_DEVELOPER);
	GUI_SetColor(0x0E);
	GUI_SetPosition(47, 1);
	printf("<F1 for Help>\r\n");
	
	GUI_SetColor(0x0F);
	GUI_SetPosition(0, 1);
	printf("%s - %s     Page:%01d\r\n", PlatformName, GroupName[CommCurr], PageNum);

	GUI_SetColor(0x03);
	printf("PAD[Mode][OutputEn][OutputSTS][PinSTS]\r\n");
	GUI_SetColor(0x07);
	temp_PinNumber = PinNumber - 40*(PageNum-1);
	while(temp_PinNumber > 0)
	{
		if(temp_PinNumber > 40)	temp_PinNumber = 40;
		
		if(temp_PinNumber >= 20){
			for(int i = 0; i < 20; i++){
				GUI_SetPosition(temp_cols, i + 3);
				printf("%03d[ ][ ][ ][ ]\r\n",i + temp_Count + 40*(PageNum-1));
			}
		}
		else{
			for(int i = 0; i < temp_PinNumber; i++){
				GUI_SetPosition(temp_cols, i + 3);
				printf("%03d[ ][ ][ ][ ]\r\n",i + temp_Count + 40*(PageNum-1));
			}
		}
		temp_cols += 18;
		temp_Count += 20;
		temp_PinNumber -= 20;
	}
}
VOID DisplayPinValue_AMD(GPIO_PAD_Information *pin, int CurrGroupStart, int GroupNumber, int PageNum)
{
	int	temp_GroupNumber, temp_cols, temp_Count, temp_Count2;
	
	//GPIO/Native
	GUI_ShowCursor(FALSE);	//Disable Cursor FALSE or TRUE
	temp_GroupNumber = GroupNumber;
	temp_cols = 4;
	temp_Count = CurrGroupStart;
	temp_Count2 = 0;
	GUI_SetColor(0x0E);
	while(temp_GroupNumber > 0)
	{
		if(temp_GroupNumber > 40)	temp_GroupNumber = 40;
		
		if(temp_GroupNumber >= 20){
			for(int i = 0; i < 20; i++){
				if(i + temp_Count2 + 40*(PageNum-1) >= GroupNumber)
					break;
				GUI_SetPosition(temp_cols, i + 3);
				printf("%d\r\n",pin[i + temp_Count + 40*(PageNum-1)].GPIO_Mode);
			}
		}
		else{
			for(int i = 0; i < temp_GroupNumber; i++){
				if(i + temp_Count2 + 40*(PageNum-1) >= GroupNumber)
					break;
				GUI_SetPosition(temp_cols, i + 3);
				printf("%d\r\n",pin[i + temp_Count + 40*(PageNum-1)].GPIO_Mode);
			}
		}
		temp_Count +=20;
		temp_Count2 +=20;
		temp_cols += 18;
		temp_GroupNumber -=20;
	}
	
	//OutputEnable bit23
	temp_GroupNumber = GroupNumber;
	temp_cols = 7;
	temp_Count = CurrGroupStart;
	temp_Count2 = 0;
	while(temp_GroupNumber > 0)
	{
		if(temp_GroupNumber > 40)	temp_GroupNumber = 40;
		
		if(temp_GroupNumber >= 20){
			for(int i = 0; i < 20; i++){
				if(i + temp_Count2 + 40*(PageNum-1) >= GroupNumber)
					break;
				GUI_SetPosition(temp_cols, i + 3);
				if(pin[i + temp_Count + 40*(PageNum-1)].GPIO_TxDisable == 0){
					GUI_SetColor(0x0B);
					printf("D\r\n");
				}
				else{
					GUI_SetColor(0x07);
					printf("E\r\n");
				}
					//printf("%d\r\n",IO_Info[i + temp_Count].utility_X299.GPIO_In);
			}
		}
		else{
			for(int i = 0; i < temp_GroupNumber; i++){
				if(i + temp_Count2 + 40*(PageNum-1) >= GroupNumber)
					break;
				GUI_SetPosition(temp_cols, i + 3);
				if(pin[i + temp_Count + 40*(PageNum-1)].GPIO_TxDisable == 0){
					GUI_SetColor(0x0B);
					printf("D\r\n");
				}
				else{
					GUI_SetColor(0x07);
					printf("E\r\n");
				}
				//printf("%d\r\n",IO_Info[i + temp_Count].utility_X299.GPIO_In);
			}
		}
		temp_Count +=20;
		temp_Count2 +=20;
		temp_cols += 18;
		temp_GroupNumber -=20;
	}
	
	//Tx_STS
	temp_GroupNumber = GroupNumber;
	temp_cols = 10;
	temp_Count = CurrGroupStart;
	temp_Count2 = 0;
	while(temp_GroupNumber > 0)
	{
		if(temp_GroupNumber > 40)	temp_GroupNumber = 40;
		
		if(temp_GroupNumber >= 20){
			for(int i = 0; i < 20; i++){
				if(i + temp_Count2 + 40*(PageNum-1) >= GroupNumber)
					break;
				GUI_SetPosition(temp_cols, i + 3);
				if(pin[i + temp_Count + 40*(PageNum-1)].GPIO_TXSTS == 0){
					GUI_SetColor(0x0A);
					printf("L\r\n");
				}
				else{
					GUI_SetColor(0x04);
					printf("H\r\n");
				}
					//printf("%d\r\n",IO_Info[i + temp_Count].utility_X299.GPIO_In);
			}
		}
		else{
			for(int i = 0; i < temp_GroupNumber; i++){
				if(i + temp_Count2 + 40*(PageNum-1) >= GroupNumber)
					break;
				GUI_SetPosition(temp_cols, i + 3);
				if(pin[i + temp_Count + 40*(PageNum-1)].GPIO_TXSTS == 0){
					GUI_SetColor(0x0A);
					printf("L\r\n");
				}
				else{
					GUI_SetColor(0x04);
					printf("H\r\n");
				}
				//printf("%d\r\n",IO_Info[i + temp_Count].utility_X299.GPIO_In);
			}
		}
		temp_Count +=20;
		temp_Count2 +=20;
		temp_cols += 18;
		temp_GroupNumber -=20;
	}
	
	//Rx_STS
	temp_GroupNumber = GroupNumber;
	temp_cols = 13;
	temp_Count = CurrGroupStart;
	temp_Count2 = 0;
	while(temp_GroupNumber > 0)
	{
		if(temp_GroupNumber > 40)	temp_GroupNumber = 40;
		
		if(temp_GroupNumber >= 20){
			for(int i = 0; i < 20; i++){
				if(i + temp_Count2 + 40*(PageNum-1) >= GroupNumber)
					break;
				GUI_SetPosition(temp_cols, i + 3);
				if(pin[i + temp_Count + 40*(PageNum-1)].GPIO_RXSTS == 0){
					GUI_SetColor(0x0A);
					printf("L\r\n");
				}
				else{
					GUI_SetColor(0x04);
					printf("H\r\n");
				}
					//printf("%d\r\n",IO_Info[i + temp_Count].utility_X299.GPIO_In);
			}
		}
		else{
			for(int i = 0; i < temp_GroupNumber; i++){
				if(i + temp_Count2 + 40*(PageNum-1) >= GroupNumber)
					break;
				GUI_SetPosition(temp_cols, i + 3);
				if(pin[i + temp_Count + 40*(PageNum-1)].GPIO_RXSTS == 0){
					GUI_SetColor(0x0A);
					printf("L\r\n");
				}
				else{
					GUI_SetColor(0x04);
					printf("H\r\n");
				}
				//printf("%d\r\n",IO_Info[i + temp_Count].utility_X299.GPIO_In);
			}
		}
		temp_Count +=20;
		temp_Count2 +=20;
		temp_cols += 18;
		temp_GroupNumber -=20;
	}
}
VOID HelpDialog_AMD(VOID)
{
	int	 infoCols = 20;
	
	GUI_SetColor(0x1F);
	GUI_SetPosition(infoCols, 3);
	//printf("                                                                                \r\n");space x 80
	printf("             - HELP MENU -             \r\n");
	GUI_SetPosition(infoCols, 4);
	printf("                                       \r\n");
	GUI_SetPosition(infoCols, 5);
	printf("[MAIN Frame]                           \r\n");
	GUI_SetPosition(infoCols, 6);
	printf(" F1        : Show this menu            \r\n");
	GUI_SetPosition(infoCols, 7);
	printf(" F2        : Show Platform List        \r\n");
	GUI_SetPosition(infoCols, 8);
	printf(" F3        : Dump file                 \r\n");
	GUI_SetPosition(infoCols, 9);
	printf(" F4        : Load file                 \r\n");
	GUI_SetPosition(infoCols, 10);
	printf(" F5        : Next Group                \r\n");
	GUI_SetPosition(infoCols, 11);
	printf(" PgDn      : Next Page                 \r\n");
	GUI_SetPosition(infoCols, 12);
	printf(" PgUp      : Previous Page             \r\n");
	GUI_SetPosition(infoCols, 13);
	printf(" ENTER     : Change Any States         \r\n");
	GUI_SetPosition(infoCols, 14);
	printf(" ESC       : Exit Tool                 \r\n");
	GUI_SetPosition(infoCols, 15);
	printf("                                       \r\n");
}
// Jack_C004 -
// Jack_C002 +
int WriteJson(cJSON *root)
{
	char *FILE_NAME ="MismatchGPIO.json";

	FILE *file = NULL;
	file = fopen(FILE_NAME, "w"); 
	if (file == NULL) 
	{
	printf("Open file fail!\n");
	cJSON_Delete(root);
	return 0;
	}
	char *cjValue = cJSON_Print(root);
	// write into json file
	int ret = fputs(cjValue, file);
	if (ret == EOF) 
	{
	printf("write json file fail\n");
	}
	fclose(file);
	free(cjValue);
	return 0;
}

int GetGPIOinfoCount( cJSON *root)
{	// Read Json content with key  "GPIO_INFORMATION"
	cJSON* GPIO_info = cJSON_GetObjectItem(root, "GPIO_INFORMATION");
	cJSON* GPIO_info_list = GPIO_info->child;
	// Get GPIO_INFORMATION 2 level content count number
	int GPIO_info_list_count = cJSON_GetArraySize(GPIO_info_list);
	return GPIO_info_list_count;
}

cJSON *JsonContentCheck(char *data, char *filename)
{
	// Check Json file is not empty
	int isNameExistFlage = 0;
	int isExOutPutExistFlage = 0;
	cJSON *root;
	root = cJSON_Parse(data);
	if (root == NULL)
	{
		printf("Please check %s format\n\r",filename);
		exit(0);
	}

	// Check Json file content have "GPIO_INFORMATION" key	
	cJSON* GPIO_info = cJSON_GetObjectItem(root, "GPIO_INFORMATION");
	if(!GPIO_info)
	{
	  printf("Please check %s Json have 'GPIO_INFORMATION' naming\n\r",filename);
	  exit(0);
	}
	else
	{
		if(GPIO_info)
		{
			// Check GPIO_INFORMATION is not emptyt
			int GPIO_INFORMATION_size  = cJSON_GetArraySize(GPIO_info);
			//printf("GPIO_INFORMATION_size %d\n\r",GPIO_INFORMATION_size);
			if (!(GPIO_INFORMATION_size))
			{
				printf("Empty GPIO_INFORMATION please check \r\n");
				exit(0);
			}
			cJSON* GPIO_info_checker = GPIO_info->child->child;
			while( GPIO_info_checker ) 
			{
				//printf("GPIO_info_checker_string:%s\n\r",GPIO_info_checker->string);
				//printf("GPIO_info_checker:%s\n\r",GPIO_info_checker->valuestring);
				//printf("\r\n");
				// Check Json file have key "GPIO Name"
				int namestatus = strcmp(GPIO_info_checker->string, "GPIOName");
				if (!namestatus)
				{
					isNameExistFlage = 1;
				}
				// Check Json file have key "ExptOutputStatus"
				int isNameExOutPutExist = strcmp(GPIO_info_checker->string, "GPIO_VALUE");
				if (!isNameExOutPutExist)
				{
					isExOutPutExistFlage = 1;
				}
				GPIO_info_checker = GPIO_info_checker->next;
			}
			// if json file don't have right naming with 'GPIO Name' and 'GPIO_VALUE'
			if ((isNameExistFlage && isExOutPutExistFlage) == 0)
			{
				printf("Please check json file have right naming with 'GPIO Name' and 'GPIO_VALUE' \n\r");
				exit(0);
			}

		}
		return root;

	}
}

void CmpJson(char *D_data, char *E_data, char *dumpfilename, char *ExcelJsonfilename)
{
	// Check dumpfilename and ExcelJsonfilename files is not empty and have key "GPIO_INFORMATION", "GPIO Name",  "GPIO_VALUE"
	cJSON *D_root = JsonContentCheck(D_data,dumpfilename);
	cJSON *E_root = JsonContentCheck(E_data,ExcelJsonfilename);
	int counter;
	// For write into json file (MismatchGPIO.json) which content current system and expect GPIO output setting 
	cJSON *Writeroot, *WriteGPIOinfo, *WriteGPIO_group;
	char *out;
	// Get dumpfilename and ExcelJsonfilename GPIO_INFORMATION 2 level content count number
	int D_GPIO_info_list_count = GetGPIOinfoCount(D_root);
	int E_GPIO_info_list_count = GetGPIOinfoCount(E_root);
	//printf("D_GPIO_info_list_count: %d\n\r",D_GPIO_info_list_count);
	//printf("E_GPIO_info_list_count: %d\n\r",E_GPIO_info_list_count);
	// Check dumpfilename and ExcelJsonfilename are same GPIO content number
	if (D_GPIO_info_list_count != E_GPIO_info_list_count)
	{
		printf("Please check dump Json file(dumpfilename) and Excel to Json file(ExcelJsonfilename) GPIO content are matching \n\r");
		return;
	}

	// Read dumpfilename Json content with key  "GPIO_INFORMATION"
	cJSON* D_GPIO_info = cJSON_GetObjectItem(D_root, "GPIO_INFORMATION");
	// Read ExcelJsonfilename Json content with key  "GPIO_INFORMATION"
	cJSON* E_GPIO_info = cJSON_GetObjectItem(E_root, "GPIO_INFORMATION");
	// Check GPIO content number are the same
	int D_GPIO_info_count  = cJSON_GetArraySize(D_GPIO_info);
	int E_GPIO_info_count  = cJSON_GetArraySize(E_GPIO_info);
	if (D_GPIO_info_count != E_GPIO_info_count)
	{
		printf("Please check dump Json file(dumpfilename) and Excel to Json file(ExcelJsonfilename) GPIO number are matching \n\r");
		return;
	}


	cJSON* D_GPIOname = NULL;
  	cJSON* D_GPIO_VALUE = NULL;

	cJSON* E_GPIOname = NULL;
  	cJSON* E_GPIO_VALUE = NULL;

	// For write into json file (MismatchGPIO.json)  
	Writeroot = cJSON_CreateObject();
   	WriteGPIOinfo = cJSON_CreateArray(); 
   	cJSON_AddItemToObject(Writeroot, "GPIO_INFORMATION", WriteGPIOinfo);
	//printf("D_GPIO_info size: %d\n\r",cJSON_GetArraySize(D_GPIO_info));
	// after check D_GPIO_info and E_GPIO_info are the same
	// use same D_GPIO_info_count
	for (int i = 0 ; i < D_GPIO_info_count ; i++)
	{	
		cJSON * D_GPIO_info_list_content = cJSON_GetArrayItem(D_GPIO_info, i);
		//printf("size: %d\n\r",cJSON_GetArraySize(D_GPIO_info_list_content));
		D_GPIOname = cJSON_GetObjectItem(D_GPIO_info_list_content, "GPIOName");
		D_GPIO_VALUE = cJSON_GetObjectItem(D_GPIO_info_list_content, "GPIO_VALUE");
		//printf("D_GPIOname : %s %s\n\r",D_GPIOname->string,D_GPIOname->valuestring);
		//printf("D_GPIO_VALUE : %s %s\n\r",D_GPIO_VALUE->string,D_GPIO_VALUE->valuestring);
		//int D_GPIO_Value_count  = cJSON_GetArraySize(D_GPIO_VALUE);
		//printf("D_GPIO_Value_count: %d\n\r",D_GPIO_Value_count);

		cJSON * E_GPIO_info_list_content = cJSON_GetArrayItem(E_GPIO_info, i);
		//printf("size: %d\n\r",cJSON_GetArraySize(E_GPIO_info));
		E_GPIOname = cJSON_GetObjectItem(E_GPIO_info_list_content, "GPIOName");
		E_GPIO_VALUE = cJSON_GetObjectItem(E_GPIO_info_list_content, "GPIO_VALUE");
		//printf("E_GPIOname : %s %s\n\r",E_GPIOname->string,E_GPIOname->valuestring);
		//printf("E_GPIO_VALUE : %s %s\n\r",E_GPIO_VALUE->string,E_GPIO_VALUE->valuestring);
		char *strD_GPIO_VALUE = cJSON_Print(D_GPIO_VALUE);
		char *strE_GPIO_VALUE = cJSON_Print(E_GPIO_VALUE);
		//printf("strD_GPIO_VALUE %s\n\r",strD_GPIO_VALUE);
		//printf("strE_GPIO_VALUE %s\n\r",strE_GPIO_VALUE);
		int isSameGPIO_Value = strcmp(strD_GPIO_VALUE,strE_GPIO_VALUE);
		//printf("isSameGPIO_Value: %d\n\r",isSameGPIO_Value);
		//printf("@@@\r\n");

		if (isSameGPIO_Value)
			{	
				//printf("D_GPIOname : %s %s\n\r",D_GPIOname->string,D_GPIOname->valuestring);
				//printf("E_GPIOname : %s %s\n\r",E_GPIOname->string,E_GPIOname->valuestring);
				//printf("Not matching\n\r");
				// Write into 
				cJSON_AddItemToArray(WriteGPIOinfo, WriteGPIO_group = cJSON_CreateObject());
   				cJSON_AddItemToObject(WriteGPIO_group, "GPIO Name", cJSON_CreateString(D_GPIOname->valuestring));
				cJSON_AddItemToObject(WriteGPIO_group, "SysOutputStatus", D_GPIO_VALUE);
   				cJSON_AddItemToObject(WriteGPIO_group, "ExptOutputStatus", E_GPIO_VALUE);

				//out = cJSON_Print(Writeroot);
				//printf("Writeroot: %s\n", out);

			}
	}
	int status = WriteJson(Writeroot);
	//printf("status: %d\n\r",status);
	


	cJSON_Delete(Writeroot);
	free(D_data);
	free(E_data);
}

char *CheckJsonIsExist(char *JsonFileName)
{
	FILE *f = NULL;
	long len = 0;
	char *Jsondata = NULL;
	f = fopen(JsonFileName, "rb");
    // check JsonFileName exist file or exit with error message
    if (!f) 
	{
        perror(JsonFileName);
        exit(EXIT_FAILURE);
    }
	// JsonFileName is exist and return json data 
    else
	{
	fseek(f, 0, SEEK_END);
	len = ftell(f);
	fseek(f, 0, SEEK_SET);
	Jsondata = (char*)malloc(len + 1);
	fread(Jsondata, 1, len, f);
	Jsondata[len] = '\0';
	fclose(f);
	//printf("JsonFileName: %s\n\r",JsonFileName);
	//printf("Jsondata: %s\n\r",Jsondata);
	//printf("##########################################");
	return Jsondata;
    }

}

// remove string return character
char *remove_return(char *str)
{
	int i = 0, j = 0;
	while (str[i])
	{
		if (str[i] !='\r')
          str[j++] = str[i];
		i++;
	}
	str[j] = '\0';
	return str;
}

// remove string newline character
char *remove_newline(char *str)
{
	int i = 0, j = 0;
	while (str[i])
	{
		if (str[i] !='\n')
          str[j++] = str[i];
		i++;
	}
	str[j] = '\0';
	return str;
}

// remove string tab character
char *remove_tab(char *str)
{
	int i = 0, j = 0;
	while (str[i])
	{
		if (str[i] !='	')
          str[j++] = str[i];
		i++;
	}
	str[j] = '\0';
	return str;
}

// remove string white space character
char *remove_white_spaces(char *str)
{
	int i = 0, j = 0;
	while (str[i])
	{
		if (str[i] !=' ')
          str[j++] = str[i];
		i++;
	}
	str[j] = '\0';
	return str;
}

// white space, tab, newline, return in string
char *string_remover(char *str)
{	char *string_buffer =NULL;
	string_buffer = remove_white_spaces(str);
	string_buffer = remove_tab(string_buffer);
	string_buffer = remove_newline(string_buffer);
	string_buffer = remove_return(string_buffer);
	return string_buffer;
}

void GrabJsonData(char *dumpfilename, char *ExcelJsonfilename)
{   
    //  Check dumpfilename is exist and get json data
    char *D_data = NULL;
    D_data = CheckJsonIsExist(dumpfilename);
    //  Check ExcelJsonfilename is exist and get json data
    char *E_data = NULL;
    E_data = CheckJsonIsExist(ExcelJsonfilename);
	
	// remove white space, tab, newline, return in json file
	char *D_data_clean =  string_remover(D_data);
	char *E_data_clean =  string_remover(E_data);

	int isSameJson = strcmp(D_data,E_data);
	if (isSameJson!=0)
	{
		printf("%s and %s are not matching\r\n",dumpfilename, ExcelJsonfilename);
	}
	else if (isSameJson==0)
	{
		printf("%s and %s are  matching\r\n",dumpfilename, ExcelJsonfilename);
	}
	// Start compare dumpfilename and ExcelJsonfilename json file
	CmpJson(D_data_clean, E_data_clean, dumpfilename, ExcelJsonfilename);
}

// Jack_C002 -

//---------------------------------------------MAIN---------------------------------------------
// ShellAppMain wrapper: converts CHAR16** argv to CHAR8** and calls GpioMain
INTN
EFIAPI
ShellAppMain (
  IN UINTN   Argc,
  IN CHAR16  **Argv
  )
{
  CHAR8   **AsciiArgv = NULL;
  CHAR8    *AsciiArg = NULL;
  UINTN    i;
  UINTN    ArgLen;
  INTN     Ret;

  if (Argc > 0) {
    AsciiArgv = AllocatePool (Argc * sizeof (CHAR8 *));
    if (AsciiArgv == NULL) {
      return -1;
    }
  }

  for (i = 0; i < Argc; i++) {
    ArgLen = StrLen (Argv[i]) * sizeof (CHAR8) + 1;
    AsciiArg = AllocatePool (ArgLen);
    if (AsciiArg == NULL) {
      // Free previously allocated args
      while (i > 0) {
        FreePool (AsciiArgv[--i]);
      }
      FreePool (AsciiArgv);
      return -1;
    }
    AsciiStrCpyS (AsciiArg, ArgLen, (CHAR8 *)Argv[i]);
    // Simple CHAR16->CHAR8: truncate to 8-bit (sufficient for ASCII config filenames)
    {
      UINTN j = 0;
      while (Argv[i][j] != 0 && j < ArgLen - 1) {
        AsciiArg[j] = (CHAR8)(Argv[i][j] & 0x7F);
        j++;
      }
      AsciiArg[j] = 0;
    }
    AsciiArgv[i] = AsciiArg;
  }

  Ret = GpioMain ((int)Argc, AsciiArgv);

  if (AsciiArgv != NULL) {
    for (i = 0; i < Argc; i++) {
      FreePool (AsciiArgv[i]);
    }
    FreePool (AsciiArgv);
  }

  return Ret;
}

static int GpioMain(int argc, char *argv[])
{
	EFI_INPUT_KEY		*Key;

	if (argc < 2) {
		printf("Usage: UefiGpioUty.efi -?/-h\r\n");
		printf("       UefiGpioUty.efi -g\r\n");
		printf("       UefiGpioUty.efi -r <Group> <Pin Number>\r\n");
		printf("       UefiGpioUty.efi -w <Group> <Pin> <Reg> <Level>\r\n");
		printf("       UefiGpioUty.efi -d <Filename>\r\n");
		printf("       UefiGpioUty.efi -i <Filename>\r\n");
		printf("       UefiGpioUty.efi -c <dumpFile> <excelFile>\r\n");
		return 0;
	}
	int	columns = 0, rows = 0, temp_columns = 0, temp_rows = 0;
	int	selectNumber = 0, temp_selectNumber = 0, twentyCount = 0;			
	int	CommCurr = 0;
	//-------------------------------------------------------------------
	Common_Information		commInfo;
	GPIO_Platform_Table		*platformInfo;
	GPIO_Group_Attribute	groupInfo;
	GPIO_PAD_Information	*padInfo;
	PAD_Description			*gpioInfo;
	int	TableNumber = 0, FuncFlag = 0;
	// Jack_C002+
	char *SysdumpJsonfile, *ExcelToJsonFile;
	// Jack_C002-
	
	if ( strcmp(argv[1], "-?") == 0 ){
		FuncFlag = 0;
	}
	else if (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "-H") == 0){
		FuncFlag = 0;
	}
	else if (strcmp(argv[1], "-g") == 0 || strcmp(argv[1], "-G") == 0){
		FuncFlag = 1;
	}
	else if (strcmp(argv[1], "-d") == 0 || strcmp(argv[1], "-D") == 0){
		FuncFlag = 2;
	}
	else if (strcmp(argv[1], "-i") == 0 || strcmp(argv[1], "-I") == 0){
		FuncFlag = 3;
	}
	else if (strcmp(argv[1], "-w") == 0 || strcmp(argv[1], "-W") == 0){
		FuncFlag = 4;
	}
	else if (strcmp(argv[1], "-r") == 0 || strcmp(argv[1], "-R") == 0){
		FuncFlag = 5;
	}
	else if (strcmp(argv[1], "-t") == 0 || strcmp(argv[1], "-t") == 0){
		FuncFlag = 6;
	}
	// Jack_C002 +
	else if (strcmp(argv[1], "-c") == 0 || strcmp(argv[1], "-C") == 0){
		FuncFlag = 7;
	}
	// Jack_C002 -
	if(FuncFlag == 0){
		GUI_SetColor(0x0F);
		GUI_ScreenClean();
		printf("Help         : UefiGpioUty.efi -?/-h \r\n");
		printf("GUI Display  : UefiGpioUty.efi -g \r\n");
		printf("Read Pin     : UefiGpioUty.efi -r <Group> <Pin Number> \r\n");
		printf("Write Pin    : UefiGpioUty.efi -w <Group> <Pin Number> <Reg Number> <Level> \r\n");
		printf("Dump File    : UefiGpioUty.efi -d <Filename> \r\n");
		printf("Input DFile  : UefiGpioUty.efi -i <Filename> \r\n");
		// Jack_C002 +
		printf("Compare dump : UefiGpioUty.efi -c <dumpFileName> <ExcelToDumpFileName> \r\n");
		// Jack_C002 -
		return 0;
	}
							
	platformInfo = malloc(PLATFORM_SPACE * sizeof(GPIO_Platform_Table));
	if(platformInfo == NULL) {printf("Create point error...\r\n");	return 0;}
    
	for(int i = 0; i < PLATFORM_SPACE; i++)
	{
		platformInfo[i].Family_Name = malloc(FAMILY_SPACE * sizeof(char *));
		if(platformInfo[i].Family_Name == NULL) {printf("Create point error...\r\n");	return 0;}	
		platformInfo[i].Family_Range = malloc(FAMILY_SPACE * sizeof(UINT32*));
		if(platformInfo[i].Family_Range == NULL) {printf("Create point error...\r\n");	return 0;}	
		platformInfo[i].Family_DevID = malloc(FAMILY_SPACE * sizeof(UINT32*));
		if(platformInfo[i].Family_DevID == NULL) {printf("Create point error...\r\n");	return 0;}	
		platformInfo[i].Family_DevID_Name = malloc(FAMILY_SPACE * sizeof(char **));
		if(platformInfo[i].Family_DevID_Name == NULL) {printf("Create point error...\r\n");	return 0;}
		platformInfo[i].Family_Range_Number = malloc(FAMILY_SPACE * sizeof(int));
		if(platformInfo[i].Family_Range_Number == NULL) {printf("Create point error...\r\n");	return 0;}	
		platformInfo[i].Family_DevID_Number = malloc(FAMILY_SPACE * sizeof(int));
		if(platformInfo[i].Family_DevID_Number == NULL) {printf("Create point error...\r\n");	return 0;}	
        
		for(int j = 0; j < FAMILY_SPACE; j++)
		{
			platformInfo[i].Family_Range[j] = malloc(FAMILY_SPACE * sizeof(UINT32));
			if(platformInfo[i].Family_Range[j] == NULL) {printf("Create point error...\r\n");	return 0;}
			platformInfo[i].Family_DevID[j] = malloc(DEVID_SPACE * sizeof(UINT32));
			if(platformInfo[i].Family_DevID[j] == NULL) {printf("Create point error...\r\n");	return 0;}
			platformInfo[i].Family_DevID_Name[j] = malloc(DEVID_SPACE * sizeof(char *));
			if(platformInfo[i].Family_DevID_Name[j] == NULL) {printf("Create point error...\r\n");	return 0;}
		}
	}
	
	if(GPIOReadPlatform(&commInfo, platformInfo))	//Read Function
	{
		printf("Read Platform Fail! Please check the cJSON file.\r\n");
		return 0;
	}
	else
	{
		//printf("Read Platform Success!!\r\n");
		commInfo.Product_Name = "NULL";
		if(IdentifyPlatform(&commInfo, platformInfo, &TableNumber)){
			printf("Read PCH Device ID Fail!!\r\n");
			return 0;
		}
		else{
			//printf("Read PCH Device ID Success!!\r\n");
			groupInfo.Group_Name = malloc(GROUP_SPACE * sizeof(char*));	
			if(groupInfo.Group_Name == NULL) {printf("Create point error...\r\n");	return 0;}			
			groupInfo.Group_Count = malloc(GROUP_SPACE * sizeof(int));
			if(groupInfo.Group_Count == NULL) {printf("Create point error...\r\n");	return 0;}	
			groupInfo.Group_Community = malloc(GROUP_SPACE * sizeof(int));
			if(groupInfo.Group_Community == NULL) {printf("Create point error...\r\n");	return 0;}	
			groupInfo.Group_PADCFG = malloc(GROUP_SPACE * sizeof(int));
			if(groupInfo.Group_PADCFG == NULL) {printf("Create point error...\r\n");	return 0;}	
			groupInfo.NextPADCFG = malloc(GROUP_SPACE * sizeof(int));
			if(groupInfo.NextPADCFG == NULL) {printf("Create point error...\r\n");	return 0;}	
			
			if(GPIOReadGroup(&groupInfo, TableNumber))	//Read Function
			{
				printf("Read Group Fail!\r\n");
				return 0;
			}
			else
			{
				EFI_STATUS	Status;
				CHAR8 *ProductName  = "";
						
				Status = SmbiosRead(&ProductName);
				if( Status == EFI_SUCCESS ) {
					strcpy(commInfo.Product_Name, ProductName);
				}
			}
		}
	}
	
			
	int	temp = 0, showInfoFlag = 0;
	int	GroupNumber = groupInfo.Group_Size;
	if(GroupNumber == 0)	return 0;
	int	*GroupCount = malloc(GroupNumber * sizeof(int));
	if(GroupCount == NULL) { printf("Create point error...\r\n");	return 0;}
	int	*GroupStart = malloc(GroupNumber * sizeof(int));
	if(GroupStart == NULL) { printf("Create point error...\r\n");	return 0;}
	// Jack_C004 +
	int *GroupPageNum = malloc(GroupNumber * sizeof(int));
	if(GroupPageNum == NULL) {printf("Create point error...\r\n"); return 0;}
	// Jack_C004 -
	for(int i = 0; i < GroupNumber; i++)
	{
		GroupCount[i] = groupInfo.Group_Count[i];
		// Jack_C004 +
		if(GroupCount[i] % 40 == 0)
			GroupPageNum[i] = GroupCount[i] / 40;
		else
			GroupPageNum[i] = GroupCount[i] / 40 + 1;
		// Jack_C004 -
		GroupStart[i] = temp;
		temp += GroupCount[i];
		//printf("%d: GroupCount = %d, GroupStart = %d\r\n", i, GroupCount[i], GroupStart[i]);
	}
	//Init Pin Information
	padInfo = malloc(temp * sizeof(GPIO_PAD_Information));
	gpioInfo = malloc(temp * sizeof(PAD_Description));
	if(gpioInfo == NULL) { printf("Create point error...\r\n");	return 0;}
	for(int i = 0; i < temp; i++)
	{
		gpioInfo[i].GPIO_Display = malloc(MAX_DISPLAY_LINE * sizeof(char*));
		if(gpioInfo[i].GPIO_Display == NULL) { printf("Create point error...\r\n");	return 0;}
		gpioInfo[i].GPIO_Value = malloc(MAX_DISPLAY_LINE * sizeof(char*));
		if(gpioInfo[i].GPIO_Value == NULL) { printf("Create point error...\r\n");	return 0;}
		for(int j = 0; j < MAX_DISPLAY_LINE; j++)
		{
			gpioInfo[i].GPIO_Display[j] = NULL;
			gpioInfo[i].GPIO_Value[j] = NULL;
		}
	}
	
	if(GPIOReadPin(gpioInfo, TableNumber, temp)){	//Read Function
		printf("Read Pin Information Fail!\r\n");
		showInfoFlag = 0;
		//free(gpioInfo);
		//return 0;
	}
	else{
		//printf("Read Pin Information Success!\r\n");
		showInfoFlag = 1;
	}
			
	switch (FuncFlag)
	{
		case 1:	//GUI
		{
			//printf("Please Press Any Key to Start GUI...\r\n");
			GUI_ShowCursor(FALSE);	//Disable Cursor FALSE or TRUE
			//GUI_WaitKey(Key);
			
			// Jack_C004_mask if(platformInfo[TableNumber].IO_GPIOBASE == NULL)	//MMIO
			if(platformInfo[TableNumber].PCH_PCR_BaseAddress != NULL)    //MMIO// Jack_C004 +
			{
				InitDisplay(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName);
				LightBarSelect(columns, rows, temp_columns, temp_rows, selectNumber, temp_selectNumber, GroupStart[CommCurr]);
				GetPinValue(platformInfo[TableNumber], groupInfo, padInfo);
				DisplayPinValue(padInfo, GroupStart[CommCurr], GroupCount[CommCurr]);
				if(showInfoFlag == 1)
					DisplayPinInformation(padInfo[GroupStart[CommCurr] + selectNumber], gpioInfo[GroupStart[CommCurr] + selectNumber]);
				while(1)
				{
					//GUI_WaitKey(Key);
					if(GUI_WaitKeyDelay(Key, 10000000))
					{
						temp_columns = columns;
						temp_rows = rows;
						temp_selectNumber = selectNumber;
						
						if(Key->ScanCode == 23){	//ESC
							//Print(L"Leave Loop!.\r\n");
							break;
						}
						if(Key->ScanCode == 1){		//↑
							if(rows > 0)	rows -= 1;
							else	rows = 0;
						}
						if(Key->ScanCode == 2){		//↓
							if(rows < 19)	rows += 1;
							else	rows = 19;
						}								
						if(Key->ScanCode == 3){		//→
							if(columns < 11)	columns += 1;	//12 = Select Bar Number
							else	columns = 11;
							
							if(columns > 5 && twentyCount == 0)		twentyCount = 1;
						}
						if(Key->ScanCode == 4){		//←
							if(columns > 0)	columns -= 1;
							else	columns = 0;
							
							if(columns <= 5 && twentyCount == 1)	twentyCount = 0;
						}
						if(Key->ScanCode == 11){	//F1
							HelpDialog();
							while(1){
								GUI_WaitKey(Key);
								if(Key->ScanCode == 23)	break;	//ESC
								if(Key->ScanCode == 11)	break;	//F1
							}
							InitDisplay(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName);
						}
						if(Key->ScanCode == 9){			//PageUp
							if(CommCurr > 0)	CommCurr -= 1;
							else	CommCurr = GroupNumber - 1;
							columns = 0;
							rows = 0;
							twentyCount = 0;
							InitDisplay(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName);
						}
						if(Key->ScanCode == 10){		//PageDown
							if(CommCurr < GroupNumber - 1)	CommCurr += 1;
							else	CommCurr = 0;
							columns = 0;
							rows = 0;
							twentyCount = 0;
							InitDisplay(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName);
						}
						if(Key->ScanCode == 12){		//F2
							DisplayPlatformInfo(commInfo, platformInfo[TableNumber], groupInfo);
							GUI_WaitKey(Key);
							InitDisplay(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName);
						}
						if(Key->ScanCode == 13){		//F3
							// Jack_C004_mask if(DumpcJsonFile_Write("DumpFile.json", commInfo, padInfo, gpioInfo, temp, showInfoFlag) == 0){
							// Jack_C004 +
							if(DumpcJsonFile_Write("DumpFile.json", platformInfo[TableNumber], commInfo, padInfo, gpioInfo, temp, showInfoFlag) == 0){
							// Jack_C004 -
								GUI_SetPosition(25, 10);
								GUI_SetColor(0x1F);
								printf("Dump File Success!\r\n");
								GUI_WaitKey(Key);
							}
							else{
								GUI_SetPosition(25, 10);
								GUI_SetColor(0x1F);
								printf("Dump File Fail!\r\n");
								GUI_WaitKey(Key);
								//return 0;
							}
							InitDisplay(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName);
						}
						if(Key->ScanCode == 14){		//F4
							int currGroup, currPin, currReg, currLevel;
							GPIO_PAD_Information	*json_pad;
							//GetPinValue(platformInfo[TableNumber], groupInfo, padInfo);
							
							json_pad = malloc(temp * sizeof(GPIO_PAD_Information));
							// Jack_C004_mask if(DumpcJsonFile_Read("DumpFile.json", commInfo, json_pad, gpioInfo) == 1){
							// Jack_C004 +
							if(DumpcJsonFile_Read("DumpFile.json", platformInfo[TableNumber], commInfo, json_pad, gpioInfo) == 1){
							// Jack_C004 -	
								printf("Input dump file fail!!\r\n");
								return 0;
							}
							else{
								for(int i = 0; i < temp; i++)
								{
									currGroup = 0;
									int	pincount = i;
									while(pincount > groupInfo.Group_Count[currGroup])
									{
										currGroup++;
										pincount -= groupInfo.Group_Count[currGroup];
									}
									currPin = pincount;
									
									if(json_pad[i].GPIO_Mode != padInfo[i].GPIO_Mode){
										currReg = 0;
										currLevel = json_pad[i].GPIO_Mode;
										SetPinValue(platformInfo[TableNumber], groupInfo, currGroup, currPin, currReg, currLevel);
									}
									if(json_pad[i].GPIO_TxDisable != padInfo[i].GPIO_TxDisable){
										currReg = 1;
										currLevel = json_pad[i].GPIO_TxDisable;
										SetPinValue(platformInfo[TableNumber], groupInfo, currGroup, currPin, currReg, currLevel);
									}
									
									if(json_pad[i].GPIO_RxDisable != padInfo[i].GPIO_RxDisable){
										currReg = 2;
										currLevel = json_pad[i].GPIO_RxDisable;
										SetPinValue(platformInfo[TableNumber], groupInfo, currGroup, currPin, currReg, currLevel);
									}
									
									if(json_pad[i].GPIO_TXSTS != padInfo[i].GPIO_TXSTS){
										currReg = 3;
										currLevel = json_pad[i].GPIO_TXSTS;
										SetPinValue(platformInfo[TableNumber], groupInfo, currGroup, currPin, currReg, currLevel);
									}
									
								}
								GUI_SetPosition(25, 10);
								GUI_SetColor(0x1F);
								printf("Read File Success!\r\n");
								GUI_WaitKey(Key);
							}
							InitDisplay(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName);
						}
						if(Key->UnicodeChar == 13){	//Enter
							//printf("select = %d", GroupStart[CommCurr] + selectNumber);
							//selectNumber = twentyCount * 20 + rows;	Not Add!!!
							if(columns % 6 == 1){	//GPIO Mode
									SeletDialog(platformInfo[TableNumber], groupInfo, CommCurr, selectNumber, rows, columns, 1);
							}
							else if(columns % 6 == 2){ //TX Disable
									SeletDialog(platformInfo[TableNumber], groupInfo, CommCurr, selectNumber, rows, columns, 2);
							}
							else if(columns % 6 == 3){ //RX Disable
									SeletDialog(platformInfo[TableNumber], groupInfo, CommCurr, selectNumber, rows, columns, 3);
							}
							else if(columns % 6 == 4){	//TX Status
									SeletDialog(platformInfo[TableNumber], groupInfo, CommCurr, selectNumber, rows, columns, 4);
							}
							InitDisplay(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName);
							//GetPinValue(platformInfo[TableNumber], groupInfo, padInfo);
						}
						
						selectNumber = twentyCount * 20 + rows;
						if(selectNumber > (GroupCount[CommCurr] - 1))
						{	
							twentyCount = (int)((GroupCount[CommCurr] - 1) / 20);
							rows = (GroupCount[CommCurr] - 1) % 20;
							selectNumber = (GroupCount[CommCurr]) - 1;
						}
						
						LightBarSelect(columns, rows, temp_columns, temp_rows, selectNumber, temp_selectNumber, GroupStart[CommCurr]);
						GetPinValue(platformInfo[TableNumber], groupInfo, padInfo);
						DisplayPinValue(padInfo, GroupStart[CommCurr], GroupCount[CommCurr]);
						if(showInfoFlag == 1)
							DisplayPinInformation(padInfo[GroupStart[CommCurr] + selectNumber], gpioInfo[GroupStart[CommCurr] + selectNumber]);
					}
					else{
						GetPinValue(platformInfo[TableNumber], groupInfo, padInfo);
						DisplayPinValue(padInfo, GroupStart[CommCurr], GroupCount[CommCurr]);
						if(showInfoFlag == 1)
							DisplayPinInformation(padInfo[GroupStart[CommCurr] + selectNumber], gpioInfo[GroupStart[CommCurr] + selectNumber]);
					}
				}
			}
			// Jack_C004_mask else	//Port IO
			if(platformInfo[TableNumber].IO_GPIOBASE != NULL)	//Port IO// Jack_C004 +
			{
				InitDisplay_S(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName);
				LightBarSelect_S(columns, rows, temp_columns, temp_rows, selectNumber, temp_selectNumber, GroupStart[CommCurr]);
				GetPinValue(platformInfo[TableNumber], groupInfo, padInfo);
				DisplayPinValue_S(padInfo, GroupStart[CommCurr], GroupCount[CommCurr]);
				if(showInfoFlag == 1)
					DisplayPinInformation(padInfo[GroupStart[CommCurr] + selectNumber], gpioInfo[GroupStart[CommCurr] + selectNumber]);
				while(1)
				{
					GUI_WaitKey(Key);
					
					temp_columns = columns;
					temp_rows = rows;
					temp_selectNumber = selectNumber;
					
					
					if(Key->ScanCode == 23){	//ESC
						//Print(L"Leave Loop!.\r\n");
						break;
					}
					if(Key->ScanCode == 1){		//↑
						if(rows > 0)	rows -= 1;
						else	rows = 0;
					}
					if(Key->ScanCode == 2){		//↓
						if(rows < 19)	rows += 1;
						else	rows = 19;
					}								
					if(Key->ScanCode == 3){		//→
						if(columns < 5)	columns += 1;	//12 = Select Bar Number
						else	columns = 5;
						
						if(columns > 2 && twentyCount == 0)		twentyCount = 1;
					}
					if(Key->ScanCode == 4){		//←
						if(columns > 0)	columns -= 1;
						else	columns = 0;
						
						if(columns <= 2 && twentyCount == 1)	twentyCount = 0;
					}
					if(Key->ScanCode == 11){	//F1
						HelpDialog();
						while(1){
							GUI_WaitKey(Key);
							if(Key->ScanCode == 23)	break;	//ESC
							if(Key->ScanCode == 11)	break;	//F1
						}
						InitDisplay_S(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName);
					}
					if(Key->ScanCode == 9){			//PageUp
						if(CommCurr > 0)	CommCurr -= 1;
						else	CommCurr = GroupNumber - 1;
						columns = 0;
						rows = 0;
						twentyCount = 0;
						InitDisplay_S(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName);
					}
					if(Key->ScanCode == 10){		//PageDown
						if(CommCurr < GroupNumber - 1)	CommCurr += 1;
						else	CommCurr = 0;
						columns = 0;
						rows = 0;
						twentyCount = 0;
						InitDisplay_S(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName);
					}
					if(Key->ScanCode == 12){		//F2
						DisplayPlatformInfo(commInfo, platformInfo[TableNumber], groupInfo);
						GUI_WaitKey(Key);
						InitDisplay_S(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName);
					}
					if(Key->ScanCode == 13){		//F3
						// Jack_C004_mask if(DumpcJsonFile_Write("DumpFile.json", commInfo, padInfo, gpioInfo, temp, showInfoFlag) == 0){
						// Jack_C004 +
						if(DumpcJsonFile_Write("DumpFile.json", platformInfo[TableNumber], commInfo, padInfo, gpioInfo, temp, showInfoFlag) == 0){
						// Jack_C004 -
							GUI_SetPosition(25, 10);
							GUI_SetColor(0x1F);
							printf("Dump File Success!\r\n");
							GUI_WaitKey(Key);
						}
						else{
							GUI_SetPosition(25, 10);
							GUI_SetColor(0x1F);
							printf("Dump File Fail!\r\n");
							GUI_WaitKey(Key);
							//return 0;
						}
						InitDisplay(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName);
					}
					if(Key->ScanCode == 14){		//F4
						int currGroup, currPin, currReg, currLevel;
						GPIO_PAD_Information	*json_pad;
						//GetPinValue(platformInfo[TableNumber], groupInfo, padInfo);
						
						json_pad = malloc(temp * sizeof(GPIO_PAD_Information));
						// Jack_C004_mask if(DumpcJsonFile_Read("DumpFile.json", commInfo, json_pad, gpioInfo) == 1){
						//Jack_C004 +
							if(DumpcJsonFile_Read("DumpFile.json", platformInfo[TableNumber], commInfo, json_pad, gpioInfo) == 1){
						// Jack_C004 -
							printf("Input dump file fail!!\r\n");
							return 0;
						}
						else{
							for(int i = 0; i < temp; i++)
							{
								currGroup = 0;
								int	pincount = i;
								while(pincount > groupInfo.Group_Count[currGroup])
								{
									currGroup++;
									pincount -= groupInfo.Group_Count[currGroup];
								}
								currPin = pincount;
								
								if(json_pad[i].GPIO_Mode != padInfo[i].GPIO_Mode){
									currReg = 0;
									currLevel = json_pad[i].GPIO_Mode;
									SetPinValue(platformInfo[TableNumber], groupInfo, currGroup, currPin, currReg, currLevel);
								}
								if(json_pad[i].GPIO_TxDisable != padInfo[i].GPIO_TxDisable){
									currReg = 1;
									currLevel = json_pad[i].GPIO_TxDisable;
									SetPinValue(platformInfo[TableNumber], groupInfo, currGroup, currPin, currReg, currLevel);
								}
								
								if(json_pad[i].GPIO_RxDisable != padInfo[i].GPIO_RxDisable){
									currReg = 2;
									currLevel = json_pad[i].GPIO_RxDisable;
									SetPinValue(platformInfo[TableNumber], groupInfo, currGroup, currPin, currReg, currLevel);
								}
								
								if(json_pad[i].GPIO_TXSTS != padInfo[i].GPIO_TXSTS){
									currReg = 3;
									currLevel = json_pad[i].GPIO_TXSTS;
									SetPinValue(platformInfo[TableNumber], groupInfo, currGroup, currPin, currReg, currLevel);
								}
								
							}
							GUI_SetPosition(25, 10);
							GUI_SetColor(0x1F);
							printf("Read File Success!\r\n");
							GUI_WaitKey(Key);
						}
						InitDisplay(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName);
					}
					if(Key->UnicodeChar == 13){	//Enter
						//printf("select = %d", GroupStart[CommCurr] + selectNumber);
						//selectNumber = twentyCount * 20 + rows;	Not Add!!!
						if(columns % 3 == 0){		//GPIO/Native
								SeletDialog_S(platformInfo[TableNumber], groupInfo, CommCurr, selectNumber, rows, columns, 1);
						}
						else if(columns % 3 == 1){	//INPUT/OUTPUT
								SeletDialog_S(platformInfo[TableNumber], groupInfo, CommCurr, selectNumber, rows, columns, 2);
						}
						else if(columns % 3 == 2){	//LEVEL
								SeletDialog_S(platformInfo[TableNumber], groupInfo, CommCurr, selectNumber, rows, columns, 3);
						}
						InitDisplay_S(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName);
						//GetPinValue(platformInfo[TableNumber], groupInfo, padInfo);
					}
					
					selectNumber = twentyCount * 20 + rows;
					if(selectNumber > (GroupCount[CommCurr] - 1))
					{	
						twentyCount = (int)((GroupCount[CommCurr] - 1) / 20);
						rows = (GroupCount[CommCurr] - 1) % 20;
						selectNumber = (GroupCount[CommCurr]) - 1;
					}
					
					LightBarSelect_S(columns, rows, temp_columns, temp_rows, selectNumber, temp_selectNumber, GroupStart[CommCurr]);
					GetPinValue(platformInfo[TableNumber], groupInfo, padInfo);
					DisplayPinValue_S(padInfo, GroupStart[CommCurr], GroupCount[CommCurr]);
					if(showInfoFlag == 1)
						DisplayPinInformation(padInfo[GroupStart[CommCurr] + selectNumber], gpioInfo[GroupStart[CommCurr] + selectNumber]);
					
				}
			}
			// Jack_C004 +
			if(platformInfo[TableNumber].AMD_GPIO_BaseAddress != NULL)   //AMD_MMIO
			{
				int pageNum = 1, pageMax;
				if(GroupCount[CommCurr] % 40 == 0)
					pageMax = GroupCount[CommCurr] / 40;
				else
					pageMax = GroupCount[CommCurr] / 40 + 1;
				InitDisplay_AMD(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName,pageNum);
				LightBarSelect_AMD(columns, rows, temp_columns, temp_rows, selectNumber, temp_selectNumber, GroupStart[CommCurr], pageNum);
				GetPinValue(platformInfo[TableNumber], groupInfo, padInfo);
				DisplayPinValue_AMD(padInfo, GroupStart[CommCurr], GroupCount[CommCurr], pageNum);
				if(showInfoFlag == 1)
					DisplayPinInformation(padInfo[GroupStart[CommCurr] + selectNumber + 40*(pageNum-1)], gpioInfo[GroupStart[CommCurr] + selectNumber + 40*(pageNum-1)]);
				while(1)
				{
					//GUI_WaitKey(Key);
					if(GUI_WaitKeyDelay(Key, 10000000))
					{
						temp_columns = columns;
						temp_rows = rows;
						temp_selectNumber = selectNumber;
						
						if(Key->ScanCode == 23){	//ESC
							//Print(L"Leave Loop!.\r\n");
							break;
						}
						if(Key->ScanCode == 1){		//↑
							if(rows > 0)	rows -= 1;
							else	rows = 0;
						}
						
						// Jack_C007_ mask +
						/*
						if(Key->ScanCode == 2){		//↓
							if(rows < 19)	rows += 1;
							else	rows = 19;
						}								
						if(Key->ScanCode == 3){		//→
							if(columns < 9)	columns += 1;	//10 = Select Bar Number
							else	columns = 9;
							
							if(columns > 4 && twentyCount == 0)		twentyCount = 1;
						}
						*/
						// Jack_C007_mask -
						// Jack_C007 +
						if(Key->ScanCode == 2){		//↓
							if((temp_selectNumber + 40*(pageNum-1))<255)
							{
								if(rows < 19)	rows += 1;
								else	rows = 19;
							}
						}								
						if(Key->ScanCode == 3){		//→
							if((temp_selectNumber + 40*(pageNum-1))<240)
							{
								if(columns < 9)	columns += 1;	//10 = Select Bar Number
								else	columns = 9;
								if(columns > 4 && twentyCount == 0)		twentyCount = 1;
							}
							if((temp_selectNumber + 40*(pageNum-1))>239)
							{
								if(columns < 4)	columns += 1;
								else	columns = 4;
							}
						}
						// Jack_C007 -
						if(Key->ScanCode == 4){		//←
							if(columns > 0)	columns -= 1;
							else	columns = 0;
							
							if(columns <= 4 && twentyCount == 1)	twentyCount = 0;
						}
						if(Key->ScanCode == 11){	//F1
							HelpDialog_AMD();
							while(1){
								GUI_WaitKey(Key);
								if(Key->ScanCode == 23)	break;	//ESC
								if(Key->ScanCode == 11)	break;	//F1
							}
							InitDisplay_AMD(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName, pageNum);
						}
						if(Key->ScanCode == 9){			//PageUp
							//if(CommCurr > 0)	CommCurr -= 1;
							//else	CommCurr = GroupNumber - 1;
							columns = 0;
							rows = 0;
							twentyCount = 0;
							pageNum--;
							if(pageNum < 1)
								pageNum = 1;
							InitDisplay_AMD(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName, pageNum);
						}
						if(Key->ScanCode == 10){		//PageDown
							//if(CommCurr < GroupNumber - 1)	CommCurr += 1;
							//else	CommCurr = 0;
							columns = 0;
							rows = 0;
							twentyCount = 0;
							pageNum++;
							if(pageNum > pageMax)
								pageNum = pageMax;
							InitDisplay_AMD(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName, pageNum);
						}
						if(Key->ScanCode == 12){		//F2
							DisplayPlatformInfo(commInfo, platformInfo[TableNumber], groupInfo);
							GUI_WaitKey(Key);
							InitDisplay_AMD(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName, pageNum);
						}
						if(Key->ScanCode == 13){		//F3
							if(DumpcJsonFile_Write("DumpFile.json", platformInfo[TableNumber], commInfo, padInfo, gpioInfo, temp, showInfoFlag) == 0){
								GUI_SetPosition(25, 10);
								GUI_SetColor(0x1F);
								printf("Dump File Success!\r\n");
								GUI_WaitKey(Key);
							}
							else{
								GUI_SetPosition(25, 10);
								GUI_SetColor(0x1F);
								printf("Dump File Fail!\r\n");
								GUI_WaitKey(Key);
								//return 0;
							}
							InitDisplay_AMD(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName, pageNum);
						}
						if(Key->ScanCode == 14){		//F4
							int currGroup, currPin, currReg, currLevel;
							GPIO_PAD_Information	*json_pad;
							//GetPinValue(platformInfo[TableNumber], groupInfo, padInfo);
							
							json_pad = malloc(temp * sizeof(GPIO_PAD_Information));
							if(DumpcJsonFile_Read("DumpFile.json", platformInfo[TableNumber], commInfo, json_pad, gpioInfo) == 1){
								printf("Input dump file fail!!\r\n");
								return 0;
							}
							else{
								for(int i = 0; i < temp; i++)
								{
									currGroup = 0;
									int	pincount = i;
									while(pincount > groupInfo.Group_Count[currGroup])
									{
										currGroup++;
										pincount -= groupInfo.Group_Count[currGroup];
									}
									currPin = pincount;
									
									if(json_pad[i].GPIO_Mode != padInfo[i].GPIO_Mode){
										currReg = 0;
										currLevel = json_pad[i].GPIO_Mode;
										SetPinValue(platformInfo[TableNumber], groupInfo, currGroup, currPin, currReg, currLevel);
									}
									if(json_pad[i].GPIO_TxDisable != padInfo[i].GPIO_TxDisable){
										currReg = 1;
										currLevel = json_pad[i].GPIO_TxDisable;
										SetPinValue(platformInfo[TableNumber], groupInfo, currGroup, currPin, currReg, currLevel);
									}
									
									if(json_pad[i].GPIO_RxDisable != padInfo[i].GPIO_RxDisable){
										currReg = 2;
										currLevel = json_pad[i].GPIO_RxDisable;
										SetPinValue(platformInfo[TableNumber], groupInfo, currGroup, currPin, currReg, currLevel);
									}
									
									if(json_pad[i].GPIO_TXSTS != padInfo[i].GPIO_TXSTS){
										currReg = 3;
										currLevel = json_pad[i].GPIO_TXSTS;
										SetPinValue(platformInfo[TableNumber], groupInfo, currGroup, currPin, currReg, currLevel);
									}
									
								}
								GUI_SetPosition(25, 10);
								GUI_SetColor(0x1F);
								printf("Read File Success!\r\n");
								GUI_WaitKey(Key);
							}
							InitDisplay_AMD(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName, pageNum);
						}
						if(Key->ScanCode == 15){        //F5
							if(CommCurr < GroupNumber - 1)
								CommCurr += 1;
							else
								CommCurr = 0;
							columns = 0;
							rows = 0;
							twentyCount = 0;
							pageNum = 1;
							if(GroupCount[CommCurr] % 40 == 0)
								pageMax = GroupCount[CommCurr] / 40;
							else
								pageMax = GroupCount[CommCurr] / 40 + 1;
							//temp_columns = columns;
							//temp_rows = rows;
							//temp_selectNumber = selectNumber;
							InitDisplay_AMD(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName, pageNum);
						}
						if(Key->UnicodeChar == 13){	//Enter
							//printf("select = %d", GroupStart[CommCurr] + selectNumber);
							//selectNumber = twentyCount * 20 + rows;	Not Add!!!
							if(columns % 5 == 1){	//GPIO Mode
									SeletDialog_AMD(platformInfo[TableNumber], groupInfo, CommCurr, selectNumber, rows, columns, 1);
							}
							else if(columns % 5 == 2){ //TX Disable
									SeletDialog_AMD(platformInfo[TableNumber], groupInfo, CommCurr, selectNumber, rows, columns, 2);
							}
							else if(columns % 5 == 3){ //TX Status
									SeletDialog_AMD(platformInfo[TableNumber], groupInfo, CommCurr, selectNumber, rows, columns, 3);
							}
							InitDisplay_AMD(GroupCount[CommCurr], CommCurr, groupInfo.Group_Name, commInfo.PCH_ChipName, pageNum);
							//GetPinValue(platformInfo[TableNumber], groupInfo, padInfo);
						}
						
						selectNumber = twentyCount * 20 + rows;
						if(selectNumber > (GroupCount[CommCurr] - 1))
						{	
							twentyCount = (int)((GroupCount[CommCurr] - 1) / 20);
							rows = (GroupCount[CommCurr] - 1) % 20;
							selectNumber = (GroupCount[CommCurr]) - 1;
						}
						
						LightBarSelect_AMD(columns, rows, temp_columns, temp_rows, selectNumber, temp_selectNumber, GroupStart[CommCurr], pageNum);
						GetPinValue(platformInfo[TableNumber], groupInfo, padInfo);
						DisplayPinValue_AMD(padInfo, GroupStart[CommCurr], GroupCount[CommCurr], pageNum);
						if(showInfoFlag == 1)
							DisplayPinInformation(padInfo[GroupStart[CommCurr] + selectNumber + 40*(pageNum-1)], gpioInfo[GroupStart[CommCurr] + selectNumber + 40*(pageNum-1)]);
					}
					else{
						GetPinValue(platformInfo[TableNumber], groupInfo, padInfo);
						DisplayPinValue_AMD(padInfo, GroupStart[CommCurr], GroupCount[CommCurr], pageNum);
						if(showInfoFlag == 1)
							DisplayPinInformation(padInfo[GroupStart[CommCurr] + selectNumber + 40*(pageNum-1)], gpioInfo[GroupStart[CommCurr] + selectNumber + 40*(pageNum-1)]);
					}
				}
			}
			// Jack_C004 -
			GUI_SetColor(0x07);
			GUI_ScreenClean();
			break;
		}
		case 2:        //Dump
		{
			EFI_STATUS	Status;
			char *filename;
			
			if(argv[2] == NULL){
				filename = "DumpFile.json";
			}
			else{
				filename = argv[2];
			}
			
			CHAR8 *ProductName = "";
			Status = SmbiosRead(&ProductName);
			if( Status == EFI_SUCCESS ) {
				strcpy(commInfo.Product_Name, ProductName);
				//Unicode2AsciiConversion(commInfo.Product_Name, ProductName);
				//Print(L"ProductName = %a\r\n", ProductName);
				//printf("Finial = %s\r\n", commInfo.Product_Name);
			}
			
			GetPinValue(platformInfo[TableNumber], groupInfo, padInfo);
			// Jack_C004_mask if(DumpcJsonFile_Write(filename, commInfo, padInfo, gpioInfo, temp, showInfoFlag) == 0){
			// Jack_C004 +
			if(DumpcJsonFile_Write(filename, platformInfo[TableNumber], commInfo, padInfo, gpioInfo, temp, showInfoFlag) == 0){
			// Jack_C004 -
				printf("Dump File Success!\r\n");
			}
			else{
				printf("Dump File Fail!\r\n");
				return 0;
			}
			break;
		}
		case 3:        //Input
		{
			EFI_STATUS	Status;
			int currGroup, currPin, currReg, currLevel;
			char *filename;
			
			if(argv[2] == NULL){
				filename = "DumpFile.json";
			}
			else{
				filename = argv[2];
			}
			
			CHAR8 *ProductName = "";
			Status = SmbiosRead(&ProductName);
			if( Status == EFI_SUCCESS ) {
				strcpy(commInfo.Product_Name, ProductName);
				//Unicode2AsciiConversion(commInfo.Product_Name, ProductName);
				//Print(L"ProductName = %a\r\n", ProductName);
				//printf("Finial = %s\r\n", commInfo.Product_Name);
			}
			
			GetPinValue(platformInfo[TableNumber], groupInfo, padInfo);
			GPIO_PAD_Information	*json_pad;
			json_pad = malloc(temp * sizeof(GPIO_PAD_Information));
			
			// Jack_C004_mask if(DumpcJsonFile_Read(filename, commInfo, json_pad, gpioInfo) == 1){
			// Jack_C004 +
			if(DumpcJsonFile_Read(filename, platformInfo[TableNumber], commInfo, json_pad, gpioInfo) == 1){
			// Jack_C004 -
				printf("Input dump file fail!!\r\n");
				return 0;
			}
			else{
				for(int i = 0; i < temp; i++)
				{
					currGroup = 0;
					int	pincount = i;
					while(pincount > groupInfo.Group_Count[currGroup])
					{
						currGroup++;
						pincount -= groupInfo.Group_Count[currGroup];
					}
					currPin = pincount;
					
					currReg = 0;
					currLevel = json_pad[i].GPIO_Mode;
					SetPinValue(platformInfo[TableNumber], groupInfo, currGroup, currPin, currReg, currLevel);
					
					if(platformInfo[TableNumber].IO_GPIOBASE == NULL)
					{
						if(json_pad[i].GPIO_TxDisable != padInfo[i].GPIO_TxDisable){
							currReg = 1;
							currLevel = json_pad[i].GPIO_TxDisable;
							SetPinValue(platformInfo[TableNumber], groupInfo, currGroup, currPin, currReg, currLevel);
						}
						
						if(json_pad[i].GPIO_RxDisable != padInfo[i].GPIO_RxDisable){
							currReg = 2;
							currLevel = json_pad[i].GPIO_RxDisable;
							SetPinValue(platformInfo[TableNumber], groupInfo, currGroup, currPin, currReg, currLevel);
						}
						
						if(json_pad[i].GPIO_TXSTS != padInfo[i].GPIO_TXSTS){
							currReg = 3;
							currLevel = json_pad[i].GPIO_TXSTS;
							SetPinValue(platformInfo[TableNumber], groupInfo, currGroup, currPin, currReg, currLevel);
						}
					}
					else{
						
						if(padInfo[i].GPIO_TxDisable == 1)
						{
							currReg = 1;
							currLevel = 0;
							SetPinValue(platformInfo[TableNumber], groupInfo, currGroup, currPin, currReg, currLevel);
							currReg = 2;
							currLevel = padInfo[i].GPIO_TXSTS;
							SetPinValue(platformInfo[TableNumber], groupInfo, currGroup, currPin, currReg, currLevel);
						}
						else{
							currReg = 1;
							currLevel = 1;
							SetPinValue(platformInfo[TableNumber], groupInfo, currGroup, currPin, currReg, currLevel);
						}
					}
				}
				printf("Read File Success!\r\n");
			}
			break;
		}
		case 4:		   //Write
		{
			int	tir = -1;
			int currGroup, currPin, currReg, currLevel;
			if(argc < 6){
				GUI_ScreenClean();
				printf("Example: -w <Group> <Pin Number> <Reg Number> <Level>\r\n");
				// Jack_C004_mask +
				/*
				printf("---------------------------------------------\r\n");
				printf("Group & Pin        : GPP_B0 => 1(GPPB) 0     \r\n");
				printf("                            => 0 24          \r\n");
				printf("---------------------------------------------\r\n");
				printf("RegNumber (MMIO)   : 0 = Pin Mode            \r\n");
				printf("                     1 = Tx_Disable          \r\n");
				printf("                     2 = Rx_Disable          \r\n");
				printf("                     3 = Tx_Sts              \r\n");
				printf("RegNumber (Port IO): 0 = Pin Mode            \r\n");
				printf("                     1 = Input/Output        \r\n");
				printf("                     2 = Status              \r\n");
				printf("---------------------------------------------\r\n");	
				printf("Level (Port IO)    : 0 = Low/Output/Native   \r\n");
				printf("                     1 = High/Input/GPIO     \r\n");
				printf("Level (MMIO)       : 0 = Low/GPIO            \r\n");
				printf("                     1 = High/Func1          \r\n");
				printf("                     2 = Func2               \r\n");
				printf("                     3 = Func3               \r\n");
				*/
				// Jack_C004_mask -
				// Jack_C004 +
				printf("----------------------------------------------\r\n");
				printf("Group & Pin        :  GPP_B0 => 1(GPPB) 0     \r\n");
				printf("                             => 0 24          \r\n");
				printf("----------------------------------------------\r\n");
				printf("RegNumber (MMIO):     0 = Pin Mode            \r\n");
				printf("                      1 = Tx_Disable          \r\n");
				printf("                      2 = Rx_Disable          \r\n");
				printf("                      3 = Tx_Sts              \r\n");
				printf("----------------------------------------------\r\n");
				printf("RegNumber (Port IO):  0 = Pin Mode            \r\n");
				printf("                      1 = Input/Output        \r\n");
				printf("                      2 = Status              \r\n");
				printf("----------------------------------------------\r\n");
				printf("RegNumber (AMD):      0 = Pin Mode            \r\n");
				printf("                      1 = OutputEnable        \r\n");
				printf("                      2 = OutputValue         \r\n");
				printf("----------------------------------------------\r\n");	
				printf("Level (Port IO)    :  0 = Low/Output/Native   \r\n");
				printf("                      1 = High/Input/GPIO     \r\n");
				printf("Level (MMIO/AMD)   :  0 = Disable/Low/GPIO/Func0\r\n");
				printf("                      1 = Enable/High/Func1   \r\n");
				printf("                      2 = Func2               \r\n");
				printf("                      3 = Func3               \r\n");
				// Jack_C004 -
				return 0;
			}
			if (isdigit(*argv[2]))
			{
				tir = atoi(argv[2]);
				if(tir > groupInfo.Group_Size){
					printf("Group Over Number\r\n");
					return 0;
				}
			}
			else{
				for(int i = 0; i < groupInfo.Group_Size; i++)
				{
					if (strcmp(argv[2], groupInfo.Group_Name[i]) == 0){
						tir = i;
					}
				}
				if(tir == -1)	{printf("Not have this Group Name.\r\n"); return 0;}
			}
			currGroup = tir;
			
			//Pin Number
			if (isdigit(*argv[3])){
				tir = atoi(argv[3]);
				currPin = tir;
				if(tir > groupInfo.Group_Count[0]){
					int	pincount = tir;
					currGroup = 0;
					while(pincount > groupInfo.Group_Count[currGroup])
					{
						currGroup++;
						pincount -= groupInfo.Group_Count[currGroup];
					}
					currPin = pincount;
				}
			}	
			else{
				printf("Your Gpio Pin Number is Invalid. Please write correct value\r\n");							
				return 0;						    
			}
			
			//RegNumber
			if (isdigit(*argv[4])){
				tir = atoi(argv[4]);
				if(tir > 3 || tir < 0){
					printf("RegNumber just have 0 to 3.\r\n");
					return 0;
				}
				currReg = tir;
			}	
			else{
				printf("RegNumber Number is Invalid. Please write correct value\r\n");							
				return 0;						    
			}
			
			//Level
			if (isdigit(*argv[5])){
				tir = atoi(argv[5]);
				if(currReg != 0){
					if(tir < 0 || tir > 1){
						printf("Please input 0 or 1.");
						return 0;
					}
				}
				else{
					if(tir < 0 || tir > 3){
						printf("Function can not over 3.");
						return 0;
					}
				}
				currLevel = tir;
			}	
			else{
				printf("RegNumber Number is Invalid. Please write correct value\r\n");							
				return 0;						    
			}
			printf("currGroup = %d, currPin = %d, currReg = %d, currLevel = %d", currGroup, currPin, currReg, currLevel);
			SetPinValue(platformInfo[TableNumber], groupInfo, currGroup, currPin, currReg, currLevel);
			break;
		}
		case 5:		   //Read
		{
			int	tir = -1;
			int currGroup = 0, currPin = 0, currNumber = 0;
			if(argc < 4){
				//GUI_ScreenClean();
				printf("Example: -r <Group> <Pin Number>\r\n");
				printf("-----------------------------------\r\n");
				printf("GPP_B0 => GPPB 0                   \r\n");
				printf("       => 1 0                      \r\n");
				printf("OR                                 \r\n");
				printf("GPIO48 => 0 48                     \r\n");
				// Jack_C004 +
				printf("OR                                 \r\n");
				printf("RemoteGPIO(GPIO256) => RMTGPIO 0   \r\n");
				// Jack_C004 -
				return 0;
			}
			if (isdigit(*argv[2]))
			{
				tir = atoi(argv[2]);
				if(tir > groupInfo.Group_Size){
					printf("Group Over Number\r\n");
					return 0;
				}
			}
			else{
				for(int i = 0; i < groupInfo.Group_Size; i++)
				{
					if (strcmp(argv[2], groupInfo.Group_Name[i]) == 0){
						tir = i;
					}
				}
				if(tir == -1)	{printf("Not have this Group Name.\r\n"); return 0;}
			}
			currGroup = tir;
			
			//Pin Number
			if (isdigit(*argv[3])){
				tir = atoi(argv[3]);
				if(tir > groupInfo.Group_Count[0]){
					currNumber = tir;
					int	pincount = tir;
					while(pincount > groupInfo.Group_Count[currGroup])
					{
						currGroup++;
						pincount -= groupInfo.Group_Count[currGroup];
					}
					currPin = pincount;
				}
				else{
					currPin = tir;
					int	pincount = currGroup;
					while(pincount > 0){
						pincount--;
						currNumber += groupInfo.Group_Count[pincount];
					}
					currNumber += currPin;
				}
			}	
			else{
				printf("Your Gpio Pin Number is Invalid. Please write correct value\r\n");							
				return 0;						    
			}
			
			//printf("currNumber = %d\r\n", currNumber);
			GetPinValue(platformInfo[TableNumber], groupInfo, padInfo);
			// Jack_C004_mask if(platformInfo[TableNumber].IO_GPIOBASE == NULL){
			// Jack_C004 +
			if(platformInfo[TableNumber].PCH_PCR_BaseAddress != NULL){
			// Jack_C004 -
				char    *i1_ch[] = {"GPIO", "Func1", "Func2", "Func3"};
				char	*i2_ch[] = {"On", "Off"};
				char	*i3_ch[] = {"LOW", "HIGH"};

				printf("GppName  PadMode  Output  Input  Out_Lvl  In_Lvl\r\n");
				printf("%4s_%2d  %7s  %6s  %5s  %7s  %6s\r\n", groupInfo.Group_Name[currGroup], 
															 currPin,
															 i1_ch[padInfo[currNumber].GPIO_Mode],
															 i2_ch[padInfo[currNumber].GPIO_TxDisable],
															 i2_ch[padInfo[currNumber].GPIO_RxDisable],
															 i3_ch[padInfo[currNumber].GPIO_TXSTS],
															 i3_ch[padInfo[currNumber].GPIO_RXSTS]
															 );
															 
			}
			// Jack_C004_mask else{
			// Jack_C004 +
			if(platformInfo[TableNumber].AMD_GPIO_BaseAddress != NULL){
				char    *i1_ch[] = {"Func0", "Func1", "Func2", "Func3"};
				char	*i2_ch[] = {"Disable", "Enable"};
				char	*i3_ch[] = {"LOW", "HIGH"};

				printf("  GppName    PadMode  OutEn    OutSTS    PinSTS\r\n");
				printf("%7s_%3d  %7s  %6s  %7s  %6s\r\n", groupInfo.Group_Name[currGroup], 
															 currPin,
															 i1_ch[padInfo[currNumber].GPIO_Mode],
															 i2_ch[padInfo[currNumber].GPIO_TxDisable],
															 i3_ch[padInfo[currNumber].GPIO_TXSTS],
															 i3_ch[padInfo[currNumber].GPIO_RXSTS]
															 );
															 
			}
			if(platformInfo[TableNumber].IO_GPIOBASE != NULL){
			// Jack_C004 -
				char	*i4_ch[]={"Native", "GPIO"};
				char	*i5_ch[]={"Input", "Output"};
				char	*i6_ch[]={"LOW", "HIGH"};
				int		Gate, Level;
				
				if(padInfo[currNumber].GPIO_TxDisable == 1){
					Gate = 1;
					Level = padInfo[currNumber].GPIO_TXSTS;
				}
				else{
					Gate = 0;
					Level = padInfo[currNumber].GPIO_RXSTS;
				}
				//printf("%d  %d  %d\r\n",padInfo[currNumber].GPIO_Mode, Gate, Level);
				printf("GPIO_%02d  %s  %s  %s\r\n", currNumber,
													i4_ch[padInfo[currNumber].GPIO_Mode],
													i5_ch[Gate],
													i6_ch[Level]);
			}
			break;
		}
		case 6:
		{
			EFI_STATUS	Status;
			
			CHAR8 *ProductName = "";
			Status = SmbiosRead(&ProductName);
			if( Status == EFI_SUCCESS ) {
				//Unicode2AsciiConversion(commInfo.Product_Name, ProductName);
				Print(L"ProductName = %a\r\n", ProductName);
				strcpy(commInfo.Product_Name, ProductName);
				printf("Finial = %s\r\n", commInfo.Product_Name);
			}
			break;
		}
		// Jack_C002 +
		case 7:
        {   // Check argv[2] is fill uefigpiouty utiliy dump json file name 
            // and   argv[3] is fill GPIO Trans utiliy Excel to json file name 
            if(!argv[2])
            {
                printf("please type System dump file json file name\n\r");
            }
            if(!argv[3])
            {
                printf("please type Excel To json file name\n\r");
            }

            if (argv[2] && argv[3])
            {
                //printf("System dump json and Excel To json file name are fill\n\r");
                SysdumpJsonfile = argv[2];
                ExcelToJsonFile = argv[3];
                GrabJsonData(SysdumpJsonfile, ExcelToJsonFile);
            }
            
        }
		// Jack_C002 -
		default:
		{
			break;
		}
	}
	return 0;
}