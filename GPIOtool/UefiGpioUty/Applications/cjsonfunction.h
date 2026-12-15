//#ifndef _CJSONFUNCTION_H_ 
//#define _CJSONFUNCTION_H_
#include  <Library/cJSON/cJSON.h>
#include  <stdio.h>
#include  <stdlib.h>
#include  <string.h>
//#include  <ctype.h>
#define	MAX_DISPLAY_LINE	15

typedef struct{
	char					*Table_Version;
	int						Table_Number;
	char					*PCH_ChipName;
	char					*Product_Name;
	UINT32					PCH_Device_ID;
}Common_Information;

typedef struct _GPIO_Platform_Table{
	UINT32					PCH_PCR_BaseAddress;//MMIO
	UINT32					IO_GPIOBASE;//Port IO
	// Jack_C004 +
	UINT32                  AMD_GPIO_BaseAddress;//AMD_MMIO
	// Jack_C004 -
	UINTN					GPIO_Bus;
	UINTN					GPIO_Device;
	UINTN					GPIO_Function;
	int						Family_Number;
	char					**Family_Name;
	int						*Family_Range_Number;
	UINT32					**Family_Range;
	int						*Family_DevID_Number;
	UINT32					**Family_DevID;
	char					***Family_DevID_Name;
}GPIO_Platform_Table;

typedef struct _PAD_Shift{
	int		ModeSHF;
	int		RxDisableSHF;
	int		TxDisableSHF;
	int		RxStatusSHF;
	int		TxStatusSHF;
}PAD_Shift;

typedef	struct	_GPIO_Group_Attribute{
	int						Group_Size;
	char					**Group_Name;
	int						*Group_Count;
	UINT16					*Group_Community;	//GPIO_USE_SEL
	UINT16					*Group_PADCFG;		//GP_IO_SEL
	UINT8					*NextPADCFG;		//GP_LVL
	// Jack_C004 +
	UINT16                  *IOMUX_Group_PADCFG;
	UINT8                   *IOMUX_NextPADCFG;
	// Jack_C004 -
	PAD_Shift				PADSHF;
}GPIO_Group_Attribute;

typedef struct _PAD_Description{
	int			Descript_Number;
	char		**GPIO_Display;
	char		**GPIO_Value;
}PAD_Description;

typedef struct _GPIO_PAD_Information{
	int						PinNumber;
	UINT32					PinOffset;
	UINT32					GPIO_Mode:3;		//10
	UINT32					GPIO_TxDisable:1;	//8
	UINT32					GPIO_RxDisable:1;	//9
	UINT32					GPIO_TXSTS:1;		//0
	UINT32					GPIO_RXSTS:1;		//1
}GPIO_PAD_Information;

//[Allen_Dbg] char *filename = "config/ShellGpioConf.json";
//[Allen_Dbg] char *ExFile = "config/GpioShowInfo.json";
int GPIOReadPlatform(Common_Information *ptr_c, GPIO_Platform_Table *ptr_p);
int GPIOReadGroup(GPIO_Group_Attribute *ptr_g, int TableNumber);
int GPIOReadPin(PAD_Description *ptr_pin, int TableNumber, int CheckPinNumber);
// Jack_C004_mask int DumpcJsonFile_Write(char *outputFile, Common_Information c, GPIO_PAD_Information *pin, PAD_Description *info, int pinNumber, int showInfoFlag);
// Jack_C004_mask int DumpcJsonFile_Read(char *inputFile, Common_Information c, GPIO_PAD_Information *ptr_pin, PAD_Description *ptr_info);
// Jack_C004 +
int DumpcJsonFile_Write(char *outputFile, GPIO_Platform_Table ptr_p, Common_Information c, GPIO_PAD_Information *pin, PAD_Description *info, int pinNumber, int showInfoFlag);
int DumpcJsonFile_Read(char *inputFile, GPIO_Platform_Table ptr_p, Common_Information c, GPIO_PAD_Information *ptr_pin, PAD_Description *ptr_info);
// Jack_C004 -