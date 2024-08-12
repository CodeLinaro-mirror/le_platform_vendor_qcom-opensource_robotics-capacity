// Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "qrb_offline_jpeg_lib/offline_jpeg.hpp"

#include <iostream>

namespace qrb::offline_jpeg_lib
{
QrbJpegEncoder::QrbJpegEncoder() {}

QrbJpegEncoder::~QrbJpegEncoder()
{
  if (initialized_) {
    deinit();
  }
}

void QrbJpegEncoder::deinit()
{
  if (in_buf_ != nullptr) {
    in_buf_->release();
    in_buf_ = nullptr;
  }

  if (out_buf_ != nullptr) {
    out_buf_->release();
    out_buf_ = nullptr;
  }

  if (encoder_ != nullptr) {
    encoder_->JPEGDestroy();
    encoder_ = nullptr;
  }

  initialized_ = false;
}

QrbJpegEncoder & QrbJpegEncoder::get_instance()
{
  static QrbJpegEncoder instance;
  return instance;
}

size_t QrbJpegEncoder::align_generic(size_t operand, size_t alignment)
{
  int remainder = operand % alignment;
  return (0 == remainder) ? (operand) : (operand - remainder + alignment);
}

bool QrbJpegEncoder::init(unsigned int width, unsigned int height)
{
  if (initialized_ && width == width_ && height == height_) {
    return true;
  } else {
    deinit();
  }

  if (!init_buffers(width, height)) {
    deinit();
    return false;
  }

  if (!init_offline_jpeg()) {
    deinit();
    return false;
  }

  initialized_ = true;
  return true;
}

bool QrbJpegEncoder::init_buffers(unsigned int width, unsigned int height)
{
  width_ = width;
  height_ = height;
  width_align_ = align_generic(width, WIDTH_ALIGN_SIZE);
  height_align_ = align_generic(height, HEIGHT_ALIGN_SIZE);
  size_t in_size =
      align_generic(width_align_ * height_align_ * INPUT_BUFFER_RATIO, ION_SECURE_HEAP_ALIGNMENT);
  size_t out_size =
      align_generic(width_align_ * height_align_ * JPEG_BUFFER_RATIO, ION_SECURE_HEAP_ALIGNMENT);

  in_buf_ = DmaBuffer::alloc(in_size);
  if (in_buf_ == nullptr) {
    std::cerr << "DmaBuffer::alloc in_buf failed" << std::endl;
    return false;
  }

  out_buf_ = DmaBuffer::alloc(out_size);
  if (out_buf_ == nullptr) {
    std::cerr << "DmaBuffer::alloc out_buf failed" << std::endl;
    return false;
  }

  if (!in_buf_->map()) {
    std::cerr << "DmaBuffer::map in_buf failed" << std::endl;
    return false;
  }

  if (!out_buf_->map()) {
    std::cerr << "DmaBuffer::map out_buf failed" << std::endl;
    return false;
  }

  return true;
}

bool QrbJpegEncoder::init_offline_jpeg()
{
  auto callback = [&](int, size_t size) {
    if (encode_callback_ != nullptr) {
      encode_callback_(out_buf_, size);
    } else {
      std::cerr << "offline jpeg encode callback is null" << std::endl;
    }
  };

  encoder_ = std::make_shared<OfflineJPEG>();
  if (!encoder_->JPEGCreate(width_, height_, callback)) {
    std::cerr << "offline JPEG create failed" << std::endl;
    return false;
  }

  return true;
}

void QrbJpegEncoder::set_encode_callback(std::function<void(std::shared_ptr<DmaBuffer>, size_t)> cb)
{
  encode_callback_ = cb;
}

void QrbJpegEncoder::layout_unalign_adjust_width(void * data)
{
  unsigned int dst_pos = 0;
  unsigned int src_pos = 0;
  // copy Y data
  for (unsigned int i = 0; i < height_; i++) {
    memcpy((char *)(in_buf_->addr()) + dst_pos, (char *)data + src_pos, width_);
    dst_pos += width_;
    src_pos += width_;
    memset((char *)(in_buf_->addr()) + dst_pos, 0, width_align_ - width_);
    dst_pos += (width_align_ - width_);
  }
  // add padding for height_align lines for Y data
  if (height_align_ != height_) {
    memset((char *)(in_buf_->addr()) + dst_pos, 0, (width_align_) * (height_align_ - height_));
    dst_pos += ((width_align_) * (height_align_ - height_));
  }
  // copy UV data
  for (unsigned int i = 0; i < height_ / 2; i++) {
    memcpy((char *)(in_buf_->addr()) + dst_pos, (char *)data + src_pos, width_);
    dst_pos += width_;
    src_pos += width_;
    // add padding for width_align_
    memset((char *)(in_buf_->addr()) + dst_pos, 0, width_align_ - width_);
    dst_pos += (width_align_ - width_);
  }
  // add padding for height_align lines for UV data
  if (height_align_ != height_) {
    memset((char *)(in_buf_->addr()) + dst_pos, 0, (width_align_) * (height_align_ - height_) / 2);
  }
}

void QrbJpegEncoder::layout_unalign_adjust_height(void * data)
{
  unsigned int dst_pos = 0;
  unsigned int src_pos = 0;
  // copy Y data
  memcpy((char *)(in_buf_->addr()), (char *)data, height_ * width_);
  dst_pos += (height_ * width_);
  src_pos += (height_ * width_);
  // add padding for height_align lines for Y data
  memset((char *)(in_buf_->addr()) + dst_pos, 0, (height_align_ - height_) * width_);
  dst_pos += ((height_align_ - height_) * width_);
  // copy UV data
  memcpy((char *)(in_buf_->addr()) + dst_pos, (char *)data + src_pos, height_ * width_ / 2);
}

bool QrbJpegEncoder::set_input(void * data)
{
  if (!in_buf_->sync_start()) {
    return false;
  }

  if (width_align_ == width_) {
    if (height_align_ == height_) {
      memcpy(in_buf_->addr(), data, height_ * width_ * NV12_BUFFER_RATIO);
    } else {
      layout_unalign_adjust_height(data);
    }
  } else {
    layout_unalign_adjust_width(data);
  }

  if (!in_buf_->sync_end()) {
    return false;
  }

  return true;
}

bool QrbJpegEncoder::process()
{
  if (encoder_ == nullptr) {
    return false;
  }

  if (!encoder_->JPEGProcess(in_buf_->fd(), out_buf_->fd())) {
    return false;
  }

  return true;
}

bool QrbJpegEncoder::start_encoder(unsigned int width,
    unsigned int height,
    InputFormat format,
    void * data,
    std::function<void(std::shared_ptr<DmaBuffer>, size_t)> cb)
{
  if (format != InputFormat::nv12) {
    std::cerr << "input image format not support" << std::endl;
    return false;
  }
  if (!init(width, height)) {
    std::cerr << "init offline encoder failed" << std::endl;
    return false;
  }

  set_encode_callback(cb);

  if (!set_input(data)) {
    std::cerr << "set input layout failed" << std::endl;
    return false;
  }

  if (!process()) {
    std::cerr << "offline encoder process failed" << std::endl;
    return false;
  }
  return true;
}

}  // namespace qrb::offline_jpeg_lib
