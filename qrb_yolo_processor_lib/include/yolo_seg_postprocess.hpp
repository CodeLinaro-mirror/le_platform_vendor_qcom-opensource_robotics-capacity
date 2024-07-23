// Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef _QRB_YOLO_SEGMENTATION_POST_PROCESS_CPP_
#define _QRB_YOLO_SEGMENTATION_POST_PROCESS_CPP_

#include <iostream>
#include <map>

#include "common.hpp"

namespace qrb::yolo_processor
{
class YoloSegPostProcessor
{
public:
  YoloSegPostProcessor(const std::string & label_file,
      float score_thres = 0.5,
      float iou_thres = 0.3);
  ~YoloSegPostProcessor() = default;

  std::vector<Detection> process(const std::vector<Tensor> & tensors);

private:
  std::map<int, std::string> label_map_;
  float score_thres_;
  float iou_thres_;
};

}  // namespace qrb::yolo_processor
#endif  // _QRB_YOLO_SEGMENTATION_POST_PROCESS_CPP_