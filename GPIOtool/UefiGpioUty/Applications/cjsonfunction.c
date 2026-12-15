#include  <cjsonfunction.h>

char *filename = "config/ShellGpioConf.json";   //[Allen_Dbg] 
char *ExFile = "config/GpioShowInfo.json";      //[Allen_Dbg] 

int GPIOReadPlatform(Common_Information *ptr_c, GPIO_Platform_Table *ptr_p)
{
	FILE *fp;
	long len = 0;
	char *data;
    
	fp = fopen(filename, "rb");
	if(fp == NULL)	return 1;
	
	fseek(fp, 0, SEEK_END);
	len = ftell(fp);
	data = malloc((len + 1) * sizeof(char*));
	fseek(fp, 0, SEEK_SET);	
	fread(data, 1, len, fp);
	fclose(fp);
	//printf("%s", data);
	
	cJSON *root, *json_table, *json_object, *json_array, *json_second_array;
	cJSON *json_string = NULL, *json_value = NULL;
    
	root = cJSON_Parse(data);  
    if (root == NULL)  
    {  
        printf("Error cJSON format - [%s]\n",cJSON_GetErrorPtr());
		return 1;
    }  
    else  
    {  
		Common_Information c;
		int TableSize, FamilySize, tempSize;
        GPIO_Platform_Table *p= NULL; //[Allen_Dbg] 
 
		
        json_string = cJSON_GetObjectItem( root , "GPIO_FORMAT_VERSION");  
		if(json_string == NULL){
			c.Table_Version = "Unknow Version";
		}
		else{
			c.Table_Version = json_string->valuestring;
			//printf("TABLE_VERSION = %s\r\n", json_string->valuestring);  
		}
       
		json_table = cJSON_GetObjectItem( root , "GPIO_FORMAT");
		if(json_table == NULL){
			printf("GPIO_FORMAT Error...\n");
			return 1;
		}
		TableSize = cJSON_GetArraySize(json_table);
		c.Table_Number = TableSize;
		//printf("TableSize = %d\n", TableSize);
		if(TableSize < 1)	return 1;
		
		//--Initial Memory--//
        //[Allen_Dbg VS2013 fail] GPIO_Platform_Table *p = malloc(TableSize * sizeof(GPIO_Platform_Table) );
        p = malloc(TableSize * sizeof(GPIO_Platform_Table) ); //[Allen_Dbg]
		if(p == NULL) { printf("Create point error...\r\n");	return 1;}
		for(int i = 0; i < TableSize; i++)
		{
			json_array = cJSON_GetArrayItem(json_table, i);
			if(json_array == NULL) {
				printf("cJSON Get_Array Error...\n");
				return 1;
			}
			json_second_array = cJSON_GetObjectItem( json_array , "PCH_FAMILY");
			if(json_second_array == NULL){
				printf("PCH_FAMILY Error...\n");
				return 1;
			}
			FamilySize = cJSON_GetArraySize(json_second_array);
			p[i].Family_Number = FamilySize;
			//printf("FamilySize = %d\n", FamilySize);
			if(FamilySize < 1)	return 1;
			p[i].Family_Name = malloc(FamilySize * sizeof(char *));
			if(p[i].Family_Name == NULL) {printf("Create point error...\r\n");	return 1;}	
			p[i].Family_Range = malloc(FamilySize * sizeof(UINT32*));
			if(p[i].Family_Range == NULL) {printf("Create point error...\r\n");	return 1;}	
			p[i].Family_DevID = malloc(FamilySize * sizeof(UINT32*));
			if(p[i].Family_DevID == NULL) {printf("Create point error...\r\n");	return 1;}	
			p[i].Family_DevID_Name = malloc(FamilySize * sizeof(char **));
			if(p[i].Family_DevID_Name == NULL) {printf("Create point error...\r\n");	return 1;}
			p[i].Family_Range_Number = malloc(FamilySize * sizeof(int));
			if(p[i].Family_Range_Number == NULL) {printf("Create point error...\r\n");	return 1;}	
			p[i].Family_DevID_Number = malloc(FamilySize * sizeof(int));
			if(p[i].Family_DevID_Number == NULL) {printf("Create point error...\r\n");	return 1;}	
			
			for(int j = 0; j < FamilySize; j++)
			{
				json_object = cJSON_GetArrayItem(json_second_array, j);
				//json_object = json_object->child;
				if(json_object == NULL) {
					printf("cJSON Get_Array Error...\n");
					return 1;
				}
				
				json_string = cJSON_GetObjectItem( json_object , "FAMILY_NAME");
				if(json_string != NULL){
					p[i].Family_Name[j] = json_string->valuestring;
					//printf("Family_Name = %s\n", p[i].Family_Name[j]);
				}
				
				json_string = cJSON_GetObjectItem( json_object , "FAMILY_RANGE");
				if(json_string != NULL){
					tempSize = cJSON_GetArraySize(json_string);
					p[i].Family_Range_Number[j] = tempSize;
					p[i].Family_Range[j] = malloc(tempSize * sizeof(UINT32));
					for(int k = 0; k < tempSize; k++)
					{
						json_value = cJSON_GetArrayItem(json_string, k);
						p[i].Family_Range[j][k] = strtoul(json_value->valuestring, NULL, 16);
						//printf("%X\t", p[i].Family_Range[j][k]);
					}
				}
				else{
					p[i].Family_Range[j] = NULL;
				}
				
				//printf("\nFamily_DevID = ");
				json_string = cJSON_GetObjectItem( json_object , "FAMILY_DEVID");
				if(json_string != NULL){
					tempSize = cJSON_GetArraySize(json_string);
					p[i].Family_DevID_Number[j] = tempSize;
					p[i].Family_DevID[j] = malloc(tempSize * sizeof(UINT32));
					for(int k = 0; k < tempSize; k++)
					{
						json_value = cJSON_GetArrayItem(json_string, k);
						p[i].Family_DevID[j][k] = strtoul(json_value->valuestring, NULL, 16);
						//printf("%X\t", p[i].Family_DevID[j][k]);
					}
				}
				else{
					p[i].Family_DevID[j] = NULL;
				}
				
				json_string = cJSON_GetObjectItem( json_object , "FAMILY_DEVID_NAME");
				if(json_string != NULL){
					tempSize = cJSON_GetArraySize(json_string);
					p[i].Family_DevID_Name[j] = malloc(tempSize * sizeof(char *));
					for(int k = 0; k < tempSize; k++)
					{
						json_value = cJSON_GetArrayItem(json_string, k);
						p[i].Family_DevID_Name[j][k] = json_value->valuestring;
					}
				}
				else{
					p[i].Family_DevID_Name[j] = NULL;
				}
			}
		}
		
		//--Initial Table--//
		for(int i = 0; i < TableSize; i++)
		{
			json_array = cJSON_GetArrayItem(json_table, i);
			if(json_array == NULL) {
				printf("cJSON Get_Array Error...\n");
				return 1;
			}
			
			json_value = cJSON_GetObjectItem( json_array , "GPIO_Bus");
			if(json_value == NULL) {printf("GPIO_Bus Error...\n"); return 1;}
			p[i].GPIO_Bus = json_value->valueint;
			
			json_value = cJSON_GetObjectItem( json_array , "GPIO_Device");
			if(json_value == NULL) {printf("GPIO_Device Error...\n"); return 1;}
			p[i].GPIO_Device = json_value->valueint;
			
			json_value = cJSON_GetObjectItem( json_array , "GPIO_Function");
			if(json_value == NULL) {printf("GPIO_Function Error...\n"); return 1;}
			p[i].GPIO_Function = json_value->valueint;
				
			json_string = cJSON_GetObjectItem( json_array , "PCH_PCR_BASE_ADDRESS");
			if(json_string == NULL){
				p[i].PCH_PCR_BaseAddress = NULL;
			}
			else{
				p[i].PCH_PCR_BaseAddress = strtoul(json_string->valuestring, NULL, 16);
			}
				
			json_string = cJSON_GetObjectItem( json_array , "PORT_GPIOBASE");
			if(json_string == NULL){
				p[i].IO_GPIOBASE = NULL;
			}
			else{
				p[i].IO_GPIOBASE = strtoul(json_string->valuestring, NULL, 16);
			}

			// Jack_C004 +
			json_string = cJSON_GetObjectItem( json_array , "AMD_GPIO_BASE_ADDRESS");
			if(json_string == NULL){
				p[i].AMD_GPIO_BaseAddress = NULL;
			}
			else{
				p[i].AMD_GPIO_BaseAddress = strtoul(json_string->valuestring, NULL, 16);
			}
			// Jack_C004 -
			//printf("%d, %d, %d, %X, %X\n", p[i].GPIO_Bus, p[i].GPIO_Device, p[i].GPIO_Function, p[i].PCH_PCR_BaseAddress, p[i].IO_GPIOBASE);
		}
		memcpy(ptr_p, p, TableSize * sizeof(GPIO_Platform_Table));
		memcpy(ptr_c, &c, sizeof(Common_Information));
		free(p);
	}

	//會使x99卡當
	//Release
	//cJSON_Delete(json);
	//cJSON_Delete(json_table);
	//cJSON_Delete(json_string);
	//cJSON_Delete(json_value);
	return 0;
}

int GPIOReadGroup(GPIO_Group_Attribute *ptr_g, int TableNumber)
{
	FILE *fp;
	long len = 0;
	char *data;
	fp = fopen(filename, "rb");
	if(fp == NULL)	return 1;
	
	fseek(fp, 0, SEEK_END);
	len = ftell(fp);
	data = malloc((len + 1) * sizeof(char*));
	fseek(fp, 0, SEEK_SET);	
	fread(data, 1, len, fp);
	fclose(fp);
	
	
	cJSON *root, *json_table, *json_object, *json_array, *json_second_array;
	cJSON *json_string = NULL, *json_value = NULL;
	root = cJSON_Parse(data);  
    if (root == NULL)  
    {  
        printf("Error cJSON format - [%s]\n\n",cJSON_GetErrorPtr());
		return 1;
    }  
    else  
    {  
		GPIO_Group_Attribute g;
		int	flag = 0; // 0 = MMIO, 1 = Port IO
		int	GroupSize;
		
		json_table = cJSON_GetObjectItem( root , "GPIO_FORMAT");
		if(json_table == NULL){
			printf("GPIO_FORMAT Error...\n");
			return 1;
		}
		
		json_array = cJSON_GetArrayItem(json_table, TableNumber);
		json_value = cJSON_GetObjectItem( json_array , "PORT_GPIOBASE");
		if(json_value != NULL){
			flag = 1;
		}
		// Jack_C004_mask +
		/*
		else{
			flag = 0;
		}
		*/
		// Jack_C004_mask -
		// Jack_C004 +
		else{
			json_value = cJSON_GetObjectItem( json_array , "PCH_PCR_BASE_ADDRESS");
			if(json_value != NULL){
				flag = 0;
			}
			else{
				flag = 2;
			}
		}
		// Jack_C004 -
		
		json_second_array = cJSON_GetObjectItem( json_array , "GROUP_SET");
		GroupSize = cJSON_GetArraySize(json_second_array);
		if(GroupSize < 1)	return 1;
		g.Group_Size = GroupSize;
		g.Group_Name = malloc(GroupSize * sizeof(char*));																																																																																																																																																																																											
		g.Group_Count = malloc(GroupSize * sizeof(int));
		g.Group_Community = malloc(GroupSize * sizeof(int));
		g.Group_PADCFG = malloc(GroupSize * sizeof(int));
		g.NextPADCFG = malloc(GroupSize * sizeof(int));
		// Jack_C004 +
		g.IOMUX_Group_PADCFG = malloc(GroupSize * sizeof(int));
		g.IOMUX_NextPADCFG = malloc(GroupSize * sizeof(int));
		// Jack_C004 -
		
		if(flag == 0)		//MMIO
		{
			//printf("MMIO Mode......\r\n");
			json_object = cJSON_GetObjectItem( json_array , "PAD_SHIFT");
			json_value = cJSON_GetObjectItem( json_object , "mode");
			g.PADSHF.ModeSHF = json_value->valueint;
			json_value = cJSON_GetObjectItem( json_object , "RxDisable");
			g.PADSHF.RxDisableSHF = json_value->valueint;
			json_value = cJSON_GetObjectItem( json_object , "TxDisable");
			g.PADSHF.TxDisableSHF = json_value->valueint;
			json_value = cJSON_GetObjectItem( json_object , "RXSTS");
			g.PADSHF.RxStatusSHF = json_value->valueint;
			json_value = cJSON_GetObjectItem( json_object , "TXSTS");
			g.PADSHF.TxStatusSHF = json_value->valueint;
			//printf("ModeSHF = %d, RxDisableSHF = %d, TxDisableSHF = %d, RxStatusSHF = %d, TxStatusSHF = %d\r\n",
			//		g.PADSHF.ModeSHF, g.PADSHF.RxDisableSHF, g.PADSHF.TxDisableSHF, g.PADSHF.RxStatusSHF, g.PADSHF.TxStatusSHF);
			for(int i = 0; i < GroupSize; i++)
			{
				json_object = cJSON_GetArrayItem( json_second_array , i );
				json_string = cJSON_GetObjectItem( json_object , "GROUP_NAME");
				if(json_string == NULL){
					g.Group_Name[i] = "";
				}
				else{
					g.Group_Name[i] = json_string->valuestring;
				}
				
				json_value = cJSON_GetObjectItem( json_object , "GROUP_COUNT");
				if(json_value == NULL){
					g.Group_Count[i] = 0;
				}
				else{
					g.Group_Count[i] = json_value->valueint;
				}
				
				json_value = cJSON_GetObjectItem( json_object , "GROUP_COMMUNITY");
				if(json_value == NULL){
					g.Group_Community[i] = 0;
				}
				else{
					if(json_value->valueint != 0)
						g.Group_Community[i] = json_value->valueint;
					else
						g.Group_Community[i] = strtoul(json_value->valuestring, NULL, 16);
				}
			
				json_value = cJSON_GetObjectItem( json_object , "GROUP_PADCFG");
				if(json_value == NULL){
					g.Group_PADCFG[i] = 0;
				}
				else{
					if(json_value->valueint != 0)
						g.Group_PADCFG[i] = json_value->valueint;
					else
						g.Group_PADCFG[i] = strtoul(json_value->valuestring, NULL, 16);
				}
				
				json_value = cJSON_GetObjectItem( json_object , "GROUP_NEXTPADCFG");
				if(json_value == NULL){
					g.NextPADCFG[i] = 0;
				}
				else{
					if(json_value->valueint != 0)
						g.NextPADCFG[i] = json_value->valueint;
					else
						g.NextPADCFG[i] = strtoul(json_value->valuestring, NULL, 16);
				}
			}
			// Jack_C004 +
			g.IOMUX_Group_PADCFG = NULL;
			g.IOMUX_NextPADCFG = NULL;
			// Jack_C004 -
			
		}
		// Jack_C004_mask else		 				//IO Mapping
		// Jack_C004 +
		if(flag == 1)		 				//IO Mapping
		// Jack_C004 -
		{
			//printf("I/O Mode......\r\n");
			for(int i = 0; i < GroupSize; i++)
			{
				json_object = cJSON_GetArrayItem( json_second_array , i );
				json_string = cJSON_GetObjectItem( json_object , "GROUP_NAME");
				if(json_string == NULL){
					g.Group_Name[i] = "";
				}
				else{
					g.Group_Name[i] = json_string->valuestring;
				}
				
				json_value = cJSON_GetObjectItem( json_object , "GROUP_COUNT");
				if(json_value == NULL){
					g.Group_Count[i] = 0;
				}
				else{
					g.Group_Count[i] = json_value->valueint;
				}
				
				json_value = cJSON_GetObjectItem( json_object , "GPIO_USE_SEL");
				if(json_value == NULL){
					g.Group_Community[i] = 0;
				}
				else{
					if(json_value->valueint != 0)
						g.Group_Community[i] = json_value->valueint;
					else
						g.Group_Community[i] = strtoul(json_value->valuestring, NULL, 16);
				}
			
				json_value = cJSON_GetObjectItem( json_object , "GP_IO_SEL");
				if(json_value == NULL){
					g.Group_PADCFG[i] = 0;
				}
				else{
					if(json_value->valueint != 0)
						g.Group_PADCFG[i] = json_value->valueint;
					else
						g.Group_PADCFG[i] = strtoul(json_value->valuestring, NULL, 16);
				}
				
				json_value = cJSON_GetObjectItem( json_object , "GP_LVL");
				if(json_value == NULL){
					g.NextPADCFG[i] = 0;
				}
				else{
					if(json_value->valueint != 0)
						g.NextPADCFG[i] = json_value->valueint;
					else
						g.NextPADCFG[i] = strtoul(json_value->valuestring, NULL, 16);
				}
			}
			// Jack_C004 +
			g.IOMUX_Group_PADCFG = NULL;
			g.IOMUX_NextPADCFG = NULL;
			// Jack_C004 -
			g.PADSHF.ModeSHF = NULL;
			g.PADSHF.RxDisableSHF = NULL;
			g.PADSHF.TxDisableSHF = NULL;
			g.PADSHF.RxStatusSHF = NULL;
			g.PADSHF.TxStatusSHF = NULL;
		}
		// Jack_C004 +
			if(flag == 2)		//AMD_MMIO
		{
			//printf("AMD_MMIO Mode......\r\n");
			json_object = cJSON_GetObjectItem( json_array , "PAD_SHIFT");
			json_value = cJSON_GetObjectItem( json_object , "mode");
			g.PADSHF.ModeSHF = json_value->valueint;
			json_value = cJSON_GetObjectItem( json_object , "RxDisable");
			g.PADSHF.RxDisableSHF = json_value->valueint;
			json_value = cJSON_GetObjectItem( json_object , "TxDisable");
			g.PADSHF.TxDisableSHF = json_value->valueint;
			json_value = cJSON_GetObjectItem( json_object , "RXSTS");
			g.PADSHF.RxStatusSHF = json_value->valueint;
			json_value = cJSON_GetObjectItem( json_object , "TXSTS");
			g.PADSHF.TxStatusSHF = json_value->valueint;
			//printf("ModeSHF = %d, RxDisableSHF = %d, TxDisableSHF = %d, RxStatusSHF = %d, TxStatusSHF = %d\r\n",
			//		g.PADSHF.ModeSHF, g.PADSHF.RxDisableSHF, g.PADSHF.TxDisableSHF, g.PADSHF.RxStatusSHF, g.PADSHF.TxStatusSHF);
			for(int i = 0; i < GroupSize; i++)
			{
				json_object = cJSON_GetArrayItem( json_second_array , i );
				json_string = cJSON_GetObjectItem( json_object , "GROUP_NAME");
				if(json_string == NULL){
					g.Group_Name[i] = "";
				}
				else{
					g.Group_Name[i] = json_string->valuestring;
				}
				
				json_value = cJSON_GetObjectItem( json_object , "GROUP_COUNT");
				if(json_value == NULL){
					g.Group_Count[i] = 0;
				}
				else{
					g.Group_Count[i] = json_value->valueint;
				}
				
				json_value = cJSON_GetObjectItem( json_object , "GROUP_COMMUNITY");
				if(json_value == NULL){
					g.Group_Community[i] = 0;
				}
				else{
					if(json_value->valueint != 0)
						g.Group_Community[i] = json_value->valueint;
					else
						g.Group_Community[i] = strtoul(json_value->valuestring, NULL, 16);
				}
			
				json_value = cJSON_GetObjectItem( json_object , "GROUP_PADCFG");
				if(json_value == NULL){
					g.Group_PADCFG[i] = 0;
				}
				else{
					if(json_value->valueint != 0)
						g.Group_PADCFG[i] = json_value->valueint;
					else
						g.Group_PADCFG[i] = strtoul(json_value->valuestring, NULL, 16);
				}
				
				json_value = cJSON_GetObjectItem( json_object , "GROUP_NEXTPADCFG");
				if(json_value == NULL){
					g.NextPADCFG[i] = 0;
				}
				else{
					if(json_value->valueint != 0)
						g.NextPADCFG[i] = json_value->valueint;
					else
						g.NextPADCFG[i] = strtoul(json_value->valuestring, NULL, 16);
				}

				json_value = cJSON_GetObjectItem( json_object , "IOMUX_PADCFG");
				if(json_value == NULL){
					g.IOMUX_Group_PADCFG[i] = 0;
				}
				else{
					if(json_value->valueint != 0)
						g.IOMUX_Group_PADCFG[i] = json_value->valueint;
					else
						g.IOMUX_Group_PADCFG[i] = strtoul(json_value->valuestring, NULL, 16);
				}

				json_value = cJSON_GetObjectItem( json_object , "IOMUX_NEXTPADCDF");
				if(json_value == NULL){
					g.IOMUX_NextPADCFG[i] = 0;
				}
				else{
					if(json_value->valueint != 0)
						g.IOMUX_NextPADCFG[i] = json_value->valueint;
					else
						g.IOMUX_NextPADCFG[i] = strtoul(json_value->valuestring, NULL, 16);
				}
			}
		}
		// Jack_C004 -
		memcpy(ptr_g, &g, sizeof(GPIO_Group_Attribute));
	}
	
	//Release
	//cJSON_Delete(json);
	//cJSON_Delete(json_table);
	//cJSON_Delete(json_string);
	//cJSON_Delete(json_value);
	//cJSON_Delete(json_array);
	return 0;
}

int GPIOReadPin(PAD_Description *ptr_pin, int TableNumber, int CheckPinNumber)
{
	FILE *fp;
	long len = 0;
	char *data;
	fp = fopen(ExFile, "rb");
	if(fp == NULL)	return 1;
	
	fseek(fp, 0, SEEK_END);
	len = ftell(fp);
	data = malloc((len + 1) * sizeof(char*));
	fseek(fp, 0, SEEK_SET);	
	fread(data, 1, len, fp);
	fclose(fp);
	
	cJSON *json, *json_table , *json_value, *json_string, *json_array;
	json = cJSON_Parse(data);  
    if (json == NULL)  
    {  
        printf("Error cJSON format - [%s]\n\n",cJSON_GetErrorPtr());
		return 1;
    }  
    else  
    { 
		PAD_Description *pin;
		int	pinInfoNumber, temp;
		json_array = cJSON_GetObjectItem( json , "GPIO_INFORMATION");
		if(json_array == NULL){
			printf("Table Error...\n");
			return 1;
		}
		
		//printf("TableNumber = %d", TableNumber);
		json_table = cJSON_GetArrayItem(json_array, TableNumber);
		if(json_table == NULL) {
			printf("Table Error...\n");
			return 1;
		};
		pinInfoNumber = cJSON_GetArraySize(json_table);
		//printf("pinInfoNumber = %d, CheckPinNumber = %d\r\n", pinInfoNumber, CheckPinNumber);
		//if(CheckPinNumber != pinInfoNumber) return 1;	//wrong Table
		
		pin = malloc(CheckPinNumber * sizeof(PAD_Description));
		if(pin == NULL) { printf("Create point error...\r\n");	return 1;}
		for(int i = 0; i < CheckPinNumber; i++)
		{
			pin[i].GPIO_Display = malloc(MAX_DISPLAY_LINE * sizeof(char*));
			if(pin[i].GPIO_Display == NULL) { printf("Create point error...\r\n");	return 1;}
			pin[i].GPIO_Value = malloc(MAX_DISPLAY_LINE * sizeof(char*));
			if(pin[i].GPIO_Value == NULL) { printf("Create point error...\r\n");	return 1;}
			for(int j = 0; j < MAX_DISPLAY_LINE; j++)
			{
				pin[i].GPIO_Display[j] = NULL;
				pin[i].GPIO_Value[j] = NULL;
			}
		}
		
		for(int i = 0; i < pinInfoNumber; i++)
		{
			json_array = cJSON_GetArrayItem(json_table, i);
			temp = 0;
			json_array = json_array->child;
			while(json_array != NULL){
				pin[i].GPIO_Display[temp] = json_array->string;
				pin[i].GPIO_Value[temp] = json_array->valuestring;
				if(json_array->next == NULL){
					break;
				}
				json_array = json_array->next;
				temp++;
			}
			pin[i].Descript_Number = temp - 1;
			/*json_string = cJSON_GetObjectItem( json_array , "name"); 
			pin[i].GPIO_Name = json_string->valuestring;
			json_string = cJSON_GetObjectItem( json_array , "func0"); 
			pin[i].GPIO_Func0 = json_string->valuestring;
			json_string = cJSON_GetObjectItem( json_array , "func1"); 
			pin[i].GPIO_Func1 = json_string->valuestring;
			json_string = cJSON_GetObjectItem( json_array , "func2"); 
			pin[i].GPIO_Func2 = json_string->valuestring;
			json_string = cJSON_GetObjectItem( json_array , "func3"); 
			pin[i].GPIO_Func3 = json_string->valuestring;
			json_string = cJSON_GetObjectItem( json_array , "func4"); 
			pin[i].GPIO_Func4 = json_string->valuestring;
			json_string = cJSON_GetObjectItem( json_array , "func5"); 
			pin[i].GPIO_Func5 = json_string->valuestring;*/
			
			//printf("%s, %s, %s, %s\n", pin[i].GPIO_Name, pin[i].GPIO_Func0, pin[i].GPIO_Func1, pin[i].GPIO_Func2);
		}
		memcpy(ptr_pin, pin, pinInfoNumber * sizeof(PAD_Description));
	}
	//Release
	//cJSON_Delete(json);
	//cJSON_Delete(json_table);
	//cJSON_Delete(json_string);
	//cJSON_Delete(json_array);
	//cJSON_Delete(json_value);
	return 0;
}

// Jack_C004_mask int DumpcJsonFile_Write(char *outputFile, Common_Information c, GPIO_PAD_Information *pin, PAD_Description *info, int pinNumber, int showInfoFlag)
// Jack_C004 +
int DumpcJsonFile_Write(char *outputFile, GPIO_Platform_Table ptr_p, Common_Information c, GPIO_PAD_Information *pin, PAD_Description *info, int pinNumber, int showInfoFlag)
// Jack_C004 -
{
	cJSON *root, *json_array, *json_object, *json_object2;
	cJSON *json_string = NULL, *json_value = NULL;
	
	root = cJSON_CreateObject();
	if(NULL == root){
		return 1;
	}
	
	cJSON_AddStringToObject(root, "GPIO_FORMAT_VERSION", c.Table_Version);
	cJSON_AddStringToObject(root, "PRODUCT_NAME", c.Product_Name);
	char *str = "";
	sprintf(str, "0x%X", c.PCH_Device_ID);	//int to string
	//printf("%s\n", str);
	cJSON_AddStringToObject(root, "PCH_DEVICE_ID", str);
	
	
	json_array = cJSON_CreateArray();
	cJSON_AddItemToObject(root, "GPIO_INFORMATION", json_array); 
	for(int i = 0; i < pinNumber; i++)
	{
		json_object = cJSON_CreateObject();
		cJSON_AddItemToArray(json_array, json_object);
		if(showInfoFlag == 1){
			for(int	j = 0; j < info[i].Descript_Number; j++)
			{
				//printf("GPIO_Display = %s, GPIO_Value = %s\n", info[i].GPIO_Display[j], info[i].GPIO_Value[j]);
				if(info[i].GPIO_Display[j] == NULL) break;
				cJSON_AddStringToObject(json_object, info[i].GPIO_Display[j], info[i].GPIO_Value[j]);
			}	
		}
		
		json_object2 = cJSON_CreateObject();
		cJSON_AddItemToObject(json_object, "GPIO_VALUE", json_object2);
		cJSON_AddNumberToObject(json_object2, "PinMode", pin[i].GPIO_Mode); 
		cJSON_AddNumberToObject(json_object2, "TXDisable", pin[i].GPIO_TxDisable); 
		cJSON_AddNumberToObject(json_object2, "RXDisable", pin[i].GPIO_RxDisable); 
		cJSON_AddNumberToObject(json_object2, "TXStatus", pin[i].GPIO_TXSTS); 
		cJSON_AddNumberToObject(json_object2, "RXStatus", pin[i].GPIO_RXSTS);
	}
	
	FILE *Fout;
	Fout = fopen(outputFile,"w+t");
	if(Fout == NULL) {
		printf("Fail To Open File The outputFile!!\n");
		return 1;
	}
	
	char *p = cJSON_Print(root);
	if(NULL == p)
	{
 		cJSON_Delete(root);
		return 1;
	}
   fprintf(Fout, p);
   fclose(Fout);
   return 0;
}

// Jack_C004_mask int DumpcJsonFile_Read(char *inputFile, Common_Information c, GPIO_PAD_Information *ptr_pin, PAD_Description *ptr_info)
// Jack_C004 +
int DumpcJsonFile_Read(char *inputFile, GPIO_Platform_Table ptr_p, Common_Information c, GPIO_PAD_Information *ptr_pin, PAD_Description *ptr_info)
// Jack_C004 -
{
	FILE *fp;
	long len = 0;
	char *data;
	fp = fopen(inputFile, "rb");
	if(fp == NULL)	return 1;
	fseek(fp, 0, SEEK_END);
	len = ftell(fp);
	data = malloc((len + 1) * sizeof(char*));
	fseek(fp, 0, SEEK_SET);	
	fread(data, 1, len, fp);
	//printf("%s\n", data);
	fclose(fp);
	
	cJSON *json, *json_table , *json_value, *json_string, *json_array;
	json = cJSON_Parse(data);  
    if (json == NULL)  
    {  
        printf("Error cJSON format - [%s]\n\n",cJSON_GetErrorPtr());
		return 1;
    }  
    else  
    {
		json_string = cJSON_GetObjectItem( json , "PRODUCT_NAME");
		if(json_string == NULL) {
				printf("GetObjectItem Error...\n");
				return 1;
		}
		
		if(strcmp(json_string->valuestring, c.Product_Name) != 0){
			printf("json_string = %s, Product_Name = %s\n", json_string->valuestring, c.Product_Name );
			printf("Product_Name not the same!!\n");
			return 1;
		}

		json_array = cJSON_GetObjectItem( json , "GPIO_INFORMATION");
		if(json_array == NULL) {
			printf("GetObjectItem Error...\n");
			return 1;
		}
		GPIO_PAD_Information *pin;
		int	pinNumber = 0;
		pinNumber = cJSON_GetArraySize(json_array);
		pin = malloc(pinNumber * sizeof(GPIO_PAD_Information));
		
		for(int i = 0; i < pinNumber; i++)
		{
			json_table = cJSON_GetArrayItem(json_array, i);
			json_table = cJSON_GetObjectItem( json_table , "GPIO_VALUE");
			if(json_table != NULL){
				json_value = cJSON_GetObjectItem( json_table , "PinMode");
				pin[i].GPIO_Mode = json_value->valueint;
				json_value = cJSON_GetObjectItem( json_table , "TXDisable");
				pin[i].GPIO_TxDisable = json_value->valueint;
				json_value = cJSON_GetObjectItem( json_table , "RXDisable");
				pin[i].GPIO_RxDisable = json_value->valueint;
				json_value = cJSON_GetObjectItem( json_table , "TXSTS");
				pin[i].GPIO_TXSTS = json_value->valueint;
				json_value = cJSON_GetObjectItem( json_table , "RXSTS");
				pin[i].GPIO_RXSTS = json_value->valueint;
			}
		}
		
		//----------------------------------------------------------------//
		/*json_table = cJSON_GetObjectItem( json , "GPIO_INFORMATION");
		if(json_table == NULL){
			printf("GPIO_INFORMATION Error...\n");
			return 1;
		}
		else{
			PAD_Description *info;
			int	pinInfoNumber, temp;
			pinInfoNumber = cJSON_GetArraySize(json_table);
			//printf("pinInfoNumber = %d, CheckPinNumber = %d\r\n", pinInfoNumber, CheckPinNumber);
			//if(CheckPinNumber != pinInfoNumber) return 1;	//wrong Table
			
			info = malloc(pinInfoNumber * sizeof(PAD_Description));
			if(info == NULL) { printf("Create point error...\r\n");	return 1;}
			for(int i = 0; i < pinInfoNumber; i++)
			{
				info[i].GPIO_Display = malloc(MAX_DISPLAY_LINE * sizeof(char*));
				if(info[i].GPIO_Display == NULL) { printf("Create point error...\r\n");	return 1;}
				info[i].GPIO_Value = malloc(MAX_DISPLAY_LINE * sizeof(char*));
				if(info[i].GPIO_Value == NULL) { printf("Create point error...\r\n");	return 1;}
				for(int j = 0; j < MAX_DISPLAY_LINE; j++)
				{
					info[i].GPIO_Display[j] = NULL;
					info[i].GPIO_Value[j] = NULL;
				}
			}
			
			for(int i = 0; i < pinInfoNumber; i++)
			{
				json_array = cJSON_GetArrayItem(json_table, i);
				temp = 0;
				json_array = json_array->child;
				while(json_array != NULL){
					info[i].GPIO_Display[temp] = json_array->string;
					info[i].GPIO_Value[temp] = json_array->valuestring;
					if(json_array->next == NULL){
						break;
					}
					json_array = json_array->next;
					temp++;
				}
				info[i].Descript_Number = temp - 1;
			}
			memcpy(ptr_info, info, pinInfoNumber * sizeof(PAD_Description));
		}*/
		memcpy(ptr_pin, pin, pinNumber * sizeof(GPIO_PAD_Information));
	}
	//Release
	//cJSON_Delete(json);
	//cJSON_Delete(json_table);
	//cJSON_Delete(json_string);
	//cJSON_Delete(json_array);
	//cJSON_Delete(json_value);
	return 0;
}