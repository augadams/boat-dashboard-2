// ---------------------------------------------------------------------------
// audio.cpp
// ---------------------------------------------------------------------------
#include "audio.h"
#include "config.h"
#include <Arduino.h>

#if AUDIO_ENABLED
// ===========================================================================
// REAL PLAYBACK PATH
//
// This board routes sound through an ES8311 codec (I2C @ GPIO13/14) into the
// onboard speaker, with PCM over I2S, reading the WAV from an SDMMC card. To
// make this compile and run you need to provide, from the Waveshare demo:
//   1) the I2S pins         -> PIN_I2S_* in config.h
//   2) the SDMMC pins       -> PIN_SD_*  in config.h
//   3) an ES8311 init        (set the codec to DAC/playback mode + volume)
//   4) a WAV decoder + I2S    (the ESP8266Audio library is the easy route)
//
// Add to platformio.ini:
//   lib_deps =
//       earlephilhower/ESP8266Audio
//   (plus your ES8311 driver, e.g. the one in the Waveshare example package)
//
// Sketch of the ESP8266Audio route once the codec is enabled:
//
//   #include <SD_MMC.h>
//   #include "AudioFileSourceSD.h"      // or AudioFileSourceFS with SD_MMC
//   #include "AudioGeneratorWAV.h"
//   #include "AudioOutputI2S.h"
//
//   static AudioGeneratorWAV* wav = nullptr;
//   static AudioFileSource*   src = nullptr;
//   static AudioOutputI2S*    out = nullptr;
//
//   void Audio::begin() {
//     SD_MMC.setPins(PIN_SD_CLK, PIN_SD_CMD, PIN_SD_D0);   // 1-bit SDMMC
//     SD_MMC.begin("/sdcard", true);
//     es8311_init();                      // <-- from Waveshare driver, over I2C
//     out = new AudioOutputI2S();
//     out->SetPinout(PIN_I2S_BCLK, PIN_I2S_LRCLK, PIN_I2S_DOUT);
//     out->SetGain(AUDIO_GAIN);
//   }
//   void Audio::play(const char* path) {
//     if (wav && wav->isRunning()) wav->stop();
//     delete src; src = new AudioFileSourceSD(path);
//     if (!wav) wav = new AudioGeneratorWAV();
//     wav->begin(src, out);
//   }
//   void Audio::loop() { if (wav && wav->isRunning() && !wav->loop()) wav->stop(); }
//   bool Audio::isPlaying() { return wav && wav->isRunning(); }
//
// The block below is left as a compile-safe placeholder so the project still
// builds with AUDIO_ENABLED=1 before you've wired in the backend; replace it
// with the implementation above once the pins + ES8311 driver are in place.
// ===========================================================================
namespace Audio {
void begin() {
  Serial.println("[audio] AUDIO_ENABLED=1 but backend not wired yet "
                 "(set I2S/SD pins + ES8311 init in audio.cpp).");
}
void play(const char* path) { Serial.printf("[audio] play %s (backend TODO)\n", path); }
void loop() {}
bool isPlaying() { return false; }
} // namespace Audio

#else
// ===========================================================================
// STUB PATH (default): triggers are logged so you can verify the buttons.
// ===========================================================================
namespace Audio {
void begin() {}
void play(const char* path) { Serial.printf("[audio] (disabled) would play %s\n", path); }
void loop() {}
bool isPlaying() { return false; }
} // namespace Audio
#endif
