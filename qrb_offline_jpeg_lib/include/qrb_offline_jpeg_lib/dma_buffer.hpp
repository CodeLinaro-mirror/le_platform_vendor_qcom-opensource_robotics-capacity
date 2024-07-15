// Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef QRB_OFFLINE_JPEG_LIB__DMA_BUFFER_HPP_
#define QRB_OFFLINE_JPEG_LIB__DMA_BUFFER_HPP_

#include <linux/dma-buf.h>
#include <unistd.h>

#include <cstdint>
#include <iostream>
#include <memory>

#define ION_SECURE_HEAP_ALIGNMENT 0x100000

namespace qrb::offline_jpeg_lib
{
class DmaBuffer
{
public:
  DmaBuffer(int fd, size_t size);
  ~DmaBuffer();
  static std::shared_ptr<DmaBuffer> alloc(size_t size);
  bool release();
  bool map();
  bool sync_start();
  bool sync_end();
  bool sync_copy_to(void * buf, size_t size);

  int fd() const { return fd_; }
  size_t size() const { return size_; }
  void * addr() const { return addr_; }

private:
  int fd_ = 0;
  size_t size_ = 0;
  void * addr_ = nullptr;
  struct dma_buf_sync sync_ = { 0 };
};

}  // namespace qrb::offline_jpeg_lib

#endif  // QRB_OFFLINE_JPEG_LIB__DMA_BUFFER_HPP_
