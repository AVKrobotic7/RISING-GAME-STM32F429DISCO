/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    user_diskio.c
 * @brief   Драйвер microSD через SPI4 (PE2=SCK, PE5=MISO, PE6=MOSI, PE4=CS)
 ******************************************************************************
 */
/* USER CODE END Header */

#ifdef USE_OBSOLETE_USER_CODE_SECTION_0
/* USER CODE BEGIN 0 */
/* USER CODE END 0 */
#endif

/* USER CODE BEGIN DECL */
#include <string.h>
#include "ff_gen_drv.h"
#include "main.h"

extern SPI_HandleTypeDef hspi4;
extern void DrawString_BigSPI(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color);
extern void LCD_FillRect_SPI5(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);

volatile const char *g_sd_diag_step = "IDLE";

#define SD_CS_LOW()   HAL_GPIO_WritePin(GPIOE, GPIO_PIN_4, GPIO_PIN_RESET)
#define SD_CS_HIGH()  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_4, GPIO_PIN_SET)

#define CMD0    (0U)
#define CMD1    (1U)
#define ACMD41  (0x80U + 41U)
#define CMD8    (8U)
#define CMD9    (9U)
#define CMD12   (12U)
#define CMD16   (16U)
#define CMD17   (17U)
#define CMD18   (18U)
#define CMD24   (24U)
#define CMD25   (25U)
#define CMD55   (55U)
#define CMD58   (58U)

#define CT_MMC    0x01U
#define CT_SD1    0x02U
#define CT_SD2    0x04U
#define CT_SDC    (CT_SD1 | CT_SD2)
#define CT_BLOCK  0x08U

static volatile DSTATUS Stat = STA_NOINIT;
static uint8_t CardType = 0;

DSTATUS USER_initialize (BYTE pdrv);
DSTATUS USER_status (BYTE pdrv);
DRESULT USER_read (BYTE pdrv, BYTE *buff, DWORD sector, UINT count);
#if _USE_WRITE == 1
DRESULT USER_write (BYTE pdrv, const BYTE *buff, DWORD sector, UINT count);
#endif
#if _USE_IOCTL == 1
DRESULT USER_ioctl (BYTE pdrv, BYTE cmd, void *buff);
#endif

static void SD_DebugPrintStep(const char *msg) {
    g_sd_diag_step = msg;
    LCD_FillRect_SPI5(40, 172, 276, 22, 0x0008);
    DrawString_BigSPI(42, 174, msg, 0x07FF, 0x0008);
}

static void SD_SetSpiSpeed(uint8_t slow) {
    __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_SPI4_CLK_ENABLE();

    __HAL_SPI_DISABLE(&hspi4);
    hspi4.Instance->CR1 &= ~(SPI_CR1_BR_Msk | SPI_CR1_DFF_Msk);
    hspi4.Instance->CR1 |= slow ? SPI_BAUDRATEPRESCALER_256 : SPI_BAUDRATEPRESCALER_16;
    __HAL_SPI_ENABLE(&hspi4);
}

static uint8_t SD_TxRxByte(uint8_t tx) {
    uint32_t timeout = 1500U;
    while (!(SPI4->SR & SPI_SR_TXE)) {
        if (--timeout == 0U) return 0xFF;
    }
    *(__IO uint8_t *)&SPI4->DR = tx;

    timeout = 1500U;
    while (!(SPI4->SR & SPI_SR_RXNE)) {
        if (--timeout == 0U) return 0xFF;
    }
    return *(__IO uint8_t *)&SPI4->DR;
}

static uint8_t SD_WaitReady(void) {
    for (uint16_t attempt = 0; attempt < 150U; attempt++) {
        if (SD_TxRxByte(0xFF) == 0xFF) return 1;
    }
    return 0;
}

static void SD_Deselect(void) {
    SD_CS_HIGH();
    SD_TxRxByte(0xFF);
}

static uint8_t SD_Select(void) {
    SD_CS_LOW();
    SD_TxRxByte(0xFF);
    if (SD_WaitReady()) return 1;
    SD_Deselect();
    return 0;
}

static uint8_t SD_RxDataBlock(uint8_t *buff, uint32_t btr) {
    uint8_t token = 0xFF;
    for (uint16_t attempt = 0; attempt < 1500U; attempt++) {
        token = SD_TxRxByte(0xFF);
        if (token != 0xFF) break;
    }
    if (token != 0xFE) return 0;

    for (uint32_t i = 0; i < btr; i++) {
        *(buff + i) = SD_TxRxByte(0xFF);
    }
    SD_TxRxByte(0xFF);
    SD_TxRxByte(0xFF);
    return 1;
}

#if _USE_WRITE == 1
static uint8_t SD_TxDataBlock(const uint8_t *buff, uint8_t token) {
    if (!SD_WaitReady()) return 0;
    SD_TxRxByte(token);
    if (token != 0xFD) {
        for (uint32_t i = 0; i < 512U; i++) {
            SD_TxRxByte(*(buff + i));
        }
        SD_TxRxByte(0xFF);
        SD_TxRxByte(0xFF);
        if ((SD_TxRxByte(0xFF) & 0x1FU) != 0x05U) return 0;
    }
    return 1;
}
#endif

static uint8_t SD_SendCmd(uint8_t cmd, uint32_t arg) {
    uint8_t n, res;

    if (cmd & 0x80U) {
        cmd &= 0x7FU;
        res = SD_SendCmd(CMD55, 0);
        if (res > 1) return res;
    }

    if (cmd != CMD12) {
        SD_Deselect();
        if (!SD_Select()) return 0xFF;
    }

    uint8_t crc = 0x01U;
    if (cmd == CMD0) crc = 0x95U;
    if (cmd == CMD8) crc = 0x87U;

    SD_TxRxByte((uint8_t)(0x40U | cmd));
    SD_TxRxByte((uint8_t)(arg >> 24));
    SD_TxRxByte((uint8_t)(arg >> 16));
    SD_TxRxByte((uint8_t)(arg >> 8));
    SD_TxRxByte((uint8_t)arg);
    SD_TxRxByte(crc);

    if (cmd == CMD12) SD_TxRxByte(0xFF);
    n = 10;
    do {
        res = SD_TxRxByte(0xFF);
    } while ((res & 0x80U) && --n);

    return res;
}
/* USER CODE END DECL */

Diskio_drvTypeDef USER_Driver =
{
  USER_initialize,
  USER_status,
  USER_read,
#if  _USE_WRITE == 1
  USER_write,
#endif
#if  _USE_IOCTL == 1
  USER_ioctl,
#endif
};

DSTATUS USER_initialize (BYTE pdrv)
{
  /* USER CODE BEGIN INIT */
    uint8_t n, ty = 0;
    uint8_t ocr0 = 0, ocr1 = 0, ocr2 = 0, ocr3 = 0;

    if (pdrv != 0) return STA_NOINIT;

    SD_DebugPrintStep("DRV 1: SPI4_INIT");
    SD_SetSpiSpeed(1);
    SD_CS_HIGH();
    for (n = 0; n < 10; n++) SD_TxRxByte(0xFF);

    SD_DebugPrintStep("DRV 2: SEND CMD0");
    if (SD_SendCmd(CMD0, 0) == 1) {
        SD_DebugPrintStep("DRV 3: SEND CMD8");
        if (SD_SendCmd(CMD8, 0x1AA) == 1) {
            ocr0 = SD_TxRxByte(0xFF);
            ocr1 = SD_TxRxByte(0xFF);
            ocr2 = SD_TxRxByte(0xFF);
            ocr3 = SD_TxRxByte(0xFF);
            (void)ocr1;
            if (ocr2 == 0x01U && ocr3 == 0xAAU) {
                SD_DebugPrintStep("DRV 4: ACMD41_V2");
                uint16_t retry = 150U;
                while (retry-- && SD_SendCmd(ACMD41, 1UL << 30));
                if (retry > 0 && SD_SendCmd(CMD58, 0) == 0) {
                    ocr0 = SD_TxRxByte(0xFF);
                    (void)SD_TxRxByte(0xFF);
                    (void)SD_TxRxByte(0xFF);
                    (void)SD_TxRxByte(0xFF);
                    ty = (ocr0 & 0x40U) ? (CT_SD2 | CT_BLOCK) : CT_SD2;
                }
            }
        } else {
            uint8_t cmd;
            uint16_t retry = 150U;
            SD_DebugPrintStep("DRV 4: ACMD41_V1");
            if (SD_SendCmd(ACMD41, 0) <= 1) {
                ty = CT_SD1; cmd = ACMD41;
            } else {
                ty = CT_MMC; cmd = CMD1;
            }
            while (retry-- && SD_SendCmd(cmd, 0));
            if (retry == 0 || SD_SendCmd(CMD16, 512) != 0) {
                ty = 0;
            }
        }
    }

    CardType = ty;
    SD_Deselect();

    if (ty) {
        SD_SetSpiSpeed(0);
        Stat &= ~STA_NOINIT;
        SD_DebugPrintStep("DRV 5: SD READY!");
    } else {
        Stat = STA_NOINIT;
        SD_DebugPrintStep("DRV 5: NO CARD!");
    }
    return Stat;
  /* USER CODE END INIT */
}

DSTATUS USER_status (BYTE pdrv)
{
  /* USER CODE BEGIN STATUS */
    if (pdrv != 0) return STA_NOINIT;
    return Stat;
  /* USER CODE END STATUS */
}

DRESULT USER_read (BYTE pdrv, BYTE *buff, DWORD sector, UINT count)
{
  /* USER CODE BEGIN READ */
    if (pdrv != 0 || !count) return RES_PARERR;
    if (Stat & STA_NOINIT) return RES_NOTRDY;

    if (!(CardType & CT_BLOCK)) sector *= 512;

    if (count == 1) {
        if ((SD_SendCmd(CMD17, sector) == 0) && SD_RxDataBlock(buff, 512)) {
            count = 0;
        }
    } else {
        if (SD_SendCmd(CMD18, sector) == 0) {
            do {
                if (!SD_RxDataBlock(buff, 512)) break;
                buff += 512;
            } while (--count);
            SD_SendCmd(CMD12, 0);
        }
    }
    SD_Deselect();
    return count ? RES_ERROR : RES_OK;
  /* USER CODE END READ */
}

#if _USE_WRITE == 1
DRESULT USER_write (BYTE pdrv, const BYTE *buff, DWORD sector, UINT count)
{
  /* USER CODE BEGIN WRITE */
    if (pdrv != 0 || !count) return RES_PARERR;
    if (Stat & STA_NOINIT) return RES_NOTRDY;

    if (!(CardType & CT_BLOCK)) sector *= 512;

    if (count == 1) {
        if ((SD_SendCmd(CMD24, sector) == 0) && SD_TxDataBlock(buff, 0xFE)) {
            count = 0;
        }
    } else {
        if (SD_SendCmd(CMD25, sector) == 0) {
            do {
                if (!SD_TxDataBlock(buff, 0xFC)) break;
                buff += 512;
            } while (--count);
            if (!SD_TxDataBlock(0, 0xFD)) count = 1;
        }
    }
    SD_Deselect();
    return count ? RES_ERROR : RES_OK;
  /* USER CODE END WRITE */
}
#endif

#if _USE_IOCTL == 1
DRESULT USER_ioctl (BYTE pdrv, BYTE cmd, void *buff)
{
  /* USER CODE BEGIN IOCTL */
    DRESULT res = RES_ERROR;

    if (pdrv != 0) return RES_PARERR;
    if (Stat & STA_NOINIT) return RES_NOTRDY;

    switch (cmd) {
        case CTRL_SYNC:
            if (SD_Select()) res = RES_OK;
            break;

        case GET_SECTOR_COUNT:
            *(DWORD *)buff = 32768UL;
            res = RES_OK;
            break;

        case GET_BLOCK_SIZE:
            *(DWORD *)buff = 128UL;
            res = RES_OK;
            break;

        default:
            res = RES_PARERR;
            break;
    }

    SD_Deselect();
    return res;
  /* USER CODE END IOCTL */
}
#endif
