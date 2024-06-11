// Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include <yaml-cpp/yaml.h>

#include <cstdint>
#include <vector>

#include "opencv2/core.hpp"
#include "opencv2/imgproc.hpp"
#include "opencv2/opencv.hpp"
#include "post_process.hpp"

namespace qrb::yolo_processor
{
YoloSegPostProcessor::YoloSegPostProcessor(const std::string & label_file,
    float score_thres,
    float iou_thres)
  : score_thres_(score_thres), iou_thres_(iou_thres)
{
  // args range check
  auto out_of_range = [](float value) { return value <= 0.0f || value >= 1.0f; };

  if (out_of_range(score_thres_) || out_of_range(iou_thres_)) {
    throw std::invalid_argument("Err: thres out of range..");
  }

  // init label map from yaml
  try {
    YAML::Node label_yml = YAML::LoadFile(label_file);
    const YAML::Node & nd_name = label_yml["names"];

    for (YAML::const_iterator it = nd_name.begin(); it != nd_name.end(); ++it) {
      label_map_[it->first.as<int>()] = it->second.as<std::string>();
    }

  } catch (const YAML::Exception & e) {
    std::cerr << "YAML Exception: " << e.what() << std::endl;
    label_map_.clear();
  }
}

std::vector<Detection> YoloSegPostProcessor::process(const std::vector<Tensor> & tensors)
{
  std::vector<Detection> detections;

  std::vector<std::string> vec_class;
  std::vector<float> vec_score;
  std::vector<cv::Rect> vec_boxes;

  if (tensors.size() != 3) {
    std::cerr << "unexpected tensor size: " << tensors.size() << std::endl;
    return detections;
  }

  uint32_t batch = tensors[0].shape[0];
  uint32_t obj_cnt = tensors[0].shape[1];
  uint32_t bbox_coord = tensors[0].shape[2];

  if (batch != 1) {
    std::ostringstream oss;
    oss << "(" << batch << "," << obj_cnt << "," << bbox_coord << ")";
    std::cerr << "batch size greater than 1 is not supported, current: " << oss.str() << std::endl;
    return detections;
  }

  if (bbox_coord != 4) {
    std::cerr << "unexpected error, invalid box number " << bbox_coord << std::endl;
    return detections;
  }

  float(*ptr_bbox)[4] = reinterpret_cast<float(*)[4]>(tensors[0].p_vec->data());  // 1,8400,4
  float * ptr_score = reinterpret_cast<float *>(tensors[1].p_vec->data());        // 1,8400
  float * ptr_label = reinterpret_cast<float *>(tensors[2].p_vec->data());        // 1,8400

  for (uint32_t i = 0; i < obj_cnt; ++i) {
    float score = ptr_score[i];
    // filter data to reduce computing in NMS
    if (score < score_thres_) {
      continue;
    }

    // get label tring
    std::string label;
    int label_idx = ptr_label[i];
    try {
      label = label_map_.at(label_idx);
    } catch (const std::out_of_range & e) {
      label = "unknown";
    }

    // model returns TLBR bbox, convert to TLWH cv::dnn::NMSBoxes
    float x_min = ptr_bbox[i][0];
    float y_min = ptr_bbox[i][1];
    float x_max = ptr_bbox[i][2];
    float y_max = ptr_bbox[i][3];
    float width = x_max - x_min;
    float height = y_max - y_min;

    vec_boxes.push_back(cv::Rect(x_min, y_min, width, height));
    vec_class.push_back(label);
    vec_score.push_back(score);
  }

  std::vector<int> indices;
  cv::dnn::NMSBoxes(vec_boxes, vec_score, score_thres_, iou_thres_, indices);

  for (std::vector<int>::iterator it = indices.begin(); it != indices.end(); ++it) {
    Detection detection(vec_boxes[*it].x, vec_boxes[*it].y, vec_boxes[*it].width,
        vec_boxes[*it].height, BoundingBox::Format::TLWH, vec_score[*it], vec_class[*it]);

    detections.push_back(detection);
  }

  return detections;
}

}  // namespace qrb::yolo_processor
