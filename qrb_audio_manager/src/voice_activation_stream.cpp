// Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "qrb_audio_manager/voice_activation_stream.hpp"

namespace qrb
{
namespace audio_manager
{

VoiceActivationStream::VoiceActivationStream(VaInfoStruct * info)
  : state_(StreamState::INVALID_STATE)
{
  if (info) {
    va_info_.reset(new VaInfoStruct());
  }

  if (va_info_.get()) {
    va_info_->sound_model_file = info->sound_model_file;
    va_info_->num_phrases = info->num_phrases;
    va_info_->phrase_hex_data = info->phrase_hex_data;
    va_info_->second_stage_conf = info->second_stage_conf;
    va_info_->user_hex_data = info->user_hex_data;
    va_info_->sample_rate = info->sample_rate;
    va_info_->channels = info->channels;
    va_info_->opaque_enabled = info->opaque_enabled;
    va_info_->lab_enabled = info->lab_enabled;
    va_info_->lab_duration = info->lab_duration;
    va_info_->pre_roll_duration = info->pre_roll_duration;
    va_info_->history_buffer_duration = info->history_buffer_duration;
    va_info_->vendor_uuid = info->vendor_uuid;
    va_info_->publish_topic_name = info->publish_topic_name;
    va_info_->user_defined_model = info->user_defined_model;
  }

  state_ = StreamState::INIT;
}

VoiceActivationStream::~VoiceActivationStream()
{
  if (va_info_.get()) {
    va_info_.reset();
  }

  state_ = StreamState::INVALID_STATE;
}

bool VoiceActivationStream::open()
{
  if (!va_info_.get()) {
    return false;
  }

  if (state_ == StreamState::INIT) {
    state_ = StreamState::OPENED;
  }

  return state_ == StreamState::OPENED;
}

bool VoiceActivationStream::start()
{
  if ((!va_info_.get()) || (state_ != StreamState::OPENED)) {
    return false;
  }

  auto domain_cb = get_domain_cb(DOMAIN_ID_VOICE_ACTIVATION);

  if (!domain_cb) {
    return false;
  }

  uint32_t domain_handle = 0;
  bool ret = domain_cb(va_info_.get(), StreamCommand::START, domain_handle);
  if (ret) {
    set_domain_handle(DOMAIN_ID_VOICE_ACTIVATION, domain_handle);
    state_ = StreamState::STARTED;
  } else {
    state_ = StreamState::INVALID_STATE;
  }

  return state_ == StreamState::STARTED;
}

bool VoiceActivationStream::stop()
{
  if ((!va_info_.get()) || (state_ != StreamState::STARTED)) {
    return false;
  }
  auto domain_cb = get_domain_cb(DOMAIN_ID_VOICE_ACTIVATION);
  uint32_t va_handle = get_domain_handle(DOMAIN_ID_VOICE_ACTIVATION);

  if (!domain_cb || !va_handle) {
    return false;
  }

  bool ret = domain_cb(nullptr, StreamCommand::STOP, va_handle);
  if (ret) {
    state_ = StreamState::STOPPED;
  } else {
    state_ = StreamState::INVALID_STATE;
  }
  return state_ == StreamState::STOPPED;
}

bool VoiceActivationStream::close()
{
  return true;
}

}  // namespace audio_manager
}  // namespace qrb
