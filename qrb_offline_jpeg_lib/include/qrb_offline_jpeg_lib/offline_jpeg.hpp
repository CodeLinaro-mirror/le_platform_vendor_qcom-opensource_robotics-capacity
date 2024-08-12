// Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef QRB_OFFLINE_JPEG_LIB__OFFLINE_JPEG_HPP_
#define QRB_OFFLINE_JPEG_LIB__OFFLINE_JPEG_HPP_

#include "qrb_offline_jpeg_lib/dma_buffer.hpp"
#include "qrb_offline_jpeg_lib/offline_jpeg_common.hpp"

#define HEIGHT_ALIGN_SIZE 32
#define WIDTH_ALIGN_SIZE 128

#define NV12_BUFFER_RATIO 1.5
#define JPEG_BUFFER_RATIO 2
#define INPUT_BUFFER_RATIO 2

namespace qrb::offline_jpeg_lib
{
enum class InputFormat
{
  nv12,
  nv21,
};

class QrbJpegEncoder
{
private:
  QrbJpegEncoder();

public:
  ~QrbJpegEncoder();
  static QrbJpegEncoder & get_instance();
  bool start_encoder(unsigned int width,
      unsigned int height,
      InputFormat format,
      void * data,
      std::function<void(std::shared_ptr<DmaBuffer>, size_t)> cb);

private:
  void deinit();
  bool init(unsigned int width, unsigned int height);
  void set_encode_callback(std::function<void(std::shared_ptr<DmaBuffer>, size_t)> cb);
  bool set_input(void * data);
  bool process();
  bool init_buffers(unsigned int width, unsigned int height);
  bool init_offline_jpeg();
  void layout_unalign_adjust_height(void * data);
  void layout_unalign_adjust_width(void * data);
  size_t align_generic(size_t operand, size_t alignment);

  std::shared_ptr<DmaBuffer> in_buf_;
  std::shared_ptr<DmaBuffer> out_buf_;
  std::shared_ptr<OfflineJPEG> encoder_;
  std::function<void(std::shared_ptr<DmaBuffer> buf, size_t encoded_size)> encode_callback_;

  bool initialized_ = false;
  size_t width_;
  size_t height_;
  size_t width_align_;
  size_t height_align_;
};

}  // namespace qrb::offline_jpeg_lib

#endif  // QRB_OFFLINE_JPEG_LIB__OFFLINE_JPEG_HPP_
