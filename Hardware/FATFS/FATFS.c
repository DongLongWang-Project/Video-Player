#include "FATFS.h"

FATFS Fatfs_Device;
FIL Micro_SD;
DIR SD;
FILINFO Dir_File_Attribute;


FRESULT Fatfs_Format(BYTE pdrv, uint16_t Multiple)
{	
    if (Multiple < 4) Multiple = 4;  // LFN 需要更大缓冲区

    MKFS_PARM fs_opt = 
    {
        .fmt = FM_FAT32,   
        .n_fat = 1,        
        .align = 0,        
        .n_root = 0,       
        .au_size = 0       
    };
    BYTE Buff[512 * Multiple];
    char path[4];
    sprintf(path, "%d:", pdrv);
    
    f_mount(NULL, path, 0);
    FRESULT Format_Result = f_mkfs(path, &fs_opt, Buff, sizeof(Buff));
    if (Format_Result != FR_OK)
    {
        return Format_Result;
    }
    FRESULT Mount_Result = f_mount(&Fatfs_Device, path, 1);
    if (Mount_Result != FR_OK)
    {
        return Mount_Result;
    }
    return FR_OK;
}


FRESULT Fatfs_Init(BYTE pdrv)
{
	if(disk_initialize(pdrv) != 0)
	{
		return FR_NOT_READY;
	}
	char path[4];
  sprintf(path, "%d:", pdrv);   
	
	FRESULT Mount_Result=f_mount(&Fatfs_Device,path,1);
	if(Mount_Result!=FR_OK)
	{
		return Mount_Result;
	}
	return FR_OK;
}

FRESULT Fatfs_Write(FIL* fp, const TCHAR* path, BYTE mode,const void* buff,DataType Type,UINT Length,UINT *Count)
{
	FRESULT Open_result = f_open(fp, path, mode);
	if(Open_result != FR_OK)
	{
		f_close(fp);
		return Open_result;
	}
	UINT Write_Len = (Type == Bin) ? Length : strlen((const char*)buff);
	
	FRESULT Write_Result = f_write(fp, buff, Write_Len, Count);
	if(Write_Result != FR_OK) 
	{
		f_close(fp);
		return Write_Result;
	}
	f_close(fp);
	return FR_OK;
}

FRESULT Fatfs_Read(FIL* fp, const TCHAR* path, BYTE mode,FSIZE_t ofs,void* buff,DataType Type,UINT Length,UINT *Count)
{
	FRESULT Open_result = f_open(fp, path, mode);
	if(Open_result != FR_OK)
	{
		f_close(fp);
		return Open_result;
	}
	
	FRESULT MoveCursor_Result=f_lseek(fp,ofs);
	if(MoveCursor_Result != FR_OK)
	{
		f_close(fp);
		return MoveCursor_Result;
	}
	
	FRESULT Read_Result=f_read(fp,buff,Length,Count);
	if(Read_Result != FR_OK) 
	{
			f_close(fp);
			return Read_Result;
	}
	     
	if(Type == Text)
	{
		char *p	= (char*) buff;	
		if (*Count < Length)p[*Count] = '\0';    
		else p[Length - 1] = '\0';  
	}
	f_close(fp);
	return FR_OK; 
}

FRESULT Fatfs_ReadDir(uint16_t X,uint16_t Y,Font_Size *FontSize,DIR *dp,const TCHAR* path,FILINFO* fno)
{
	FRESULT OpenDir_Result=f_opendir(dp,path);
	if(OpenDir_Result != FR_OK)
	{
			f_closedir(dp);
			return OpenDir_Result;
	}
	uint16_t Color=BLACK;
	while(1)
	{
		FRESULT ReadDir_Result=f_readdir(dp,fno);
		if(ReadDir_Result !=FR_OK || fno->fname[0] ==0)
		{
			f_closedir(dp);
			break;	
		}
		
		if ((fno->fattrib & AM_DIR))Color=RED;
		else	Color=BLACK;
			//显示文件 fno->fname
			TFTLCD_Printf(X,Y,FontSize,Color,"%s",fno->fname);
			Y+=FontSize->Font_Height;
	}	
	f_closedir(dp);
	return FR_OK;
}

FRESULT Bulid_Dir(const TCHAR* path)
{
	FRESULT BulidDir_Result=f_mkdir(path);
	if(BulidDir_Result != FR_OK)return BulidDir_Result;
	return FR_OK;
}

FRESULT Delete_Fil_Dir(const TCHAR* path)
{
	FRESULT UnLink_Result=f_unlink (path);	
	if(UnLink_Result != FR_OK)return UnLink_Result;
	return FR_OK;	
}

FRESULT ReName_File_Dir(const TCHAR* path_old, const TCHAR* path_new)
{
	FRESULT Rename_result=f_rename (path_old,path_new);	/* 重命名/移动文件夹或目录 */
	if(Rename_result != FR_OK)return Rename_result;
	return FR_OK;	
}

FRESULT GetFilState(uint16_t X,uint16_t Y,Font_Size *FontSize,const TCHAR* path, FILINFO* fno)
{
	uint16_t Color=BLACK;
	FRESULT State=f_stat (path,fno);									/* 获取文件状态 */
	if(State != FR_OK)return State;
	if (fno->fattrib & AM_DIR)Color=RED;
	else Color=BLACK;
	//显示文件 fno->fname
		
	TFTLCD_Printf(X,Y,FontSize,Color,"%s",fno->fname);X+=8*FontSize->Font_Width;	
//	TFTLCD_Printf(X,Y,FontSize,Color,WHITE,"%d",fno->fdate);X+=8*(FontSize->Font_Width);
//	TFTLCD_Printf(X,Y,FontSize,Color,WHITE,"%d",fno->ftime);X+=8*(FontSize->Font_Width);
	TFTLCD_Printf(X,Y,FontSize,Color,"%d Byte",fno->fsize);
	return FR_OK;	
}

FRESULT Delete_BackCursor(FIL* fp,const TCHAR* path ,FSIZE_t ofs)
{
	FRESULT Open_result = f_open(fp, path, FA_WRITE | FA_READ);
	if(Open_result != FR_OK)
	{
		f_close(fp);		
		return Open_result;
	}
		
	FRESULT MoveCursor_Result=f_lseek(fp,ofs);
	if(MoveCursor_Result != FR_OK)
	{
		f_close(fp);
		return MoveCursor_Result;
	}
	FRESULT Truncate_Result=f_truncate(fp);
	if(Truncate_Result !=FR_OK) 
	{
		f_close(fp);
		return Truncate_Result;	
	}
	f_close(fp);
	return FR_OK; 
}
