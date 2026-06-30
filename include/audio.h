#pragma once
// ---------------------------------------------------------------------------
// audio.h
// Tiny façade for playing short WAV clips (1.wav / 2.wav / 3.wav) from the
// microSD card on this board's ES8311 codec + speaker.
//
// The board does NOT have a plain I2S DAC -- audio goes through an ES8311
// codec that must be configured over I2C (GPIO13/14) before any sound comes
// out, with PCM streamed over I2S, reading the file from an SDMMC card.
//
// Build switch AUDIO_ENABLED (config.h):
//   0 -> stubs: play() just logs, so the rest of the firmware builds & the
//        button triggers can be verified on the serial log.
//   1 -> real playback (needs the I2S/SD pins set + a WAV/ES8311 backend).
// ---------------------------------------------------------------------------
namespace Audio {
  void begin();                  // call once in setup()
  void play(const char* path);   // start playing e.g. "/1.wav" (non-blocking)
  void loop();                   // pump the decoder; call every loop()
  bool isPlaying();
}
