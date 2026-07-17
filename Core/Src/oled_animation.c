#include "oled_animation.h"
#include "cat_dance.h"
#include "i2c.h"
#include <string.h>

#define OLED_ADDRESS (0x3CU << 1)
#define OLED_WIDTH 128U
#define OLED_HEIGHT 64U
#define OLED_PAGES (OLED_HEIGHT / 8U)
#define OLED_COLUMN_OFFSET 2U

#define CAT_X ((OLED_WIDTH - CAT_DANCE_WIDTH) / 2U)
#define CAT_FRAME_RATE 30U
#define CAT_FRAME_PERIOD_MS (1000U / CAT_FRAME_RATE)
#define CAT_FRAME_REMAINDER_MS (1000U % CAT_FRAME_RATE)

static uint8_t frame;
static uint8_t frame_timing_remainder;
static uint32_t next_frame_tick;

static HAL_StatusTypeDef Command(uint8_t value)
{
  uint8_t packet[2] = {0x00, value};
  return HAL_I2C_Master_Transmit(&hi2c1, OLED_ADDRESS, packet, 2, 100);
}

static HAL_StatusTypeDef SetPageColumn(uint8_t page, uint8_t column)
{
  uint8_t physical_column = (uint8_t)(column + OLED_COLUMN_OFFSET);

  if (Command((uint8_t)(0xB0U + page)) != HAL_OK ||
      Command((uint8_t)(physical_column & 0x0FU)) != HAL_OK ||
      Command((uint8_t)(0x10U | (physical_column >> 4U))) != HAL_OK)
  {
    return HAL_ERROR;
  }

  return HAL_OK;
}

static HAL_StatusTypeDef ClearDisplay(void)
{
  uint8_t packet[OLED_WIDTH + 1U] = {0};
  uint8_t page;

  packet[0] = 0x40;

  for (page = 0; page < OLED_PAGES; ++page)
  {
    if (SetPageColumn(page, 0) != HAL_OK ||
        HAL_I2C_Master_Transmit(&hi2c1, OLED_ADDRESS, packet,
                                sizeof(packet), 100) != HAL_OK)
    {
      return HAL_ERROR;
    }
  }

  return HAL_OK;
}

static HAL_StatusTypeDef ShowFrame(const uint8_t *bitmap)
{
  uint8_t packet[CAT_DANCE_WIDTH + 1U];
  uint8_t page;

  packet[0] = 0x40;

  for (page = 0; page < OLED_PAGES; ++page)
  {
    memcpy(packet + 1U,
           bitmap + (uint16_t)page * CAT_DANCE_WIDTH,
           CAT_DANCE_WIDTH);

    if (SetPageColumn(page, CAT_X) != HAL_OK ||
        HAL_I2C_Master_Transmit(&hi2c1, OLED_ADDRESS, packet,
                                sizeof(packet), 100) != HAL_OK)
    {
      return HAL_ERROR;
    }
  }

  return HAL_OK;
}

static void ScheduleNextFrame(void)
{
  next_frame_tick += CAT_FRAME_PERIOD_MS;
  frame_timing_remainder =
      (uint8_t)(frame_timing_remainder + CAT_FRAME_REMAINDER_MS);

  if (frame_timing_remainder >= CAT_FRAME_RATE)
  {
    ++next_frame_tick;
    frame_timing_remainder =
        (uint8_t)(frame_timing_remainder - CAT_FRAME_RATE);
  }
}

HAL_StatusTypeDef OLED_AnimationInit(void)
{
  static const uint8_t init[] = {
    0xAE, 0x00, 0x10, 0x40, 0xB0, 0x81, 0xFF, 0xA1,
    0xA6, 0xA8, 0x3F, 0xC8, 0xD3, 0x00, 0xD5, 0x80,
    0xD8, 0x05, 0xD9, 0xF1, 0xDA, 0x12, 0xDB, 0x30,
    0x8D, 0x14, 0xAF
  };
  uint8_t i;

  HAL_Delay(100);

  if (HAL_I2C_IsDeviceReady(&hi2c1, OLED_ADDRESS, 3, 100) != HAL_OK)
  {
    return HAL_ERROR;
  }

  for (i = 0; i < sizeof(init); ++i)
  {
    if (Command(init[i]) != HAL_OK)
    {
      return HAL_ERROR;
    }
  }

  if (ClearDisplay() != HAL_OK ||
      ShowFrame(cat_dance_frames[0]) != HAL_OK)
  {
    return HAL_ERROR;
  }

  frame = 1;
  frame_timing_remainder = 0;
  next_frame_tick = HAL_GetTick();
  ScheduleNextFrame();

  return HAL_OK;
}

void OLED_AnimationFrame(void)
{
  uint32_t now = HAL_GetTick();

  if ((int32_t)(now - next_frame_tick) < 0)
  {
    return;
  }

  (void)ShowFrame(cat_dance_frames[frame]);

  ++frame;
  if (frame >= CAT_DANCE_FRAME_COUNT)
  {
    frame = 0;
  }

  ScheduleNextFrame();
}
