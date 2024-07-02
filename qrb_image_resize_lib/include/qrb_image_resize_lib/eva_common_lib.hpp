// Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef QRB_RESIZE_ACCELERATION__EVA_COMMON_LIB_H
#define QRB_RESIZE_ACCELERATION__EVA_COMMON_LIB_H

#include "evaMem.h"
#include "evaScale.h"
#include "evaSession.h"
#include "evaTypes.h"
#include "evaUtils.h"
#include "evaWarp.h"

#include <BufferAllocator/BufferAllocator.h>
#include <iostream>
#include <string>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

using namespace std;

namespace eva_common {
void eva_mem_free(evaMem *pMem, bool need_close = false) {
  struct dma_buf_sync buf_sync;
  buf_sync.flags = DMA_BUF_SYNC_END | DMA_BUF_SYNC_RW;
  int32_t rc = ioctl(pMem->nFD, DMA_BUF_IOCTL_SYNC, &buf_sync);
  if (rc) {
    std::cerr << "[EVA COMMON] eva mem free: ioctl failed" << std::endl;
  }
  munmap(pMem->pAddress, pMem->nSize);
  if (need_close) {
    close(pMem->nFD);
  }
  pMem->nFD = -1;
  pMem->pAddress = NULL;
  delete pMem;
}

// release the eva image object.
void eva_image_free(evaImage *image) { eva_mem_free(image->pBuffer); }

// convert the fd info into eva image 's pBuffer.
int eva_fd_convert_mem(const int32_t &fd, const uint32_t &size, evaMem **mem) {
  evaMem *pMem = new evaMem();
  if (pMem == NULL) {
    std::cerr << "[EVA COMMON] fd convert mem: create Mem failed" << std::endl;
    return -1;
  }
  pMem->eType = EVA_MEM_NON_SECURE;
  pMem->nSize = size;
  pMem->nFD = fd;
  uint8_t *tmp = (uint8_t *)mmap(NULL, size, PROT_READ, MAP_SHARED, fd, 0);
  if (tmp == MAP_FAILED) {
    std::cerr << "[EVA COMMON] fd convert mem: mmap failed" << std::endl;
    delete pMem;
    return -1;
  }
  pMem->pAddress = tmp;
  struct dma_buf_sync buf_sync;
  buf_sync.flags = DMA_BUF_SYNC_START | DMA_BUF_SYNC_READ;
  int32_t rc = ioctl(fd, DMA_BUF_IOCTL_SYNC, &buf_sync);
  if (rc) {
    std::cerr << "[EVA COMMON] fd convert mem: ioctl failed" << std::endl;
    delete pMem;
    return -1;
  }
  *mem = pMem;
  return 0;
}

// use the unalignment width and height to storage in eva image 's sImageInfo.
int eva_image_param(const uint32_t &width, const uint32_t &height,
                    const std::string &color_format, evaImage *image) {
  image->sImageInfo.nWidth = width;
  image->sImageInfo.nHeight = height;
  evaImageInfo pQuerySrcImageInfo;
  evaColorFormat eva_color_format = (evaColorFormat)0;
  std::string nv12 = "nv12";
  std::string mono8 = "mono8";
  if ((nv12.compare(color_format)) == 0) {
    eva_color_format = EVA_COLORFORMAT_NV12;
  } else if ((mono8.compare(color_format)) == 0) {
    eva_color_format = EVA_COLORFORMAT_GRAY_8BIT;
  }
  evaStatus queryimage_status =
      evaQueryImageInfo(eva_color_format, width, height, &pQuerySrcImageInfo);
  if (queryimage_status != EVA_SUCCESS) {
    std::cerr << "[EVA COMMON] query image status failed" << std::endl;
    return -1;
  }
  for (uint32_t index = 0; index < pQuerySrcImageInfo.nPlane; index++) {
    image->sImageInfo.nWidthStride[index] =
        pQuerySrcImageInfo.nWidthStride[index];
    image->sImageInfo.nAlignedSize[index] =
        pQuerySrcImageInfo.nAlignedSize[index];
  }
  image->sImageInfo.nPlane = pQuerySrcImageInfo.nPlane;
  if (pQuerySrcImageInfo.nTotalSize % 4096 == 0) {
    image->sImageInfo.nTotalSize = pQuerySrcImageInfo.nTotalSize;
  } else {
    image->sImageInfo.nTotalSize =
        (pQuerySrcImageInfo.nTotalSize / 4096 + 1) * 4096;
  }
  image->sImageInfo.eFormat = eva_color_format;
  return 0;
}

// alloc the buffer in dma_buf, need call eva_image_param to get the total size
// before this api.
evaStatus eva_mem_alloc(uint32_t size, const std::string &heapName,
                        evaMemSecureType eSecureType, evaMem **mem) {
  evaMem *pMem = new evaMem();
  if (pMem == NULL) {
    std::cerr << "[EVA COMMON] eva image alloc: create Mem failed" << std::endl;
    return EVA_EFAIL;
  }
  BufferAllocator allocator;
  uint32_t alignment = 0x100000;
  int32_t m_fd = allocator.Alloc(heapName, size, 0, alignment);
  if (m_fd < 0) {
    std::cerr << "[EVA COMMON] eva image alloc: alloc failed" << std::endl;
    delete pMem;
    return EVA_EFAIL;
  }
  uint8_t *dst =
      (uint8_t *)mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, m_fd, 0);
  if (dst == MAP_FAILED) {
    std::cerr << "[EVA COMMON] eva image alloc: mmap failed" << std::endl;
    delete pMem;
    return EVA_EFAIL;
  }
  struct dma_buf_sync buf_sync;
  buf_sync.flags = DMA_BUF_SYNC_START | DMA_BUF_SYNC_RW;
  int32_t rc = ioctl(m_fd, DMA_BUF_IOCTL_SYNC, &buf_sync);
  if (rc) {
    std::cerr << "[EVA COMMON] eva image alloc: ioctl failed" << std::endl;
    delete pMem;
    return EVA_EFAIL;
  }
  pMem->eType = eSecureType;
  pMem->nSize = size;
  pMem->nFD = m_fd;
  pMem->pAddress = dst;
  *mem = pMem;
  return EVA_SUCCESS;
}

// alloc the image in dma_buf, need call eva_image_param to get the total size
// before this api.
evaStatus eva_image_alloc(const std::string &heapName,
                          evaMemSecureType eSecureType, evaImage *image) {
  return eva_mem_alloc(image->sImageInfo.nTotalSize, heapName, eSecureType,
                       &(image->pBuffer));
}

}; // namespace eva_common

#endif // QRB_RESIZE_ACCELERATION__EVA_COMMON_LIB_H
