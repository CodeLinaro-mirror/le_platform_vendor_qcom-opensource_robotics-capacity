// Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#define LOG_TAG "Stream"

#include <sstream>

#include "qrb_audio_manager/stream.hpp"

namespace qrb
{
namespace audio_manager
{

std::map<StreamType, std::string> audio_stream_type_name {
  { StreamType::RECORD, "record" },
  { StreamType::PLAYBACK, "playback" }
};

std::map<StreamCommand, std::string> audio_stream_cmd_name {
  { StreamCommand::OPEN, "open" },
  { StreamCommand::START, "start" },
  { StreamCommand::STOP, "stop" },
  { StreamCommand::CLOSE, "close" }, 
  { StreamCommand::MUTE, "mute" }
};

std::function<bool(const struct StreamConfigs &, StreamCommand, uint64_t)>
    Stream::audio_common_cb_ = nullptr;

bool Stream::open()
{
  auto ret = false;

  if (!audio_common_cb_) {
    AM_LOGE(LOG_TAG, "audio_common_cb_ is nullptr.");
    return ret;
  }

  if (stream_configs_.state == StreamState::INIT)
    ret = audio_common_cb_(stream_configs_, StreamCommand::OPEN, 0);
  else
    AM_LOGE(LOG_TAG, "state " << static_cast<int>(stream_configs_.state));

  if (ret)
    stream_configs_.state = StreamState::OPENED;

  return ret;
}

bool Stream::start()
{
  auto ret = false;

  if (!audio_common_cb_) {
    AM_LOGE(LOG_TAG, "audio_common_cb_ is nullptr.");
    return ret;
  }

  if (stream_configs_.state == StreamState::OPENED) {
    AM_LOGD(LOG_TAG, "start " << audio_stream_type_name[stream_configs_.type] +
                                     " stream, audio common handle is 0x"
                              << (std::ostringstream() << std::hex << audio_comm_handle_).str());
    ret = audio_common_cb_(stream_configs_, StreamCommand::START, audio_comm_handle_);
  } else
    AM_LOGE(LOG_TAG, "state " << static_cast<int>(stream_configs_.state));

  if (ret)
    stream_configs_.state = StreamState::STARTED;

  return ret;
}

bool Stream::stop()
{
  auto ret = false;

  if (!audio_common_cb_) {
    AM_LOGE(LOG_TAG, "audio_common_cb_ is nullptr.");
    return ret;
  }

  if (stream_configs_.state == StreamState::STARTED) {
    AM_LOGD(LOG_TAG, "stop " << audio_stream_type_name[stream_configs_.type] +
                                    " stream, audio common handle is 0x"
                             << (std::ostringstream() << std::hex << audio_comm_handle_).str());
    ret = audio_common_cb_(stream_configs_, StreamCommand::STOP, audio_comm_handle_);
  } else
    AM_LOGE(LOG_TAG, "state " << static_cast<int>(stream_configs_.state));

  if (ret)
    stream_configs_.state = StreamState::STOPPED;

  return ret;
}

bool Stream::close()
{
  auto ret = false;

  if (!audio_common_cb_) {
    AM_LOGE(LOG_TAG, "audio_common_cb_ is nullptr.");
    return ret;
  }

  if (stream_configs_.state == StreamState::STOPPED) {
    AM_LOGD(LOG_TAG, "close " << audio_stream_type_name[stream_configs_.type] +
                                     " stream, audio common handle is 0x"
                              << (std::ostringstream() << std::hex << audio_comm_handle_).str());
    ret = audio_common_cb_(stream_configs_, StreamCommand::CLOSE, audio_comm_handle_);
  } else
    AM_LOGE(LOG_TAG, "state " << static_cast<int>(stream_configs_.state));

  if (ret)
    stream_configs_.state = StreamState::CLOSED;

  return ret;
}

void Stream::register_callback(
    std::function<bool(const struct StreamConfigs &, StreamCommand, uint64_t)> cb)
{
  if (!audio_common_cb_)
    audio_common_cb_ = cb;
}

uint64_t Stream::get_domain_handle(uint8_t domain_id)
{
  uint64_t handle = 0;
  switch (domain_id) {
    case DOMAIN_ID_AUDIO_COMMON:
      handle = audio_comm_handle_;
      break;
  }

  return handle;
}

void Stream::set_domain_handle(uint8_t domain_id, uint64_t handle)
{
  switch (domain_id) {
    case DOMAIN_ID_AUDIO_COMMON:
      audio_comm_handle_ = handle;
  }
}

}  // namespace audio_manager
}  // namespace qrb