// Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "qrb_resize_acceleration_lib/eva_utils_lib.hpp"

#define MAX_DOWN_SCALE_HEIGHT 2160
#define MAX_DOWN_SCALE_WIDTH 3840
#define MAX_WARP_HEIGHT 2160
#define MAX_WARP_WIDTH 3840
#define MIN_DOWN_SCALE_RATIO 3 // ratio 0.125
#define ALIGN(x, y) (((x) + (y)-1) & (~((y)-1)))

namespace qrb::resize_acceleration {
enum DistortionState { NONE, CALIBRATED, UNKNOWN };
enum DistortionModel {
  EQUIDISTANT,
  PLUMB_BOB_OR_RATIONAL_POLYNOMIAL,
  UNKNOWN_MODEL
};

static int32_t SessionUserData = 0x22222222;

static void evaSessionCallback(evaSession /*hSession*/, evaEvent eEvent,
                               void *pSessionUserData) {
  std::cout << "hSession call back" << std::endl;
  if (EVA_EVFATAL == eEvent) {
    std::cout << "EVA_EVFATAL :Unrecoverable EVA Hardware Error Event"
              << std::endl;
    return;
  }
  if (*((int32_t *)pSessionUserData) == SessionUserData) {
    std::cout << "Session User Data matched" << std::endl;
  } else {
    std::cout << "Session User Data not matched" << std::endl;
  }
}

template <typename T> bool update(const T &new_val, T &my_val) {
  if (my_val == new_val) {
    return false;
  }
  my_val = new_val;
  return true;
}

template <typename MatT, typename MatU>
bool updateMat(const MatT &new_mat, MatT &my_mat, MatU &cv_mat) {
  if ((my_mat == new_mat) && (my_mat.size() == cv_mat.rows * cv_mat.cols)) {
    return false;
  }
  my_mat = new_mat;
  // D may be empty if camera is uncalibrated or distortion model is
  // non-standard
  cv_mat = MatU(&my_mat[0]);
  return true;
}

evaUtils::evaUtils() : session_(NULL) {}

evaUtils::~evaUtils() {
  if (handler_ != nullptr) {
    delete[] initConfigList_.pConfigs;
    evaStopSession(session_);
    if (type == Eva_type::Resize) {
      evaDeInitScaledown(*handler_);
    }
  }
  evaDeleteSession(session_);
}

bool evaUtils::initialized() {
  if (session_ != NULL) {
    std::cerr << "Session handle has initialized" << std::endl;
    return true;
  }
  auto evaImgConvert_Cb = evaSessionCallback;
  evaSession session =
      evaCreateSession(evaImgConvert_Cb, (void *)&SessionUserData);
  if (session != NULL) {
    session_ = session;
    std::cerr << "Session init" << std::endl;
    return true;
  }
  return false;
}

int evaUtils::image_resize(const int32_t &input_fd, const uint32_t &input_width,
                           const uint32_t input_height, int32_t &output_fd,
                           const uint32_t &output_width,
                           const uint32_t &output_height,
                           const std::string &input_color_format,
                           const int interpolation) {
  if (session_ == NULL) {
    std::cerr << "Session is null, need call initialized() before this function"
              << std::endl;
    return -1;
  }
  if (input_height > MAX_DOWN_SCALE_HEIGHT ||
      input_width > MAX_DOWN_SCALE_WIDTH) {
    std::cerr << "input height/width is error please check it" << std::endl;
    std::cerr << "support max input height: " << MAX_DOWN_SCALE_HEIGHT
              << " max input width: " << MAX_DOWN_SCALE_WIDTH << std::endl;
    std::cerr << "current input height: " << input_height
              << " input width: " << input_width << std::endl;
    return -1;
  }
  if ((output_height << MIN_DOWN_SCALE_RATIO) < input_height ||
      (output_width << MIN_DOWN_SCALE_RATIO) < input_width) {
    std::cerr << "output height/width ratio is error please check it"
              << std::endl;
    std::cerr << "support max downscale ratio : "
              << 1.0 / (double)(1 << MIN_DOWN_SCALE_RATIO) << std::endl;
    std::cerr << "current downscale height ratio: "
              << (double)output_height / (double)input_height
              << " current downscale width ratio: "
              << (double)output_width / (double)input_width << std::endl;
    return -1;
  }
  if (output_height > input_height || output_width > input_width) {
    std::cerr << "output height/width must smaller than input height/width"
              << std::endl;
    return -1;
  }

  evaImage inputImage;
  evaImage outputImage;

  eva_common::eva_image_param(input_width, input_height, input_color_format,
                              &inputImage);
  int Dstnumbytes = inputImage.sImageInfo.nTotalSize;

  int ret = eva_common::eva_fd_convert_mem(input_fd, Dstnumbytes,
                                           &(inputImage.pBuffer));
  if (ret < 0) {
    std::cerr << "eva fd convert image failed" << std::endl;
    return -1;
  }

  eva_common::eva_image_param(output_width, output_height, input_color_format,
                              &outputImage);

  Dstnumbytes = outputImage.sImageInfo.nTotalSize;

  evaStatus status = eva_common::eva_mem_alloc(
      Dstnumbytes, "qcom,system", EVA_MEM_NON_SECURE, &(outputImage.pBuffer));

  if (EVA_SUCCESS != status) {
    std::cerr << "evaMemAlloc failed for pOutput" << std::endl;
    return -1;
  }
  memset(outputImage.pBuffer->pAddress, 0, Dstnumbytes);

  if (eva_downscale_height_config != input_height &&
      eva_downscale_width_config != input_width) {
    if (handler_ != nullptr && type == Eva_type::Resize) {
      delete[] initConfigList_.pConfigs;
      evaStopSession(session_);
      evaDeInitScaledown(*handler_);
    }
    initConfigList_.nConfigs = 8;
    initConfigList_.pConfigs = new evaConfig[8];
    evaScaledownQueryConfigIndices(evaScaledownConfigStrings, &initConfigList_);
    initConfigList_.pConfigs[0].uValue.u32 = 240;           // actualfps
    initConfigList_.pConfigs[1].uValue.u32 = 240;           // operationfps
    initConfigList_.pConfigs[2].uValue.u32 = input_width;   // src width
    initConfigList_.pConfigs[3].uValue.u32 = input_height;  // src height
    initConfigList_.pConfigs[4].uValue.u32 = output_width;  // dst width
    initConfigList_.pConfigs[5].uValue.u32 = output_height; // dst height
    evaColorFormat src_color_format;
    if ((nv12.compare(input_color_format)) == 0) {
      src_color_format = EVA_COLORFORMAT_NV12;
    } else if ((mono8.compare(input_color_format)) == 0) {
      src_color_format = EVA_COLORFORMAT_GRAY_8BIT;
    } else {
      std::cerr << "color format not support, only support mono8, nv12"
                << std::endl;
      return -1;
    }
    initConfigList_.pConfigs[6].uValue.ptr = (void *)&src_color_format;
    initConfigList_.pConfigs[7].uValue.ptr = (void *)&src_color_format;

    evaHandle init_handle =
        evaInitScaledown(session_, &initConfigList_, NULL, NULL);
    if (init_handle == NULL) {
      std::cerr << "evaInitScaledown Failed : Init_Handle is NULL" << std::endl;
      return -1;
    }

    status = evaStartSession(session_);
    if (status != EVA_SUCCESS) {
      std::cerr << "start scale session failed" << std::endl;
      return -1;
    }
    handler_ = std::make_shared<evaHandle>(init_handle);
    eva_downscale_height_config = input_height;
    eva_downscale_width_config = input_width;
    type = Eva_type::Resize;
  }

  uint32_t nScaleDownInterpolation = EVA_SCALEDOWN_BILINEAR;
  if (interpolation == 1) {
    nScaleDownInterpolation = EVA_SCALEDOWN_BICUBIC;
  }

  evaConfigList config;
  config.nConfigs = 1;
  config.pConfigs = new evaConfig[1];
  config.pConfigs[0].nIndex = 8;
  config.pConfigs[0].eType = EVA_PTR;
  config.pConfigs[0].uValue.ptr = new evaScaledownInterpolation;
  *(evaScaledownInterpolation *)(config.pConfigs[0].uValue.ptr) =
      (evaScaledownInterpolation)nScaleDownInterpolation;

  status = evaScaledown_Sync(*handler_, &inputImage, &outputImage, &config);
  if (EVA_SUCCESS != status) {
    std::cerr << "evaScaleDown failed" << std::endl;
    return -1;
  }
  eva_common::eva_mem_free(inputImage.pBuffer);
  output_fd = outputImage.pBuffer->nFD;
  eva_common::eva_mem_free(outputImage.pBuffer);
  delete[] config.pConfigs;
  return 0;
}

} // namespace qrb::resize_acceleration
