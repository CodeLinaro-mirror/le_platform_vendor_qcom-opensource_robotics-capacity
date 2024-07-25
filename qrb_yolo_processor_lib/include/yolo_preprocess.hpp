// Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef _QRB_YOLO_PRE_PROCESS_CPP_
#define _QRB_YOLO_PRE_PROCESS_CPP_

#include <array>
#include <iostream>

#include "common.hpp"
#include "opencv2/core.hpp"
#include "opencv2/imgproc.hpp"
#include "opencv2/opencv.hpp"

namespace qrb::yolo_processor
{
class YoloPreProcessor
{
public:
  /**
   * \brief YoloPreProcessor constructer
   * \param shape: the input tensor shape required by YOLO model
   *    - shape[0] - batch size, supported batch=1 only
   *    - shape[1] - col (image width)
   *    - shape[2] - row (image height)
   *    - shape[3] - channel, supported RGB(channel=3) only
   * \param dtype: the data type required by model, supported float32 only currently
   */
  YoloPreProcessor(std::array<int, 4> & shape, DataType dtype);
  ~YoloPreProcessor() = default;

  /**
   * \brief convert a cv::Mat image to raw data and store in given buffer
   * \param img: image in cv::Mat format
   * \param buf: pointer to buffer to stored processed image data
   * \param size:size of buffer
   * \return
   *    On success: Return pointer pointing to buf
   *    On failure: Return nullptr
   */
  bool process(const cv::Mat & img, void * const buf, const int size);

  /**
   * \brief convert a image file to raw data and store in given buffer
   * \param img_path: path of a image file
   * \param buf: pointer to buffer to stored processed image data
   * \param size:size of buffer
   * \return
   *    On success: Return pointer pointing to buf
   *    On failure: Return nullptr
   */
  bool process(const std::string & img_path, void * const buf, const int size);

private:
  /**
   * \brief convert image in cv::Mat type to raw data and store in "buf"
   * \param img: const raw image data input
   * \param buf: pointer to buffer to stored processed image data
   * \param size: size of buffer
   * \return
   *    On success: Return pointer pointing to buf
   *    On failure: Return nullptr
   */
  bool process_core(const cv::Mat & img, void * const buf, const int size);

  std::array<int, 4> shape_;
  DataType dtype_;
};

}  // namespace qrb::yolo_processor

#endif  // _QRB_YOLO_PRE_PROCESS_CPP_