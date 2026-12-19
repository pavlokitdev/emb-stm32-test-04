#include "ds18b20.h"
#include "main.h"

#include <stdio.h>

#define DS18B20_CMD_SKIP_ROM      0xCCU
#define DS18B20_CMD_CONVERT_T     0x44U
#define DS18B20_CMD_READ_SCRATCH  0xBEU

static void delay_us(uint32_t us)
{
  uint32_t cycles = us * (SystemCoreClock / 1000000U);
  uint32_t start = DWT->CYCCNT;

  while ((DWT->CYCCNT - start) < cycles)
  {
  }
}

static void ow_low(void)
{
  HAL_GPIO_WritePin(DS18B20_GPIO_Port, DS18B20_Pin, GPIO_PIN_RESET);
}

static void ow_release(void)
{
  HAL_GPIO_WritePin(DS18B20_GPIO_Port, DS18B20_Pin, GPIO_PIN_SET);
}

static uint8_t ow_read_pin(void)
{
  return (HAL_GPIO_ReadPin(DS18B20_GPIO_Port, DS18B20_Pin) == GPIO_PIN_SET) ? 1U : 0U;
}

static uint8_t ow_reset(void)
{
  uint8_t presence;

  ow_low();
  delay_us(480);
  ow_release();
  delay_us(70);
  presence = (ow_read_pin() == 0U) ? 1U : 0U;
  delay_us(410);

  return presence;
}

static void ow_write_bit(uint8_t bit)
{
  if (bit != 0U)
  {
    ow_low();
    delay_us(6);
    ow_release();
    delay_us(64);
  }
  else
  {
    ow_low();
    delay_us(60);
    ow_release();
    delay_us(10);
  }
}

static uint8_t ow_read_bit(void)
{
  uint8_t bit;

  ow_low();
  delay_us(6);
  ow_release();
  delay_us(9);
  bit = ow_read_pin();
  delay_us(55);

  return bit;
}

static void ow_write_byte(uint8_t value)
{
  for (uint8_t i = 0; i < 8U; i++)
  {
    ow_write_bit(value & 0x01U);
    value >>= 1;
  }
}

static uint8_t ow_read_byte(void)
{
  uint8_t value = 0;

  for (uint8_t i = 0; i < 8U; i++)
  {
    value >>= 1;
    if (ow_read_bit() != 0U)
    {
      value |= 0x80U;
    }
  }

  return value;
}

static uint8_t ow_crc8(const uint8_t *data, uint8_t len)
{
  uint8_t crc = 0;

  while (len-- != 0U)
  {
    uint8_t inbyte = *data++;

    for (uint8_t i = 0; i < 8U; i++)
    {
      uint8_t mix = (crc ^ inbyte) & 0x01U;
      crc >>= 1;
      if (mix != 0U)
      {
        crc ^= 0x8CU;
      }
      inbyte >>= 1;
    }
  }

  return crc;
}

void ds18b20_init(void)
{
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
  ow_release();
}

bool ds18b20_start_conversion(void)
{
  uint32_t primask = __get_PRIMASK();
  uint8_t present;

  __disable_irq();
  present = ow_reset();
  if (present != 0U)
  {
    ow_write_byte(DS18B20_CMD_SKIP_ROM);
    ow_write_byte(DS18B20_CMD_CONVERT_T);
  }
  __set_PRIMASK(primask);

  return present != 0U;
}

bool ds18b20_read_raw(int16_t *raw)
{
  uint8_t scratch[9];
  uint32_t primask;
  uint8_t present;

  if (raw == NULL)
  {
    return false;
  }

  primask = __get_PRIMASK();
  __disable_irq();
  present = ow_reset();
  if (present != 0U)
  {
    ow_write_byte(DS18B20_CMD_SKIP_ROM);
    ow_write_byte(DS18B20_CMD_READ_SCRATCH);
    for (uint8_t i = 0; i < 9U; i++)
    {
      scratch[i] = ow_read_byte();
    }
  }
  __set_PRIMASK(primask);

  if (present == 0U)
  {
    return false;
  }

  if (ow_crc8(scratch, 8) != scratch[8])
  {
    return false;
  }

  *raw = (int16_t)((scratch[1] << 8) | scratch[0]);
  return true;
}

void ds18b20_format_celsius(int16_t raw, char *buf, uint32_t buf_size)
{
  int32_t tenths = ((int32_t)raw * 10) / 16;
  uint8_t negative = 0;

  if (tenths < 0)
  {
    negative = 1;
    tenths = -tenths;
  }

  (void)snprintf(buf, buf_size, "%s%ld.%ld C",
                 negative ? "-" : "",
                 (long)(tenths / 10),
                 (long)(tenths % 10));
}
