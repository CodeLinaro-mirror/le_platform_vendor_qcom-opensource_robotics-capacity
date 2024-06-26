// Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef QRB_RESIZE_ACCELERATION__EVA_UTILS_LIB_H
#define QRB_RESIZE_ACCELERATION__EVA_UTILS_LIB_H

#include "qrb_resize_acceleration_lib/eva_common_lib.hpp"
#include <memory>
#include <string>

namespace qrb::resize_acceleration {
enum Eva_type {
  None,
  Resize,
};

class evaUtils {
public:
  explicit evaUtils();

  ~evaUtils();

  int image_resize(const int32_t &input_fd, const uint32_t &input_width,
                   const uint32_t input_height, int32_t &output_fd,
                   const uint32_t &output_width, const uint32_t &output_height,
                   const std::string &input_color_format,
                   const int interpolation = 0);

  bool initialized();

private:
  evaWarpFrameInputBuffers sevaWarpFrameInputBuffers;
  evaConfigList initConfigList_;
  uint32_t eva_downscale_height_config;
  uint32_t eva_downscale_width_config;

  evaSession session_;
  const std::string nv12 = "nv12";
  const std::string mono8 = "mono8";
  Eva_type type;
  std::shared_ptr<evaHandle> handler_;
};

} // namespace qrb::resize_acceleration

#endif // QRB_RESIZE_ACCELERATION__EVA_UTILS_LIB_H
