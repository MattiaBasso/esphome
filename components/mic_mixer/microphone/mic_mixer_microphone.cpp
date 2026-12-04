#include "mic_mixer_microphone.h"

#include "esphome/core/log.h"

#include <cinttypes>
#include <cstring>

namespace esphome::mic_mixer {

static const char *const TAG = "mic_mixer";

// Initial capacity of the output buffer: larger source chunks grow it once, then it is reused
static constexpr uint32_t BUFFER_DURATION_MS = 32;

static const LogString *mix_mode_to_string(MixMode mode) {
  switch (mode) {
    case MIX_MODE_AVERAGE:
      return LOG_STR("average");
    case MIX_MODE_LEFT:
      return LOG_STR("left");
    case MIX_MODE_RIGHT:
      return LOG_STR("right");
    default:
      return LOG_STR("unknown");
  }
}

void MicMixerMicrophone::setup() {
  const audio::AudioStreamInfo source_info = this->source_->get_audio_stream_info();
  this->audio_stream_info_ = audio::AudioStreamInfo(16, 1, source_info.get_sample_rate());
  this->output_buffer_.reserve(this->audio_stream_info_.ms_to_bytes(BUFFER_DURATION_MS));

  this->source_->add_data_callback([this](const microphone::AudioCapture &capture) { this->process_audio_(capture); });

  this->disable_loop();
}

void MicMixerMicrophone::dump_config() {
  ESP_LOGCONFIG(TAG,
                "Mic Mixer Microphone:\n"
                "  Mode: %s\n"
                "  Sample Rate: %" PRIu32 " Hz",
                LOG_STR_ARG(mix_mode_to_string(this->get_mode())), this->audio_stream_info_.get_sample_rate());
}

void MicMixerMicrophone::set_mode(MixMode mode) {
  if (mode > MIX_MODE_RIGHT) {
    ESP_LOGW(TAG, "Invalid mode %u", static_cast<unsigned>(mode));
    return;
  }
  if (this->mode_.exchange(mode, std::memory_order_relaxed) != mode) {
    ESP_LOGD(TAG, "Mode: %s", LOG_STR_ARG(mix_mode_to_string(mode)));
  }
}

void MicMixerMicrophone::start() {
  if (this->is_failed() || this->active_listeners_ == UINT8_MAX)
    return;
  ++this->active_listeners_;
  this->enable_loop();
}

void MicMixerMicrophone::stop() {
  if (this->active_listeners_ == 0)
    return;
  --this->active_listeners_;
  this->enable_loop();
}

void MicMixerMicrophone::loop() {
  if (this->active_listeners_ == 0) {
    if (this->state_ != microphone::STATE_STOPPED) {
      this->source_->stop();
      this->state_ = microphone::STATE_STOPPED;
    }
    this->disable_loop();
    return;
  }

  switch (this->state_) {
    case microphone::STATE_STOPPED:
      this->source_->start();
      this->state_ = microphone::STATE_STARTING;
      break;
    case microphone::STATE_STARTING:
      if (this->source_->is_running()) {
        this->state_ = microphone::STATE_RUNNING;
      }
      break;
    case microphone::STATE_RUNNING:
      // Follow the source if it restarts, e.g. after a driver error
      if (!this->source_->is_running()) {
        this->state_ = microphone::STATE_STARTING;
      }
      break;
    case microphone::STATE_STOPPING:
      break;
  }
}

void MicMixerMicrophone::process_audio_(const microphone::AudioCapture &capture) {
  // The MicrophoneSource delivers exactly two 16-bit channels (enforced by the config schema)
  const audio::AudioStreamInfo &source_info = capture.stream_info;
  const uint32_t frames = source_info.bytes_to_frames(capture.data.size());
  const audio::AudioStreamInfo output_info(16, 1, source_info.get_sample_rate());

  this->output_buffer_.resize(output_info.frames_to_bytes(frames));
  const uint8_t *in = capture.data.data();
  uint8_t *out = this->output_buffer_.data();

  // Copies instead of casts: the buffers carry no alignment guarantee for int16_t
  const MixMode mode = this->get_mode();
  for (uint32_t i = 0; i < frames; ++i, in += 2 * sizeof(int16_t), out += sizeof(int16_t)) {
    int16_t left;
    int16_t right;
    std::memcpy(&left, in, sizeof(int16_t));
    std::memcpy(&right, in + sizeof(int16_t), sizeof(int16_t));

    int16_t mixed;
    switch (mode) {
      case MIX_MODE_LEFT:
        mixed = left;
        break;
      case MIX_MODE_RIGHT:
        mixed = right;
        break;
      case MIX_MODE_AVERAGE:
      default:
        // Halving the sum cannot overflow; the arithmetic shift rounds toward -inf, a bias of half an LSB
        mixed = static_cast<int16_t>((static_cast<int32_t>(left) + static_cast<int32_t>(right)) >> 1);
        break;
    }
    std::memcpy(out, &mixed, sizeof(int16_t));
  }

  // While muted, publish_audio_ zeroes our own buffer, so the source's buffer shared with other consumers is untouched
  this->publish_audio_(this->output_buffer_, output_info, capture.capture_time_us);
}

}  // namespace esphome::mic_mixer
