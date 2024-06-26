// Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "qrb_offline_jpeg_lib/dma_buffer.hpp"

#include <BufferAllocator/BufferAllocator.h>
#include <sys/ioctl.h>
#include <sys/mman.h>

#include <future>
#include <iostream>

namespace qrb::offline_jpeg_lib
{
DmaBuffer::DmaBuffer(int fd, size_t size) : fd_(fd), size_(size) {}

DmaBuffer::~DmaBuffer()
{
  release();
}

std::shared_ptr<DmaBuffer> DmaBuffer::alloc(size_t size)
{
  static BufferAllocator dma_allocator;
  int fd = dma_allocator.Alloc("qcom,system", size, 0, ION_SECURE_HEAP_ALIGNMENT);
  if (fd < 0) {
    std::cerr << "BufferAllocator::Alloc failed" << std::endl;
    return nullptr;
  }
  return std::make_shared<DmaBuffer>(fd, size);
}

bool DmaBuffer::map()
{
  addr_ = mmap(NULL, size_, PROT_READ | PROT_WRITE, MAP_SHARED, fd_, 0);
  if (addr_ == MAP_FAILED) {
    std::cerr << __FUNCTION__ << "mmap failed!" << std::endl;
    return false;
  }
  return true;
}

bool DmaBuffer::sync_start()
{
  sync_.flags = DMA_BUF_SYNC_START | DMA_BUF_SYNC_RW;
  if (ioctl(fd_, DMA_BUF_IOCTL_SYNC, &sync_) != 0) {
    std::cerr << "DmaBuffer: sync start failed" << std::endl;
    return false;
  }
  return true;
}

bool DmaBuffer::sync_end()
{
  sync_.flags = DMA_BUF_SYNC_END | DMA_BUF_SYNC_RW;
  if (ioctl(fd_, DMA_BUF_IOCTL_SYNC, &sync_) != 0) {
    std::cerr << "DmaBuffer: sync end failed" << std::endl;
    return false;
  }
  return true;
}

bool DmaBuffer::sync_copy_to(void * buf, size_t size)
{
  if (!sync_start()) {
    return false;
  }
  memcpy(buf, addr_, size);
  if (!sync_end()) {
    return false;
  }
  return true;
}

bool DmaBuffer::release()
{
  if (addr_ != nullptr) {
    munmap(addr_, size_);
    addr_ = nullptr;
  }
  close(fd_);
  return true;
}

}  // namespace qrb::offline_jpeg_lib
