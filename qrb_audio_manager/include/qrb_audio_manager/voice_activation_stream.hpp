// Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef QRB_AUDIO_MANAGER__VOICE_ACTIVATION_STREAM_HPP_
#define QRB_AUDIO_MANAGER__VOICE_ACTIVATION_STREAM_HPP_

#include <memory>

#include "qrb_audio_manager/stream.hpp"

namespace qrb
{
namespace audio_manager
{

typedef struct _VaInfoStruct
{
  std::string sound_model_file;
  uint32_t num_phrases;
  std::string phrase_hex_data;
  std::string second_stage_conf;
  std::string user_hex_data;
  uint32_t sample_rate;
  uint32_t channels;
  bool opaque_enabled;
  bool lab_enabled;
  uint32_t lab_duration;
  uint32_t pre_roll_duration;
  uint32_t history_buffer_duration;
  std::string vendor_uuid;
  std::string publish_topic_name;
  bool user_defined_model;
} VaInfoStruct;

class VoiceActivationStream : public Stream
{
public:
  VoiceActivationStream(VaInfoStruct * info);
  ~VoiceActivationStream();

  virtual bool open() override;
  virtual bool start() override;
  virtual bool stop() override;
  virtual bool close() override;

private:
  std::shared_ptr<VaInfoStruct> va_info_;
  StreamState state_;
};

}  // namespace audio_manager
}  // namespace qrb

#endif  // QRB_AUDIO_MANAGER__VOICE_ACTIVATION_STREAM_HPP_
