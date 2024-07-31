// Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#define LOG_TAG "PlaybackStream"

#include <sstream>

#include "qrb_audio_manager/stream.hpp"

namespace qrb
{
namespace audio_manager
{

std::map<int, std::string> PlaybackStream::builtin_sounds_{};

PlaybackStream::PlaybackStream(uint32_t stream_handle,
    std::string source,
    std::string coding_format,
    uint8_t volume,
    std::string play_mode,
    int8_t repeat)
{
  AM_LOGD(LOG_TAG, "stream handle 0x" << (std::ostringstream() << std::hex << stream_handle).str()
                                      << " source " << source << " coding_format " << coding_format
                                      << " volume " << volume << " play_mode " << play_mode
                                      << " repeat " << repeat);

  stream_configs_.stream_handle = stream_handle;
  stream_configs_.type = StreamType::PLAYBACK;
  stream_configs_.source = source;
  stream_configs_.coding_format = coding_format;
  stream_configs_.volume = (volume == 0) ? 50 : volume;
  stream_configs_.play_mode = play_mode;
  stream_configs_.repeat = repeat;

  stream_configs_.state = StreamState::INIT;
}

void PlaybackStream::set_buildin_sound(const std::map<int, std::string> & souce_map)
{
  builtin_sounds_.insert(souce_map.begin(), souce_map.end());
}

const std::map<int, std::string> & PlaybackStream::get_buildin_sound()
{
  return builtin_sounds_;
}

bool PlaybackStream::set_mute(bool mute)
{
  bool ret = false;
  bool tmp_mute = stream_configs_.mute;

  if (!audio_common_cb_) {
    AM_LOGE(LOG_TAG, "audio_common_cb_ is nullptr.");
    return ret;
  }

  if (stream_configs_.state == StreamState::STARTED) {
    stream_configs_.mute = mute;
    ret = audio_common_cb_(stream_configs_, StreamCommand::MUTE, audio_comm_handle_);
  } else {
    stream_configs_.mute = tmp_mute;
    AM_LOGE(LOG_TAG, "state" << static_cast<int>(stream_configs_.state));
  }

  return ret;
}

}  // namespace audio_manager
}  // namespace qrb