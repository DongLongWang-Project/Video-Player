#ifndef __FATFS_H
#define __FATFS_H
#include "stm32f10x.h"                  // Device header
#include "TFTLCD.h"
#include "ff.h"			/* Basic definitions and declarations of API */
#include "diskio.h"		/* Declarations of MAI */
#include <stdio.h>
#include <string.h>
#include "TFTLCD.h"


extern FATFS Fatfs_Device;
extern FIL Micro_SD;
extern DIR SD;
extern FILINFO Dir_File_Attribute;

typedef enum {
	Bin=0,
	Text
}DataType;

extern  FATFS Fatfs_Device;
extern 	FIL Micro_SD;
extern 	DIR SD;
extern 	FILINFO Dir_File_Attribute;


FRESULT Fatfs_Format(BYTE pdrv,uint16_t Multiple);
FRESULT Fatfs_Init(BYTE pdrv);

FRESULT Fatfs_Write(FIL* fp, const TCHAR* path, BYTE mode,const void* buff,DataType Type, UINT Length, UINT *Count);
FRESULT Fatfs_Read(FIL* fp, const TCHAR* path, BYTE mode,FSIZE_t ofs, void* buff,DataType Type,UINT Length, UINT *Count);
FRESULT GetFilState(uint16_t X,uint16_t Y,Font_Size *FontSize,const TCHAR* path, FILINFO* fno);

FRESULT Fatfs_ReadDir(uint16_t X,uint16_t Y,Font_Size *FontSize,DIR *dp,const TCHAR* path,FILINFO* fno);
FRESULT Bulid_Dir(const TCHAR* path);
FRESULT Delete_Fil_Dir(const TCHAR* path);
FRESULT ReName_File_Dir(const TCHAR* path_old, const TCHAR* path_new);
FRESULT Delete_BackCursor(FIL* fp,const TCHAR* path ,FSIZE_t ofs);

#endif
