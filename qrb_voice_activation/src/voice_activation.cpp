// Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "qrb_voice_activation/voice_activation.hpp"

#include <stdio.h>

#include <thread>

#include "pa_pal_voiceui.h"

#define LOG_TAG "VoiceActivation"
#define __LOG__(level_str, fmt, args...)                                                           \
  do {                                                                                             \
    printf("[%s] [%s] %s(%d) ", level_str, LOG_TAG, __func__, __LINE__);                           \
    printf(fmt, ##args);                                                                           \
    printf("\n");                                                                                  \
    fflush(stdout);                                                                                \
  } while (0)

#define VA_LOGD(fmt, args...) __LOG__("DEBUG", fmt, ##args)
#define VA_LOGE(fmt, args...) __LOG__("ERROR", fmt, ##args)

#define DEFAULT_READ_BUFFER_DURATION_MS (5000)

namespace qrb
{
namespace voice_activation
{

void event_cb(struct pal_st_recognition_event * event, void * sessionHndl);

static size_t get_sample_size_from_format(pal_audio_fmt_t format)
{
  size_t size = 0;
  switch (format) {
    case PAL_AUDIO_FMT_PCM_S32_LE:
      size = sizeof(int32_t);
      break;
    case PAL_AUDIO_FMT_PCM_S16_LE:
      size = sizeof(int16_t);
      break;
    case PAL_AUDIO_FMT_PCM_S8:
      size = sizeof(int8_t);
      break;
    default:
      size = sizeof(int16_t);
      break;
  }
  return size;
}

// clang-format off
VoiceActivationAttribute::VoiceActivationAttribute()
  : sound_model_file_(""),
    user_defined_model_(false),
    num_phrases_(1),
    phrase_hex_data_("010040"),
    second_stage_conf_("040040"),
    user_hex_data_(""),
    sample_rate_(16000),
    channels_(2),
    opaque_enabled_(true),
    lab_enabled_(true),
    lab_duration_(5000),
    pre_roll_duration_(250),
    history_buffer_duration_(1750),
    vendor_uuid_("")
{
}
// clang-format on

VoiceActivationAttribute::VoiceActivationAttribute(VoiceActivationAttribute * attr)
{
  sound_model_file_ = attr->get_sound_model_file();
  num_phrases_ = attr->get_num_phrases();
  phrase_hex_data_ = attr->get_phrase_hex_data();
  second_stage_conf_ = attr->get_second_stage_conf();
  user_hex_data_ = attr->get_user_hex_data();
  sample_rate_ = attr->get_sample_rate();
  channels_ = attr->get_channels();
  opaque_enabled_ = attr->get_opaque_enabled();
  lab_enabled_ = attr->get_lab_enabled();
  lab_duration_ = attr->get_lab_duration();
  pre_roll_duration_ = attr->get_pre_roll_duration();
  history_buffer_duration_ = attr->get_history_buffer_duration();
  vendor_uuid_ = attr->get_vendor_uuid();
}

bool VoiceActivationAttribute::validate()
{
  std::string model_file = sound_model_file_;

  if (model_file == "") {
    return false;
  }

  FILE * fp = fopen(model_file.c_str(), "rb");
  if (!fp) {
    VA_LOGE("unable to open sound model file: %s.", model_file.c_str());
    return false;
  }
  fseek(fp, 0, SEEK_END);

  uint32_t sound_model_data_size = ftell(fp);
  fclose(fp);
  if (sound_model_data_size <= 0) {
    VA_LOGE("file: %s is a invalid sound model file.", model_file.c_str());
    return false;
  }

  return vendor_uuid_ != "";
}

VoiceActivationAttribute * VoiceActivationAttribute::set_sound_model_file(std::string sm_file)
{
  sound_model_file_ = sm_file;
  return this;
}

VoiceActivationAttribute * VoiceActivationAttribute::set_num_phrases(uint32_t num_phrases)
{
  if (num_phrases != 0) {
    num_phrases_ = num_phrases;
  }

  return this;
}

VoiceActivationAttribute * VoiceActivationAttribute::set_phrase_hex_data(std::string phrase_data)
{
  if (phrase_data != "") {
    phrase_hex_data_ = phrase_data;
  }

  return this;
}

VoiceActivationAttribute * VoiceActivationAttribute::set_second_stage_conf(std::string s2_conf)
{
  if (s2_conf != "") {
    second_stage_conf_ = s2_conf;
  }

  return this;
}

VoiceActivationAttribute * VoiceActivationAttribute::set_user_hex_data(std::string user_data)
{
  if (user_data != "") {
    user_hex_data_ = user_data;
  }

  return this;
}

VoiceActivationAttribute * VoiceActivationAttribute::set_sample_rate(uint32_t sample_rate)
{
  if (sample_rate != 0) {
    sample_rate_ = sample_rate;
  }

  return this;
}

VoiceActivationAttribute * VoiceActivationAttribute::set_channels(uint32_t channels)
{
  if (channels != 0) {
    channels_ = channels;
  }

  return this;
}

VoiceActivationAttribute * VoiceActivationAttribute::set_opaque_enabled(bool opaque_enable)
{
  // opaque_enable_ = opaque_enable;
  return this;
}

VoiceActivationAttribute * VoiceActivationAttribute::set_lab_config(bool lab_enable, uint32_t ms)
{
  lab_enabled_ = lab_enable;
  if (lab_enable && ms != 0) {
    lab_duration_ = ms;
  }

  return this;
}

VoiceActivationAttribute * VoiceActivationAttribute::set_pre_roll_duration(uint32_t ms)
{
  if (ms != 0) {
    pre_roll_duration_ = ms;
  }

  return this;
}

VoiceActivationAttribute * VoiceActivationAttribute::set_history_buffer_duration(uint32_t ms)
{
  if (ms != 0) {
    history_buffer_duration_ = ms;
  }

  return this;
}

VoiceActivationAttribute * VoiceActivationAttribute::set_vendor_uuid(std::string vendor_uuid)
{
  if (vendor_uuid != "") {
    vendor_uuid_ = vendor_uuid;
  }

  return this;
}

VoiceActivationAttribute *  VoiceActivationAttribute::set_user_defined_model(bool is_ud)
{
  user_defined_model_ = is_ud;
  if (is_ud) {
    phrase_hex_data_ = "010140";
    user_hex_data_ = "0140";
  }

  return this;
}

void VoiceActivationAttribute::print()
{
  VA_LOGD("sound_model_file_: %s", sound_model_file_.c_str());
  VA_LOGD("num_phrases_: %d", num_phrases_);
  VA_LOGD("phrase_hex_data_: %s", phrase_hex_data_.c_str());
  VA_LOGD("second_stage_conf_: %s", second_stage_conf_.c_str());
  VA_LOGD("user_hex_data_: %s", user_hex_data_.c_str());
  VA_LOGD("sample_rate_: %d", sample_rate_);
  VA_LOGD("channels_: %d", channels_);
  VA_LOGD("opaque_enabled_: %d", opaque_enabled_);
  VA_LOGD("lab_enabled_: %d", lab_enabled_);
  VA_LOGD("lab_duration_: %d", lab_duration_);
  VA_LOGD("pre_roll_duration_: %d", pre_roll_duration_);
  VA_LOGD("history_buffer_duration_: %d", history_buffer_duration_);
  VA_LOGD("vendor_uuid_: %s", vendor_uuid_.c_str());
}

// clang-format off
VoiceActivation::VoiceActivation(VoiceActivationAttribute * attr,
    VoiceActivationListener * listener,
    uint32_t cookie)
  : listener_(listener),
    listener_cookie_(cookie),
    state_(VaState::VA_STATE_ERROR),
    pa_qst_handle_(nullptr),
    pa_ses_handle_(0)
{
  VA_LOGD("ctor enter.");
  attr_ = std::make_shared<VoiceActivationAttribute>(attr);
  attr->print();

  if (attr_->validate()) {
    pa_qst_handle_ = pa_qst_init(PA_QST_MODULE_ID_PRIMARY);
    if (pa_qst_handle_) {
      state_ = VaState::VA_STATE_DEFAULT;
    } else {
      VA_LOGE("pa_qst_init failed, please check process pulseaudio status.");
    }
  } else {
    VA_LOGE("please check parameters.");
  }
  VA_LOGD("ctor exit.");
}
// clang-format on

VoiceActivation::~VoiceActivation()
{
  VA_LOGD("dtor enter.");
  if (state_ == VaState::VA_STATE_STARTED) {
    stop_recognition();
    unload_sound_model();
  }

  if (pa_qst_handle_) {
    pa_qst_deinit(pa_qst_handle_);
  }
  attr_.reset();
  pa_qst_handle_ = nullptr;
  pa_ses_handle_ = 0;
  state_ = VaState::VA_STATE_ERROR;
  VA_LOGD("dtor exit.");
}

void * VoiceActivation::parse_va_sound_model_info()
{
  std::string sm_file = attr_->get_sound_model_file();
  FILE * fp = fopen(sm_file.c_str(), "rb");
  if (!fp) {
    VA_LOGE("unable to open sound model file: %s.", sm_file.c_str());
    return nullptr;
  }

  fseek(fp, 0, SEEK_END);
  uint32_t sound_model_data_size = ftell(fp);
  pal_param_payload * sound_model_payload = nullptr;
  void * ret_sound_model_payload = nullptr;
  struct pal_st_sound_model * common_sm = nullptr;
  struct pal_st_phrase_sound_model * phrase_sm = nullptr;
  uint8_t * payload = nullptr;
  uint32_t parsed_size = 0;

  fseek(fp, 0, SEEK_SET);
  ret_sound_model_payload = calloc(1,
      sizeof(pal_param_payload) + sizeof(struct pal_st_phrase_sound_model) + sound_model_data_size);
  if (!ret_sound_model_payload) {
    VA_LOGE("allocate memory failed, size: %d.", sizeof(pal_param_payload) +
                                                     sizeof(struct pal_st_phrase_sound_model) +
                                                     sound_model_data_size);
    return ret_sound_model_payload;
  }
  sound_model_payload = (pal_param_payload *)ret_sound_model_payload;
  sound_model_payload->payload_size =
      sizeof(struct pal_st_phrase_sound_model) + sound_model_data_size;
  phrase_sm = (struct pal_st_phrase_sound_model *)sound_model_payload->payload;
  phrase_sm->num_phrases = attr_->get_num_phrases();
  common_sm = (struct pal_st_sound_model *)phrase_sm;
  common_sm->type = PAL_SOUND_MODEL_TYPE_KEYPHRASE;
  common_sm->data_size = sound_model_data_size;
  common_sm->data_offset = sizeof(struct pal_st_phrase_sound_model);

  payload = (uint8_t *)common_sm + common_sm->data_offset;
  int bytes_read = (int)fread((char *)payload, 1, sound_model_data_size, fp);
  fclose(fp);

  if (bytes_read != sound_model_data_size) {
    VA_LOGE("read file expected %d bytes but got %d bytes.", sound_model_data_size, bytes_read);
    free(ret_sound_model_payload);
    return nullptr;
  }

  {
    int tmp[10];

    if (sscanf(attr_->get_vendor_uuid().c_str(), "%08x-%04x-%04x-%04x-%02x%02x%02x%02x%02x%02x",
            tmp, tmp + 1, tmp + 2, tmp + 3, tmp + 4, tmp + 5, tmp + 6, tmp + 7, tmp + 8,
            tmp + 9) < 10) {
      VA_LOGE("parse vendor uuid failed: %s.", attr_->get_vendor_uuid().c_str());
      free(ret_sound_model_payload);
      return nullptr;
    }
    common_sm->vendor_uuid.timeLow = (uint32_t)tmp[0];
    common_sm->vendor_uuid.timeMid = (uint16_t)tmp[1];
    common_sm->vendor_uuid.timeHiAndVersion = (uint16_t)tmp[2];
    common_sm->vendor_uuid.clockSeq = (uint16_t)tmp[3];
    common_sm->vendor_uuid.node[0] = (uint8_t)tmp[4];
    common_sm->vendor_uuid.node[1] = (uint8_t)tmp[5];
    common_sm->vendor_uuid.node[2] = (uint8_t)tmp[6];
    common_sm->vendor_uuid.node[3] = (uint8_t)tmp[7];
    common_sm->vendor_uuid.node[4] = (uint8_t)tmp[8];
    common_sm->vendor_uuid.node[5] = (uint8_t)tmp[9];
  }

  for (int i = 0; i < attr_->get_num_phrases(); i++) {
    int phrase_id = std::stoi(attr_->get_phrase_hex_data().substr(0, 2), 0, 16);
    int user_num = std::stoi(attr_->get_phrase_hex_data().substr(2, 2), 0, 16);
    int conf_level = std::stoi(attr_->get_phrase_hex_data().substr(4, 2), 0, 16);
    phrase_sm->phrases[i].recognition_mode = PAL_RECOGNITION_MODE_VOICE_TRIGGER;
    if (attr_->is_user_defined_model()) {
      phrase_sm->phrases[i].recognition_mode |= PAL_RECOGNITION_MODE_USER_IDENTIFICATION;
    }
    phrase_sm->phrases[i].id = phrase_id;
    phrase_sm->phrases[i].num_users = user_num;

    for (int j = 0; j < user_num; j++) {
      int user_id = std::stoi(attr_->get_user_hex_data().substr(parsed_size, 2), 0, 16);
      int user_conf = std::stoi(attr_->get_user_hex_data().substr(parsed_size + 2, 2), 0, 16);
      phrase_sm->phrases[i].users[j] = user_id;
      parsed_size += 4;
    }
  }

  return ret_sound_model_payload;
}

void * VoiceActivation::parse_va_rec_config_info()
{
  pal_param_payload * rec_config_payload = nullptr;
  void * ret_rec_config_payload = nullptr;
  struct pal_st_recognition_config * rec_config = nullptr;
  uint8_t * payload = nullptr;
  uint32_t custom_payload = 0;
  uint32_t custom_payload_size = 0;
  uint32_t parsed_size = 0;
  uint32_t rec_config_size = sizeof(struct pal_st_recognition_config);

  if (attr_->get_opaque_enabled()) {
    rec_config_size += sizeof(struct st_param_header) * 2 +
                       sizeof(struct st_confidence_levels_info_v2) +
                       sizeof(struct st_hist_buffer_info);
  } else if (custom_payload_size) {
    rec_config_size += custom_payload_size;
  }

  ret_rec_config_payload = calloc(1, sizeof(pal_param_payload) + rec_config_size);
  if (!ret_rec_config_payload) {
    VA_LOGE("allocate memory failed, size: %d.", sizeof(pal_param_payload) + rec_config_size);
    return nullptr;
  }

  rec_config_payload = (pal_param_payload *)ret_rec_config_payload;
  rec_config_payload->payload_size = rec_config_size;
  rec_config = (struct pal_st_recognition_config *)rec_config_payload->payload;
  rec_config->capture_handle = 0;
  rec_config->capture_device = PAL_DEVICE_IN_HANDSET_VA_MIC;
  rec_config->capture_requested = attr_->get_lab_enabled();
  rec_config->num_phrases = attr_->get_num_phrases();
  rec_config->data_size = rec_config_size - sizeof(struct pal_st_recognition_config);
  ;
  rec_config->data_offset = sizeof(struct pal_st_recognition_config);

  for (int i = 0; i < attr_->get_num_phrases(); i++) {
    int phrase_id = std::stoi(attr_->get_phrase_hex_data().substr(0, 2), 0, 16);
    int user_num = std::stoi(attr_->get_phrase_hex_data().substr(2, 2), 0, 16);
    int conf_level = std::stoi(attr_->get_phrase_hex_data().substr(4, 2), 0, 16);

    rec_config->phrases[i].recognition_modes = PAL_RECOGNITION_MODE_VOICE_TRIGGER;
    rec_config->phrases[i].id = phrase_id;
    rec_config->phrases[i].num_levels = user_num;
    rec_config->phrases[i].confidence_level = conf_level;

    for (int j = 0; j < user_num; j++) {
      int user_id = std::stoi(attr_->get_user_hex_data().substr(parsed_size, 2), 0, 16);
      int user_conf = std::stoi(attr_->get_user_hex_data().substr(parsed_size + 2, 2), 0, 16);
      rec_config->phrases[i].levels[j].level = user_conf;
      rec_config->phrases[i].levels[j].user_id = user_id;
      parsed_size += 4;
    }
  }

  if (attr_->get_opaque_enabled()) {
    struct st_param_header * header = nullptr;
    struct st_confidence_levels_info_v2 * conf_info = nullptr;
    struct st_hist_buffer_info * hist_buffer_info = nullptr;

    parsed_size = 0;
    payload = (uint8_t *)rec_config + rec_config->data_offset;
    header = (struct st_param_header *)payload;
    header->key_id = ST_PARAM_KEY_CONFIDENCE_LEVELS;
    header->payload_size = sizeof(struct st_confidence_levels_info_v2);

    payload += sizeof(struct st_param_header);
    conf_info = (struct st_confidence_levels_info_v2 *)payload;
    conf_info->version = 0x2;
    conf_info->num_sound_models = 3;  // support for GMM, CNN, VOP model
    conf_info->conf_levels[0].sm_id = ST_SM_ID_SVA_F_STAGE_GMM;
    conf_info->conf_levels[0].num_kw_levels = rec_config->num_phrases;
    for (int i = 0; i < rec_config->num_phrases; i++) {
      conf_info->conf_levels[0].kw_levels[i].kw_level = rec_config->phrases[i].confidence_level;
      conf_info->conf_levels[0].kw_levels[i].num_user_levels = rec_config->phrases[i].num_levels;
      for (int j = 0; j < rec_config->phrases[i].num_levels; j++) {
        conf_info->conf_levels[0].kw_levels[i].user_levels[j].user_id =
            rec_config->phrases[i].levels[j].user_id;
        conf_info->conf_levels[0].kw_levels[i].user_levels[j].level =
            rec_config->phrases[i].levels[j].level;
      }
    }

    conf_info->conf_levels[1].num_kw_levels = rec_config->num_phrases;
    conf_info->conf_levels[2].num_kw_levels = rec_config->num_phrases;
    conf_info->conf_levels[1].sm_id = ST_SM_ID_SVA_S_STAGE_PDK;
    conf_info->conf_levels[2].sm_id = ST_SM_ID_SVA_S_STAGE_USER;
    for (int i = 0; i < rec_config->num_phrases; i++) {
      conf_info->conf_levels[1].kw_levels[i].kw_level =
          std::stoi(attr_->get_second_stage_conf().substr(parsed_size, 3), 0, 10);
      parsed_size += 3;

      if (rec_config->phrases[i].num_levels > 0) {
        for (int j = 0; j < rec_config->phrases[i].num_levels; j++) {
          conf_info->conf_levels[2].kw_levels[i].user_levels[j].user_id =
              rec_config->phrases[i].levels[j].user_id;
          conf_info->conf_levels[2].kw_levels[i].user_levels[j].level =
              std::stoi(attr_->get_second_stage_conf().substr(parsed_size, 3), 0, 10);
          parsed_size += 3;
        }
      }
    }

    payload += sizeof(struct st_confidence_levels_info_v2);
    header = (struct st_param_header *)payload;
    header->key_id = ST_PARAM_KEY_HISTORY_BUFFER_CONFIG;
    header->payload_size = sizeof(struct st_hist_buffer_info);

    payload += sizeof(struct st_param_header);
    hist_buffer_info = (struct st_hist_buffer_info *)payload;
    hist_buffer_info->version = 0x2;
    hist_buffer_info->hist_buffer_duration_msec = attr_->get_history_buffer_duration();
    hist_buffer_info->pre_roll_duration_msec = attr_->get_pre_roll_duration();
  }

  return ret_rec_config_payload;
}

VaErrorType VoiceActivation::load_sound_model()
{
  if (state_ != VaState::VA_STATE_DEFAULT && state_ != VaState::VA_STATE_UNLOADED) {
    VA_LOGE("state: %d is not in right expected.", state_);
    return VaErrorType::VA_ERR_STATE;
  }

  struct pal_device pal_dev;
  struct pal_stream_attributes pal_stream_attr;

  pal_stream_attr.in_media_config.sample_rate = 16000;
  pal_stream_attr.in_media_config.ch_info.channels = 2;
  pal_dev.config.sample_rate = 16000;
  pal_dev.config.ch_info.channels = 2;

  void * sound_model_payload = parse_va_sound_model_info();
  if (!sound_model_payload) {
    VA_LOGE("parse sound model info failed.");
    state_ = VaState::VA_STATE_ERROR;
    return VaErrorType::VA_ERR_LOAD_SOUND_MODEL;
  }

  int ret = pa_qst_load_sound_model(pa_qst_handle_, (pal_param_payload *)sound_model_payload, NULL,
      &pa_ses_handle_, &pal_stream_attr, &pal_dev);

  free(sound_model_payload);
  if (ret) {
    VA_LOGE("pa_qst_load_sound_model failed.");
    state_ = VaState::VA_STATE_ERROR;
    return VaErrorType::VA_ERR_LOAD_SOUND_MODEL;
  } else {
    state_ = VaState::VA_STATE_LOADED;
    return VaErrorType::VA_OK;
  }
}

VaErrorType VoiceActivation::start_recognition()
{
  if (state_ != VaState::VA_STATE_LOADED && state_ != VaState::VA_STATE_STOPPED) {
    VA_LOGE("state: %d is not in right expected.", state_);
    return VaErrorType::VA_ERR_STATE;
  }

  pal_param_payload * rec_config_payload = (pal_param_payload *)parse_va_rec_config_info();
  if (!rec_config_payload) {
    VA_LOGE("parse rec config info failed.");
    state_ = VaState::VA_STATE_ERROR;
    return VaErrorType::VA_ERR_START_RECG;
  }

  int ret = pa_qst_start_recognition(pa_qst_handle_, pa_ses_handle_,
      (struct pal_st_recognition_config *)(rec_config_payload->payload), event_cb, this);

  free(rec_config_payload);
  if (ret) {
    VA_LOGE("pa_qst_start_recognition failed.");
    state_ = VaState::VA_STATE_ERROR;
    return VaErrorType::VA_ERR_START_RECG;
  } else {
    state_ = VaState::VA_STATE_STARTED;
    return VaErrorType::VA_OK;
  }
}

VaErrorType VoiceActivation::stop_recognition()
{
  if (state_ != VaState::VA_STATE_STARTED) {
    VA_LOGE("state: %d is not in right expected.", state_);
    return VaErrorType::VA_ERR_STATE;
  }

  if (pa_qst_stop_recognition(pa_qst_handle_, pa_ses_handle_)) {
    VA_LOGE("pa_qst_stop_recognition failed.");
    state_ = VaState::VA_STATE_ERROR;
    return VaErrorType::VA_ERR_STOP_RECG;
  }

  state_ = VaState::VA_STATE_STOPPED;
  return VaErrorType::VA_OK;
}

VaErrorType VoiceActivation::unload_sound_model()
{
  if (state_ != VaState::VA_STATE_STOPPED && state_ != VaState::VA_STATE_LOADED) {
    VA_LOGE("state: %d is not in right expected.", state_);
    return VaErrorType::VA_ERR_STATE;
  }

  if (pa_qst_unload_sound_model(pa_qst_handle_, pa_ses_handle_)) {
    VA_LOGE("pa_qst_unload_sound_model failed.");
    state_ = VaState::VA_STATE_ERROR;
    return VaErrorType::VA_ERR_UNLOAD_SOUND_MODEL;
  }

  pa_ses_handle_ = 0;
  state_ = VaState::VA_STATE_UNLOADED;
  return VaErrorType::VA_OK;
}

void VoiceActivation::event_callback(void * data)
{
  if (state_ != VaState::VA_STATE_STARTED) {
    VA_LOGE("state: %d is not in right expected.", state_);
    return;
  }

  struct pa_pal_phrase_recognition_event * event_data =
      (struct pa_pal_phrase_recognition_event *)data;
  int rc = event_data->phrase_event.common.status;

  if (rc == 0) {
    if (event_data) {
      if (listener_) {
        listener_->on_event(VaEventType::VA_EVENT_DETECTED, nullptr, 0, 0, 0, listener_cookie_,
            !event_data->phrase_event.common.capture_available);
      }

      if (event_data->phrase_event.common.capture_available) {
        int start_index = 0, end_index = 0;
        struct pal_st_recognition_event * event = &event_data->phrase_event.common;
        uint32_t parsed_size = 0;
        uint8_t * ptr = (uint8_t *)event + event->data_offset;
        struct st_param_header * param_hdr = NULL;
        struct st_keyword_indices_info * kw_indices = NULL;
        void * lab_buffer = nullptr;
        void * send_lab_buffer = nullptr;
        size_t filled_size = 0;
        uint32_t sample_rate = 0;
        uint32_t channels = 0;

        while (parsed_size < event->data_size) {
          param_hdr = (struct st_param_header *)ptr;
          ptr += sizeof(struct st_param_header);
          parsed_size += sizeof(struct st_param_header);
          if (param_hdr->key_id == ST_PARAM_KEY_KEYWORD_INDICES) {
            kw_indices = (struct st_keyword_indices_info *)ptr;
            start_index = kw_indices->start_index;
            end_index = kw_indices->end_index;
          }
          ptr += param_hdr->payload_size;
          parsed_size += sizeof(struct st_param_header) + param_hdr->payload_size;
        }

        VA_LOGD("start_index: %d, end_index: %d", start_index, end_index);
        size_t bytes = pa_qst_get_buffer_size(pa_qst_handle_, pa_ses_handle_);
        if (bytes <= 0) {
          return;
        }

        sample_rate = event->media_config.sample_rate;
        uint32_t total_duration_ms = attr_->get_lab_enabled() ? attr_->get_lab_duration() : 0;
        channels = event->media_config.ch_info.channels;
        pal_audio_fmt_t format = event->media_config.aud_fmt_id;
        size_t samp_sz = get_sample_size_from_format(format);
        size_t total_bytes_to_read = 0, actual_bytes_read = 0;
        size_t written;
        int bytes_read;

        total_bytes_to_read = ((sample_rate * channels * samp_sz) * total_duration_ms) / 1000;
        VA_LOGD("bytes: %d, total_bytes_to_read: %d, total_duration_ms: %d", bytes,
            total_bytes_to_read, total_duration_ms);
        lab_buffer = calloc(1, total_bytes_to_read);
        if (!lab_buffer) {
          return;
        }

        uint32_t try_read_count = 0;
        while (total_bytes_to_read - actual_bytes_read >= bytes) {
          bytes_read = pa_qst_read_buffer(pa_qst_handle_, pa_ses_handle_,
              ((unsigned char *)lab_buffer) + actual_bytes_read, bytes);
          if (bytes_read > 0) {
            actual_bytes_read += bytes_read;
          } else {
            VA_LOGE("actual_bytes_read: %d, bytes_read: %d", actual_bytes_read, bytes_read);
            try_read_count++;

            if (try_read_count >= 10) {
              VA_LOGD("attemp to try 10 times read buffers, but failed. interrupt it.");
              break;
            }
          }
        }

        pa_qst_stop_buffering(pa_qst_handle_, pa_ses_handle_);
        filled_size = (actual_bytes_read > start_index) ? (actual_bytes_read - start_index) : 0;
        send_lab_buffer = ((unsigned char *)lab_buffer) + start_index;

        if (listener_ && filled_size > 0) {
          listener_->on_event(VaEventType::VA_EVENT_DATA, send_lab_buffer, filled_size, sample_rate,
              channels, listener_cookie_, true);
        }
        free(lab_buffer);
      }
    }
  }
}

void event_cb(struct pal_st_recognition_event * event, void * cookie)
{
  struct pa_pal_phrase_recognition_event * pa_qst_event;
  struct pa_pal_phrase_recognition_event * new_pa_qst_event = nullptr;
  unsigned int event_size;
  uint64_t event_timestamp;

  pa_qst_event = (struct pa_pal_phrase_recognition_event *)event;
  event_timestamp = pa_qst_event->timestamp;

  event_size =
      sizeof(struct pa_pal_phrase_recognition_event) + pa_qst_event->phrase_event.common.data_size;

  new_pa_qst_event = (struct pa_pal_phrase_recognition_event *)calloc(1, event_size);
  if (new_pa_qst_event == NULL) {
    return;
  }

  memcpy(new_pa_qst_event, pa_qst_event, sizeof(struct pa_pal_phrase_recognition_event));
  memcpy((char *)new_pa_qst_event + new_pa_qst_event->phrase_event.common.data_offset,
      (char *)pa_qst_event + pa_qst_event->phrase_event.common.data_offset,
      pa_qst_event->phrase_event.common.data_size);

  std::thread([=]() {
    ((VoiceActivation *)cookie)->event_callback((void *)new_pa_qst_event);
    free(new_pa_qst_event);
  }).detach();
}

}  // namespace voice_activation
}  // namespace qrb
