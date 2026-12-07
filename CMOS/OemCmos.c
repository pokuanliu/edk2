/** @file
  PEGATRON BIOS Team Training 
  Level 2 - CMOS
  Deelun Tsai
**/

#include "OemCmos.h"


#define	FullBufferSize (128*sizeof(UINT32))

static UINTN		Argc;
static CHAR16		**Argv;
EFI_SHELL_PROTOCOL  *mShellProtocol = NULL;


/**

  This function parse application ARG.

  @return Status
**/
//透過Handle獲取Portocol讀取命令列參數
static
EFI_STATUS
GetArg (
  VOID
  )
{
  EFI_STATUS                     Status;
  EFI_SHELL_PARAMETERS_PROTOCOL  *ShellParameters;

  Status = gBS->HandleProtocol (
                  gImageHandle,
                  &gEfiShellParametersProtocolGuid,
                  (VOID **)&ShellParameters
                  );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Argc = ShellParameters->Argc;
  Argv = ShellParameters->Argv;
  return EFI_SUCCESS;
}

//獲取shell服務
EFI_SHELL_PROTOCOL *
GetShellProtocol (
  VOID
  )
{
  EFI_STATUS  Status;

  if (mShellProtocol == NULL) {
    Status = gBS->LocateProtocol (
                    &gEfiShellProtocolGuid,
                    NULL,
                    (VOID **)&mShellProtocol
                    );
    if (EFI_ERROR (Status)) {
      mShellProtocol = NULL;
    }
  }

  return mShellProtocol;
}


EFI_STATUS
ReadFileToBuffer (
  IN  CHAR16  *FileName,
  OUT UINTN   *BufferSize,
  OUT VOID    **Buffer      //因為要由函式內部動態分配記憶體，並把記憶體位址傳送給呼叫者，所以需要兩層指標
  )//INOUT是EDKII的習慣用法，讓開發者一眼看出參數是輸入還是輸出
{
  EFI_STATUS          Status;
  EFI_SHELL_PROTOCOL  *ShellProtocol;
  SHELL_FILE_HANDLE   Handle;
  UINT64              FileSize;
  UINTN               TempBufferSize;
  VOID                *TempBuffer;

  ShellProtocol = GetShellProtocol ();
  if (ShellProtocol == NULL) {
    return EFI_NOT_FOUND;
  }//確保目前環境支援UEFI SHELL

  //
  // Open file by FileName.
  //
  Status = ShellProtocol->OpenFileByName (
                            FileName,
                            &Handle,
                            EFI_FILE_MODE_READ
                            );
  if (EFI_ERROR (Status)) {
    return Status;
  }//如果成功開啟，系統會回傳一個HANDLE，類似於檔案的身分證

  //
  // Get the file size.
  //
  Status = ShellProtocol->GetFileSize (Handle, &FileSize);
  if (EFI_ERROR (Status)) {
    ShellProtocol->CloseFile (Handle);
    return Status;
  }

  TempBufferSize = (UINTN)FileSize;
  TempBuffer     = AllocateZeroPool (TempBufferSize);
  if (TempBuffer == NULL) {
    ShellProtocol->CloseFile (Handle);
    return EFI_OUT_OF_RESOURCES;
  }//BIOS 開發常用的 Library Function。它會從系統的 Memory Pool 挖一塊空間，並自動把內容清空為 

  //
  // Read the file data to the buffer
  //
  Status = ShellProtocol->ReadFile (
                            Handle,
                            &TempBufferSize,
                            TempBuffer
                            );
  if (EFI_ERROR (Status)) {
    ShellProtocol->CloseFile (Handle);
    return Status;
  }

  ShellProtocol->CloseFile (Handle);

  *BufferSize = TempBufferSize;
  *Buffer     = TempBuffer;
  return EFI_SUCCESS;
}


/**
  Write a file.

  @param[in] FileName        The file to be written.
  @param[in] BufferSize      The file buffer size
  @param[in] Buffer          The file buffer

  @retval EFI_SUCCESS    Write file successfully
  @retval EFI_NOT_FOUND  Shell protocol not found
  @retval others         Write file failed
**/
EFI_STATUS
WriteFileFromBuffer (
  IN  CHAR16  *FileName,
  IN  UINTN   BufferSize,
  IN  VOID    *Buffer
  )
{
  EFI_STATUS          Status;
  EFI_SHELL_PROTOCOL  *ShellProtocol;
  SHELL_FILE_HANDLE   Handle;
  EFI_FILE_INFO       *FileInfo;
  UINTN               TempBufferSize;

  ShellProtocol = GetShellProtocol ();
  if (ShellProtocol == NULL) {
    return EFI_NOT_FOUND;
  }

  //
  // Open file by FileName.
  //
  Status = ShellProtocol->OpenFileByName (
                            FileName,
                            &Handle,
                            EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE | EFI_FILE_MODE_CREATE  //如果檔案不存在，它會自動建立一個
                            );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  //
  // Empty the file contents.
  //
  FileInfo = ShellProtocol->GetFileInfo (Handle);
  if (FileInfo == NULL) {
    ShellProtocol->CloseFile (Handle);
    return EFI_DEVICE_ERROR;
  }//為了清空檔案內容(避免舊資料干擾)，必須先取得METADATA

  //
  // If the file size is already 0, then it has been empty.
  //
  if (FileInfo->FileSize != 0) {
    //
    // Set the file size to 0.
    //
    FileInfo->FileSize = 0;
    Status             = ShellProtocol->SetFileInfo (Handle, FileInfo);
    if (EFI_ERROR (Status)) {
      FreePool (FileInfo);
      ShellProtocol->CloseFile (Handle);
      return Status;
    }
  }//清空檔案內容，並在最後FreePool釋放記憶體

  FreePool (FileInfo);

  //
  // Write the file data from the buffer
  //
  TempBufferSize = BufferSize;
  Status         = ShellProtocol->WriteFile (
                                    Handle,
                                    &TempBufferSize,
                                    Buffer
                                    );
  if (EFI_ERROR (Status)) {
    ShellProtocol->CloseFile (Handle);
    return Status;
  }

  ShellProtocol->CloseFile (Handle);

  return EFI_SUCCESS;
}

VOID
DigitsReverse (
  IN OUT   UINT32                  *Data,
  IN       UINT8                    Width
  )
{
  UINT8   i;
  UINT32  Low;
  UINT32  High;
  UINT32  Mask;

  for (i = 1; (i * 2) <= Width; i++) {
    Low  = ((*Data) >> (4 * (i - 1))) & 0xF;
    High = ((*Data) >> (4 * (Width - i))) & 0xF;


    Mask = (UINT64)0xF << (4 * (i - 1));
    Mask = ~Mask;
    *Data &= Mask;
    *Data |= High << (4 * (i - 1));

    Mask = (UINT64)0xF << (4 * (Width - i));
    Mask = ~Mask;
    *Data &= Mask;
    *Data |= Low << (4 * (Width - i));
  }

  return;
}


VOID
HexToAscii (
  IN OUT   UINT32                  *Data,
  IN       UINT8                    Width
  )
{
  UINT8   i;
  UINT32  Temp;
  UINT32  Ascii;


  Ascii = 0;
  for (i = 0; i < Width; i++) {
    Temp = ((*Data) >> (4 * i)) & 0xF;
    if (Temp < 0xA) {
      Temp = '0' + Temp;
    } else {
      Temp = 'A' + Temp - 0xA;
    }
    Ascii |= Temp << (8 * i);
  }
  Ascii |= (0x2020 << 16);
  *Data &= ~((1ull << (8 * Width)) - 1);
  *Data |= Ascii;
 
  return;
}//Hex轉Ascii 硬體永遠是給Hex數值，所以必須轉換成人類看得懂的


EFI_STATUS
EFIAPI 
UefiMain (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
	EFI_STATUS						Status = EFI_SUCCESS;
	VOID                			*FileBuffer;
	UINTN							FileSize = 0;
	CHAR16							*Cmos1FileName = L"Cmos1.txt";
	CHAR16							*Cmos2FileName = L"Cmos2.txt";	
	// UINT8							ReadStrBufferData[FullBufferSize] = {0};
  // Fix bug
  UINT8							ReadStrBufferData[FullBufferSize];
  // end Fix bug
  // Fix bug
	// UINT32							BufferData[256] = {0};
  UINT32							BufferData[256];
  // end Fix bug
	UINT8							WriteFlag = 0;
	UINT8							BackupFlag = 0;
	UINT8							Cmos1Flag = 0;
	UINT8							Cmos2Flag = 0;
	UINT8							CmosPort = 0;
  // Fix bug
  // UINT8							WriteData[FullBufferSize] = {0};
  UINT8							WriteData[FullBufferSize];
  // end Fix bug
	CHAR8							*TempBuffer;
	UINT16							i = 0, j = 0;
	
  // Fix bug
  ZeroMem (ReadStrBufferData, sizeof (ReadStrBufferData));
  ZeroMem (BufferData, sizeof (BufferData));
  ZeroMem (WriteData, sizeof (WriteData));
  // end Fix bug
	Status = GetArg ();

	if (Argc < 3) {
    	Print (L"Error: less parameter - Please Input Correct CMD\n");
		Print (L"OemCmos -b [cmos area]: Backup CMOS\n");//備份standard cmos
		Print (L"OemCmos -r [coms area]: Write CMOS\n");//還原extended cmos
    	Status = EFI_INVALID_PARAMETER;
    	return Status;
	}

	if(StrCmp(Argv[1], L"-r") == 0){
		WriteFlag = 1;
		Print (L"WriteFlag\n");
	}
	else if(StrCmp(Argv[1], L"-b") == 0){
		BackupFlag = 1;
		Print (L"BackupFlag\n");
	}
	else{
    	Print (L"Commnad incorrect\n");
    	Status = EFI_INVALID_PARAMETER;
    	return Status;		
	}

	if(StrCmp(Argv[2], L"1") == 0){
		Cmos1Flag = 1;
	}
	else if(StrCmp(Argv[2], L"2") == 0){
		Cmos2Flag = 1;
	}
	else{
    	Print (L"Commnad incorrect\n");
    	Status = EFI_INVALID_PARAMETER;
    	return Status;		
	}
	
	
	TempBuffer = AllocatePool (FullBufferSize);
	if (TempBuffer == NULL) {
	  Print (L"TempBuffer: TempBuffer size (0x%x) too big.\n", FullBufferSize);
	  Status = EFI_OUT_OF_RESOURCES;
	  return Status;
	}
	ZeroMem (TempBuffer, FullBufferSize);
//這部份決定要讀cmos寫檔案，還是讀檔案寫cmos


	//Backup Start
	if(BackupFlag == 1){
		if(Cmos1Flag == 1){			
			CmosPort = 0x70;
			Status = ReadFileToBuffer (Cmos1FileName, &FileSize, &FileBuffer);
			if (EFI_ERROR (Status)){
				Print(L"Cmos1.txt - file didn't exist\n");
			}
		}
		else if(Cmos2Flag == 1){
			CmosPort = 0x72;
			Status = ReadFileToBuffer (Cmos2FileName, &FileSize, &FileBuffer);
			if (EFI_ERROR (Status)){
				Print(L"Cmos2.txt - file didn't exist\n");
			}			
		}

		for(i=0; i<128; i++){
			IoWrite8(CmosPort, (UINT8)i);
			BufferData[i] = (UINT32)IoRead8(CmosPort + 1);
		}//迴圈讀取cmos 128bytes

		for(i=0; i<128; i++){
			DigitsReverse(&BufferData[i], 2);
			HexToAscii(&BufferData[i], 2);
		}
		
		gBS->CopyMem(TempBuffer, BufferData, 128 * sizeof(UINT32));
		if(Cmos1Flag == 1)
			Status = WriteFileFromBuffer (Cmos1FileName, FullBufferSize, (TempBuffer));
		else
			Status = WriteFileFromBuffer (Cmos2FileName, FullBufferSize, (TempBuffer));
			
		Print (L"Backup Done : %r\n", Status);
		return Status;
	}


	// Write to CMOS Start
	if(WriteFlag == 1){
		if(Cmos1Flag == 1){			
			CmosPort = 0x70;
			Status = ReadFileToBuffer (Cmos1FileName, &FileSize, &FileBuffer);
			if (EFI_ERROR (Status)){
				Print(L"Cmos1.txt - file didn't exist, can't write to CMOS\n");
				return Status;
			}
		}
		else if(Cmos2Flag == 1){
			CmosPort = 0x72;
			Status = ReadFileToBuffer (Cmos2FileName, &FileSize, &FileBuffer);
			if (EFI_ERROR (Status)){
				Print(L"Cmos2.txt - file didn't exist, can't write to CMOS\n");
				return Status;
			}			
		}
		
    //warning: FileSize must not exceed the size of ReadStrBufferData.
    if (FileSize > sizeof (ReadStrBufferData)) {
      Print (L"FileSize (0x%x) exceeds ReadStrBufferData size (0x%x).\n",
             FileSize, sizeof (ReadStrBufferData));
      Status = EFI_BAD_BUFFER_SIZE;
      return Status;
    }
		gBS->CopyMem(ReadStrBufferData, FileBuffer, FileSize);

		i = 0;
		j = 0;
		for(i=0, j=0; i<FileSize; i++){
			if(ReadStrBufferData[i] == 0x20){

				continue;
			}
			AsciiStrHexToBytes((CHAR8 *)&ReadStrBufferData[i], 2 * sizeof (UINT8), &WriteData[j], sizeof (UINT8));
			j++;
			i += 2;
		}

		for(i=0; i<128; i++){
			IoWrite8(CmosPort, (UINT8)i);
			IoWrite8((CmosPort + 1), WriteData[i]);
		}
		
		Print (L"Write to CMOS Done : %r\n", Status);
	}
	
	return Status;
}
