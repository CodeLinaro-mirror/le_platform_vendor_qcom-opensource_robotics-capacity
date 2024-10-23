// Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef QRB_VOICE_ACTIVATION__VOICEUI_HPP_
#define QRB_VOICE_ACTIVATION__VOICEUI_HPP_

#include <string.h>

#include <memory>
#include <string>

namespace qrb
{
namespace voice_activation
{

enum class VaErrorType
{
  VA_OK = 0,
  VA_ERR_UNKNOWN = -1,
  VA_ERR_INVLIAD_PARAM = -2,
  VA_ERR_NO_MEM = -3,
  VA_ERR_FILE_IO = -4,
  VA_ERR_STATE = -5,
  VA_ERR_LOAD_SOUND_MODEL = -6,
  VA_ERR_START_RECG = -7,
  VA_ERR_STOP_RECG = -8,
  VA_ERR_UNLOAD_SOUND_MODEL = -9,
};

enum class VaState
{
  VA_STATE_ERROR = 0x1000,
  VA_STATE_DEFAULT,
  VA_STATE_LOADED,
  VA_STATE_STARTED,
  VA_STATE_STOPPED,
  VA_STATE_UNLOADED,
};

enum class VaEventType
{
  VA_EVENT_ERROR = 0x100,
  VA_EVENT_DETECTED,
  VA_EVENT_DATA,
};

class VoiceActivationListener
{
public:
  virtual void on_event(VaEventType event_id,
      void * capture_buffer_size,
      size_t filled_size,
      uint32_t sample_rate,
      uint32_t channels,
      uint32_t cookie,
      bool restart) = 0;
};  // class VoiceActivationListener

class VoiceActivationAttribute
{
public:
  VoiceActivationAttribute();
  VoiceActivationAttribute(VoiceActivationAttribute * attr);

  bool validate();
  void print();

  VoiceActivationAttribute * set_sound_model_file(std::string sm_file);
  VoiceActivationAttribute * set_num_phrases(uint32_t num_phrases);
  VoiceActivationAttribute * set_phrase_hex_data(std::string phrase_hex_data);
  VoiceActivationAttribute * set_second_stage_conf(std::string second_stage_conf);
  VoiceActivationAttribute * set_user_hex_data(std::string user_hex_data);
  VoiceActivationAttribute * set_sample_rate(uint32_t sample_rate);
  VoiceActivationAttribute * set_channels(uint32_t channels);
  VoiceActivationAttribute * set_opaque_enabled(bool opaque_enable);
  VoiceActivationAttribute * set_lab_config(bool lab_enable, uint32_t lab_duration);
  VoiceActivationAttribute * set_pre_roll_duration(uint32_t pre_roll_duration);
  VoiceActivationAttribute * set_history_buffer_duration(uint32_t history_buffer_duration);
  VoiceActivationAttribute * set_vendor_uuid(std::string vendor_uuid);
  VoiceActivationAttribute * set_user_defined_model(bool is_ud);

  std::string get_sound_model_file() { return sound_model_file_; }
  uint32_t get_num_phrases() { return num_phrases_; }
  std::string get_phrase_hex_data() { return phrase_hex_data_; }
  std::string get_second_stage_conf() { return second_stage_conf_; }
  std::string get_user_hex_data() { return user_hex_data_; }
  uint32_t get_sample_rate() { return sample_rate_; }
  uint32_t get_channels() { return channels_; }
  bool get_opaque_enabled() { return opaque_enabled_; }
  bool get_lab_enabled() { return lab_enabled_; }
  uint32_t get_lab_duration() { return lab_duration_; }
  uint32_t get_pre_roll_duration() { return pre_roll_duration_; }
  uint32_t get_history_buffer_duration() { return history_buffer_duration_; }
  std::string get_vendor_uuid() { return vendor_uuid_; }
  bool is_user_defined_model() { return user_defined_model_; }

private:
  std::string sound_model_file_;
  uint32_t num_phrases_;
  std::string phrase_hex_data_;
  std::string second_stage_conf_;
  std::string user_hex_data_;
  uint32_t sample_rate_;
  uint32_t channels_;
  bool opaque_enabled_;
  bool lab_enabled_;
  uint32_t lab_duration_;
  uint32_t pre_roll_duration_;
  uint32_t history_buffer_duration_;
  std::string vendor_uuid_;
  bool user_defined_model_;
};  // class VoiceActivationAttribute

class VoiceActivation
{
public:
  VoiceActivation(VoiceActivationAttribute * attr,
      VoiceActivationListener * listener,
      uint32_t cookie);
  ~VoiceActivation();

  VaErrorType load_sound_model();
  VaErrorType unload_sound_model();
  VaErrorType start_recognition();
  VaErrorType stop_recognition();
  void event_callback(void * event);

private:
  void * parse_va_sound_model_info();
  void * parse_va_rec_config_info();

  VaState state_;
  std::shared_ptr<VoiceActivationAttribute> attr_;
  void * pa_qst_handle_;
  int pa_ses_handle_;
  VoiceActivationListener * listener_;
  uint32_t listener_cookie_;
};  // class VoiceActivation

}  // namespace voice_activation
}  // namespace qrb

#endif  // QRB_VOICE_ACTIVATION__VOICEUI_HPP_
