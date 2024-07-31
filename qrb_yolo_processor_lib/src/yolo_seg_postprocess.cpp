// Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include <yaml-cpp/yaml.h>

#include <cstdint>
#include <vector>

#include "opencv2/core.hpp"
#include "opencv2/imgproc.hpp"
#include "opencv2/opencv.hpp"
#include "yolo_seg_postprocess.hpp"

namespace qrb::yolo_processor
{
YoloSegPostProcessor::YoloSegPostProcessor(const std::string & label_file,
    float score_thres,
    float iou_thres,
    float eta,
    int top_k)
  : score_thres_(score_thres), iou_thres_(iou_thres), eta_(eta), top_k_(top_k)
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

void YoloSegPostProcessor::validate_input_params(const std::vector<Tensor> & tensors)
{
  std::ostringstream oss;

  if (tensors.size() != 5) {
    oss << "Expect 5 tensors, but got: " << tensors.size();
    throw std::invalid_argument(oss.str());
  }

  const Tensor & tensor_bbox = tensors[0];
  const Tensor & tensor_score = tensors[1];
  const Tensor & tensor_mask = tensors[2];
  const Tensor & tensor_label = tensors[3];
  const Tensor & tensor_proto = tensors[4];

  bool err = true;
  do {
    // tensor_bbox shape check
    if (tensor_bbox.shape[0] != 1 || tensor_bbox.shape[2] != 4 ||
        tensor_bbox.dtype != DataType::FLOAT32) {
      oss << "bad tensor_bbox: (" << tensor_bbox.shape[0] << "," << tensor_bbox.shape[1] << ","
          << tensor_bbox.shape[2] << "), dtype=" << static_cast<int>(tensor_bbox.dtype);
      break;
    }

    // tensor_score shape check
    if (tensor_score.shape[0] != 1 || tensor_score.dtype != DataType::FLOAT32) {
      oss << "bad tensor_score: (" << tensor_score.shape[0] << "," << tensor_score.shape[1] << "), "
          << "dtype: " << static_cast<int>(tensor_score.dtype);
      break;
    }

    // tensor_label shape check
    if (tensor_label.shape[0] != 1 || tensor_label.dtype != DataType::FLOAT32) {
      oss << "bad tensor_label: (" << tensor_label.shape[0] << "," << tensor_label.shape[1] << "), "
          << "dtype: " << static_cast<int>(tensor_label.dtype);
      break;
    }

    // tensor_mask shape check
    if (tensor_mask.shape[0] != 1 || tensor_mask.shape[2] != 32 ||
        tensor_mask.dtype != DataType::FLOAT32) {
      oss << "bad tensor_label: (" << tensor_label.shape[0] << "," << tensor_label.shape[1] << "), "
          << "dtype: " << static_cast<int>(tensor_label.dtype);
      break;
    }

    // tensor_proto shape check
    if (tensor_proto.shape[0] != 1 || tensor_proto.shape[1] != 32 || tensor_proto.shape[2] != 160 ||
        tensor_proto.shape[3] != 160 || tensor_proto.dtype != DataType::FLOAT32) {
      oss << "bad tensor_label: (" << tensor_label.shape[0] << "," << tensor_label.shape[1] << "), "
          << "dtype: " << static_cast<int>(tensor_label.dtype);
      break;
    }

    // obj count check
    if (tensor_bbox.shape[1] != tensor_score.shape[1] ||
        tensor_bbox.shape[1] != tensor_label.shape[1] ||
        tensor_bbox.shape[1] != tensor_mask.shape[1]) {
      oss << "Inconsistent obj count, "
          << " tensor_bbox=" << tensor_bbox.shape[1] << " tensor_score=" << tensor_score.shape[1]
          << " tensor_label=" << tensor_label.shape[1] << " tensor_mask=" << tensor_mask.shape[1];
      break;
    }
    err = false;
  } while (0);

  if (err) {
    throw std::invalid_argument(oss.str());
  }
}

void YoloSegPostProcessor::non_maximum_suppression(const std::vector<Tensor> & tensors,
    const float score_thres,
    const float iou_thres,
    std::vector<int> & indices,
    const float eta,
    const int top_k)
{
  const Tensor & tensor_bbox = tensors[0];
  const Tensor & tensor_score = tensors[1];

  std::vector<int> indices_1st;
  std::vector<cv::Rect> bboxes;
  std::vector<float> scores;

  // allocate mem for perf, assuming the valid objects is around NMS_RESERVE_CNT
  const int NMS_RESERVE_CNT = 16;
  indices_1st.reserve(NMS_RESERVE_CNT);
  bboxes.reserve(NMS_RESERVE_CNT);
  scores.reserve(NMS_RESERVE_CNT);

  float(*ptr_bbox)[4] = reinterpret_cast<float(*)[4]>(tensor_bbox.p_vec->data());
  float * ptr_score = reinterpret_cast<float *>(tensor_score.p_vec->data());

  for (uint32_t i = 0; i < tensor_bbox.shape[1]; ++i) {
    if (ptr_score[i] < score_thres) {
      continue;
    }
    indices_1st.emplace_back(i);

    // model returns TLBR bbox, convert to TLWH
    BoundingBox box =
        BoundingBox({ ptr_bbox[i][0], ptr_bbox[i][1], ptr_bbox[i][2], ptr_bbox[i][3] },
            BoundingBox::Format::TLBR)
            .to_fmt(BoundingBox::Format::TLWH);

    bboxes.emplace_back(cv::Rect(box[0], box[1], box[2], box[3]));
    scores.emplace_back(ptr_score[i]);
  }

  // cv::NMS processing
  std::vector<int> indices_2nd;
  cv::dnn::NMSBoxes(bboxes, scores, score_thres, iou_thres, indices_2nd, eta, top_k);

  // get final indices
  indices.reserve(indices_2nd.size());
  for (auto & idx : indices_2nd) {
    indices.emplace_back(indices_1st[idx]);
  }
}

void YoloSegPostProcessor::process_mask(const std::vector<std::vector<float>> & protos,
    const std::vector<std::vector<float>> & mask_in,
    const std::vector<BoundingBox> & bboxes,
    const std::vector<int> & shape,
    std::vector<std::vector<uint8_t>> & bin_masks)
{
  size_t n = mask_in.size();            // number of valid instance
  size_t mask_dim = mask_in[0].size();  // YOLOv8_SEG: 32
  size_t mask_size = protos[0].size();  // mask_h* mask_w, YOLOv8_SEG: 160*160

  if (protos.size() != mask_dim) {
    throw std::invalid_argument("Invalid matrix dimensions for multiplication");
  }

  // alloc buf for vector in advance
  bin_masks.resize(n);
  for (auto & bin_mask : bin_masks) {
    bin_mask.reserve(mask_size);
  }

  // matrix multiplication
  for (size_t i = 0; i < n; ++i) {
    for (size_t j = 0; j < mask_size; ++j) {
      double res_ij = 0.0;

      for (size_t k = 0; k < mask_dim; ++k) {
        res_ij += mask_in[i][k] * protos[k][j];
      }

      if (res_ij >= 0.0) {
        bin_masks[i].push_back(255);
      } else {
        bin_masks[i].push_back(0);
      }
    }
  }
}

void YoloSegPostProcessor::process(const std::vector<Tensor> & tensors,
    std::vector<YoloInstance> & instances)
{
  validate_input_params(tensors);
  std::vector<int> valid_instances;
  non_maximum_suppression(tensors, score_thres_, iou_thres_, valid_instances, eta_, top_k_);

  int n = valid_instances.size();
  if (n == 0) {
    return;
  }

  // initialization
  float(*ptr_bbox)[4] = reinterpret_cast<float(*)[4]>(tensors[0].p_vec->data());
  float * ptr_score = reinterpret_cast<float *>(tensors[1].p_vec->data());
  float * ptr_mask = reinterpret_cast<float *>(tensors[2].p_vec->data());
  float * ptr_label = reinterpret_cast<float *>(tensors[3].p_vec->data());
  float * ptr_proto_mask = reinterpret_cast<float *>(tensors[4].p_vec->data());

  int mask_size = 160 * 160;
  int mask_dims = 32;

  // proto mask, store it as vector: [1,32,160,160] --> [32, 160*160]
  std::vector<std::vector<float>> vec_proto_mask;
  vec_proto_mask.reserve(mask_dims);

  for (int i = 0; i < mask_dims; ++i) {
    float * p_head = ptr_proto_mask + i * mask_size;
    float * p_tail = p_head + mask_size;
    std::vector<float> proto_mask(p_head, p_tail);

    vec_proto_mask.push_back(std::move(proto_mask));
  }

  // mask_in for objects, [n, 32]
  std::vector<std::vector<float>> vec_mask;
  vec_mask.reserve(n);
  for (auto & idx : valid_instances) {
    float * p_head = ptr_mask + idx * mask_dims;
    float * p_tail = p_head + mask_dims;
    std::vector<float> mask(p_head, p_tail);

    vec_mask.push_back(std::move(mask));
  }

  // instance mask processing
  std::vector<BoundingBox> vec_bbox;
  vec_bbox.reserve(n);
  for (auto & idx : valid_instances) {
    float * p = ptr_bbox[idx];
    BoundingBox bbox = BoundingBox({ p[0], p[1], p[2], p[3] }, BoundingBox::Format::TLBR);
    vec_bbox.push_back(bbox);
  }

  std::vector<int> box_shape = { 640, 640 };  // fixed value required by model
  std::vector<std::vector<uint8_t>> bin_masks;
  process_mask(vec_proto_mask, vec_mask, vec_bbox, box_shape, bin_masks);

  int iter_count = 0;
  for (auto & idx : valid_instances) {
    float score = ptr_score[idx];

    std::string label;
    try {
      label = label_map_.at(ptr_label[idx]);
    } catch (const std::out_of_range & e) {
      label = "unknown";
    }

    iter_count++;

    YoloInstance instance(ptr_bbox[idx][0], ptr_bbox[idx][1], ptr_bbox[idx][2], ptr_bbox[idx][3],
        BoundingBox::Format::TLBR, score, label);
    instance.mask = std::move(bin_masks[iter_count]);

    instances.push_back(instance);
  }
}

}  // namespace qrb::yolo_processor
