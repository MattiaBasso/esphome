#pragma once

#include "esphome/components/audio/audio.h"
#include "esphome/components/microphone/microphone.h"
#include "esphome/components/microphone/microphone_source.h"

#include "esphome/core/component.h"

#include <atomic>
#include <cstdint>
#include <vector>

namespace esphome::mic_mixer {

enum MixMode : uint8_t {
  /// (left + right) / 2: same level as one microphone for the voice, which reaches both in phase when the speaker
  /// is in front of them; uncorrelated noise (microphone self-noise, diffuse room noise) drops by up to 3 dB
  MIX_MODE_AVERAGE = 0,
  MIX_MODE_LEFT = 1,
  MIX_MODE_RIGHT = 2,
};

/// @brief Microphone that turns the two channels of a 16-bit stereo source into one mono channel.
/// The source's ``MicrophoneSource`` selects the two channels (channel 0 = left, channel 1 = right). Mixing runs in
/// the source microphone's data callback, so it needs no task or ring buffer of its own.
class MicMixerMicrophone final : public Component, public microphone::Microphone {
 public:
  explicit MicMixerMicrophone(microphone::MicrophoneSource *source) : source_(source) {}

  void setup() override;
  void loop() override;
  void dump_config() override;

  void start() override;
  void stop() override;

  /// Can be called at any time, also while capturing; applies from the next chunk of audio
  void set_mode(MixMode mode);
  MixMode get_mode() const { return this->mode_.load(std::memory_order_relaxed); }

 protected:
  /// @brief Mixes a chunk of stereo source audio and passes it to the data callbacks. Source microphone task only.
  void process_audio_(const microphone::AudioCapture &capture);

  microphone::MicrophoneSource *source_;
  // Reused for every chunk so mixing does not allocate (source microphone task only)
  std::vector<uint8_t> output_buffer_;

  // Written by the main loop, read by the source microphone task
  std::atomic<MixMode> mode_{MIX_MODE_AVERAGE};

  uint8_t active_listeners_{0};
};

}  // namespace esphome::mic_mixer
