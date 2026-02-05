#include "ff.h"			/* Basic definitions of FatFs */
#include "diskio.h"		/* Declarations FatFs MAI */
#include "Micro_SD.h"
#include "W25Q64.h"
/* Example: Mapping of physical drive number for each drive */

#define Micor_SD				0	
#define Flash_W25Qx			1/* Map MMC/SD card to physical drive 0 */
/*-----------------------------------------------------------------------*/
/* Get Drive Status                                                      */
/*-----------------------------------------------------------------------*/

DSTATUS disk_status (
	BYTE pdrv		/* Physical drive nmuber to identify the drive */
)
{					
	uint8_t  MID,RES=1;
	uint16_t DID;

		switch (pdrv) 
		{
			case Flash_W25Qx: 
											W25Q64_ReadID(&MID,&DID);
											if(MID== 0XEF  && DID == 0X4017)
											RES=0;
											break;
											
			
			case	Micor_SD	:		RES=0;		break;					
			default : 			break;					
		}

		return RES;
//	return 0;

}

/*-----------------------------------------------------------------------*/
/* Inidialize a Drive                                                    */
/*-----------------------------------------------------------------------*/

DSTATUS disk_initialize (
	BYTE pdrv				/* Physical drive nmuber to identify the drive */
)
{
	DSTATUS stat=1;
	int result;
	switch (pdrv) 
	{
		case Micor_SD :
											result = SDCard_Init();
											if(0==result)		{stat=0;}													
											break;							
												
		case Flash_W25Qx:
											W25Q64_Init();
											stat=0;
											break;	
		default : 				break;										
	 }													
	return stat;
}



/*-----------------------------------------------------------------------*/
/* Read Sector(s)                                                        */
/*-----------------------------------------------------------------------*/

DRESULT disk_read (
	BYTE pdrv,		/* Physical drive nmuber to identify the drive */
	BYTE *buff,		/* Data buffer to store read data */
	LBA_t sector,	/* Start sector in LBA */
	UINT count		/* Number of sectors to read */
)
{
	DRESULT res=RES_ERROR;
	uint8_t Result=1;
	switch (pdrv) 
	{

	case Micor_SD :
									Result=SD_ReadData(buff, sector, count);
									if(0==Result){res=RES_OK;}
									break;
				
	case Flash_W25Qx :
									W25Q64_ReadData(sector*512,buff,count*512);
									res=RES_OK;			
									break;
//									W25Q64_ReadData(sector*4096,buff,count*4096);
//									res=RES_OK;			
//									break;

	
	default : 			break;
	}
	return res;
}


/*-----------------------------------------------------------------------*/
/* Write Sector(s)                                                       */
/*-----------------------------------------------------------------------*/

#if FF_FS_READONLY == 0

DRESULT disk_write (
	BYTE pdrv,			/* Physical drive nmuber to identify the drive */
	const BYTE *buff,	/* Data to be written */
	LBA_t sector,		/* Start sector in LBA */
	UINT count			/* Number of sectors to write */
)
{
	DRESULT res=RES_PARERR;
	uint8_t Result;
	switch (pdrv) 
	{

	case Micor_SD :
									Result=SD_WriteData(buff, sector, count);
									if(Result==0) {res	= RES_OK;	}	
									break;
	
	case Flash_W25Qx:
{
	uint32_t start_addr = sector * 512;
	uint32_t total_bytes = count * 512;

	// 擦除对应的4KB扇区（先算出起始擦除地址对齐4K）
	uint32_t erase_start = start_addr & ~(4095);  // 4KB 对齐
	uint32_t erase_end = (start_addr + total_bytes + 4095) & ~(4095);

	for (uint32_t addr = erase_start; addr < erase_end; addr += 4096) {
		W25Q64_SectorErase(addr);
	}

	// 分页写入
	uint32_t written = 0;
	while (written < total_bytes) {
		uint32_t page_size = (total_bytes - written) > 256 ? 256 : (total_bytes - written);
		W25Q64_PageProgram(start_addr + written, buff + written, page_size);
		written += page_size;

//	W25Q64_SectorErase(sector*4096);
//	W25Q64_PageProgram(sector*4096, buff,count*4096);

	}

	res = RES_OK;


					}	break;

	default : 			break;
	}
	return res;
}

#endif


/*-----------------------------------------------------------------------*/
/* Miscellaneous Functions                                               */
/*-----------------------------------------------------------------------*/

DRESULT disk_ioctl (
	BYTE pdrv,		/* Physical drive nmuber (0..) */
	BYTE cmd,		/* Control code */
	void *buff		/* Buffer to send/receive control data */
)
{
	DRESULT res=RES_PARERR;

	switch (pdrv) 
	{
		case Micor_SD :	
										switch(cmd)
										{
											case GET_SECTOR_COUNT:
																						*(uint32_t*)buff=SD_GetSectorCount();
																						res=RES_OK;
																						break;		
											case GET_SECTOR_SIZE:
																						*(uint32_t*)buff=512;
																						res=RES_OK;
																						break;
											case GET_BLOCK_SIZE :
																						*(uint32_t*)buff=8;
																						res=RES_OK;
																						break;
											default :res=RES_PARERR;break;
										}												break;
			case Flash_W25Qx:
																						switch(cmd)
										{
											case GET_SECTOR_COUNT:
																						*(uint32_t*)buff=16384;//一共扇区数//2048//16384
																						res=RES_OK;
																						break;		
											case GET_SECTOR_SIZE:
																						*(uint32_t*)buff=512;//每个扇区的大小//4096//512
																						res=RES_OK;
																						break;
											case GET_BLOCK_SIZE :
																						*(uint32_t*)buff=8;//一个块8个扇区//1//8
																						res=RES_OK;
																						break;
											default :res=RES_PARERR; break;
										}												break;
			default :res=RES_PARERR; break;

	 }

	return res;
}
