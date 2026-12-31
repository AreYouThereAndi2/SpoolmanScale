#include "hardware/speaker.h"

#include <Arduino.h>
#include <driver/gpio.h>
#include <driver/i2s_std.h>
#include <esp_heap_caps.h>

#include "hardware/pins.h"
#include "hardware/sd_logger.h"
#include "services/prefs_store.h"

// The same sound again within this time is one event reported twice.
#define SPEAKER_REPEAT_MS 800UL
#define SPEAKER_DMA_FRAMES 720

static const int16_t PEAKS[VOLUME_COUNT] = { 0, 2000, 6500, 18000 };

static int8_t s_volume = -1;
static SoundId s_want = SOUND_NONE;
static SoundId s_last = SOUND_NONE;
static uint32_t s_last_ms = 0;
static i2s_chan_handle_t s_chan = nullptr;
static uint32_t s_start_ms = 0;
static uint32_t s_length_ms = 0;

SoundVolume speakerVolume() {
  if (s_volume < 0) {
    const int v = prefsGetInt("sound", VOLUME_NORMAL);
    s_volume = v >= 0 && v < VOLUME_COUNT ? v : VOLUME_NORMAL;
  }
  return (SoundVolume)s_volume;
}

void speakerSetVolume(SoundVolume v) {
  if (v >= VOLUME_COUNT) return;
  s_volume = v;
  prefsPutInt("sound", v);
}

void speakerPlay(SoundId id) {
  if (id > s_want && id < SOUND_COUNT) s_want = id;
}

static const gpio_num_t PINS[] = {
  (gpio_num_t)hw_pins::SPK_LRCK, (gpio_num_t)hw_pins::SPK_BCLK, (gpio_num_t)hw_pins::SPK_DOUT
};

static void pinsLow() {
  for (gpio_num_t pin : PINS) {
    gpio_hold_dis(pin);   // from the last deep sleep
    gpio_reset_pin(pin);
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
    gpio_set_level(pin, 0);
  }
}

static void speakerStop() {
  i2s_channel_disable(s_chan);
  i2s_del_channel(s_chan);
  s_chan = nullptr;
  pinsLow();
}

void speakerBegin() {
  pinsLow();
  s_want = SOUND_WAKE;
}

void speakerPrepareDeepSleep() {
  if (s_chan) speakerStop();
  pinsLow();
  for (gpio_num_t pin : PINS) gpio_hold_en(pin);
}

// The whole sound goes into the DMA buffers before the clock starts, so a loop
// pass that takes long cannot tear it. The channel, and with it up to 12 kB of
// internal RAM, exists only while a sound plays; without the clock the
// amplifier sleeps.
static void speakerStart(SoundId id) {
  int16_t* pcm = (int16_t*)heap_caps_malloc(TONE_MAX_SAMPLES * sizeof(int16_t), MALLOC_CAP_SPIRAM);
  if (!pcm) return;
  const size_t n = toneRender(id, PEAKS[speakerVolume()], pcm, TONE_MAX_SAMPLES);
  if (n) {
    i2s_chan_config_t chan = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan.dma_frame_num = SPEAKER_DMA_FRAMES;
    chan.dma_desc_num = max((size_t)2, (n + SPEAKER_DMA_FRAMES - 1) / SPEAKER_DMA_FRAMES);
    chan.auto_clear_after_cb = true;   // silence, not the sound again, after its end
    i2s_std_config_t cfg = {
      .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(TONE_RATE),
      .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
      .gpio_cfg = {},
    };
    // Both slots: which one the amplifier listens to is set by its wiring.
    cfg.slot_cfg.slot_mask = I2S_STD_SLOT_BOTH;
    cfg.gpio_cfg.mclk = I2S_GPIO_UNUSED;
    cfg.gpio_cfg.bclk = (gpio_num_t)hw_pins::SPK_BCLK;
    cfg.gpio_cfg.ws = (gpio_num_t)hw_pins::SPK_LRCK;
    cfg.gpio_cfg.dout = (gpio_num_t)hw_pins::SPK_DOUT;
    cfg.gpio_cfg.din = I2S_GPIO_UNUSED;
    esp_err_t err = i2s_new_channel(&chan, &s_chan, nullptr);
    if (err != ESP_OK) {
      s_chan = nullptr;
    } else {
      size_t loaded = 0;
      err = i2s_channel_init_std_mode(s_chan, &cfg);
      if (err == ESP_OK) err = i2s_channel_preload_data(s_chan, pcm, n * sizeof(int16_t), &loaded);
      if (err == ESP_OK) err = i2s_channel_enable(s_chan);
      if (err != ESP_OK) {
        i2s_del_channel(s_chan);
        s_chan = nullptr;
        pinsLow();
      }
    }
    if (err != ESP_OK) logSDf("Speaker: no sound, error %d", (int)err);
    s_start_ms = millis();
    s_length_ms = n * 1000UL / TONE_RATE + 10;
  }
  heap_caps_free(pcm);
}

SoundId speakerLoop() {
  if (s_chan) {
    if (millis() - s_start_ms < s_length_ms) return SOUND_NONE;
    speakerStop();
  }
  if (s_want == SOUND_NONE) return SOUND_NONE;
  const SoundId id = s_want;
  s_want = SOUND_NONE;
  if (speakerVolume() == VOLUME_OFF) return SOUND_NONE;
  if (id == s_last && millis() - s_last_ms < SPEAKER_REPEAT_MS) return SOUND_NONE;
  s_last = id;
  s_last_ms = millis();
  speakerStart(id);
  return id;
}
