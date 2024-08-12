// Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef QRB_OFFLINE_JPEG_LIB__OFFLINE_JPEG_COMMON_HPP_
#define QRB_OFFLINE_JPEG_LIB__OFFLINE_JPEG_COMMON_HPP_

#include <cstdint>
#include <sys/ioctl.h>
#include <sys/mman.h>

#include <qmmf-sdk/qmmf_offline_jpeg_params.h>
#include <qmmf-sdk/qmmf_recorder.h>
#include <qmmf-sdk/qmmf_recorder_params.h>

namespace qrb::offline_jpeg_lib
{
typedef enum ChiStreamFormat
{
  ///< Carries data which does not have a standard image structure (e.g. JPEG)
  ChiStreamFormatBlob = 0x00000021,
  ///< Format is up to the device-specific Gralloc implementation.
  ChiStreamFormatImplDefined = 0x00000022,
} CHISTREAMFORMAT;

class OfflineJPEG
{
public:
  OfflineJPEG();
  ~OfflineJPEG();

  bool JPEGCreate(unsigned int width, unsigned int height, qmmf::recorder::OfflineJpegCb callback);
  bool JPEGProcess(int in_fd, int out_fd);
  bool JPEGDestroy();

private:
  std::shared_ptr<qmmf::recorder::Recorder> recorder_;
};

}  // namespace qrb::offline_jpeg_lib

#endif  // QRB_OFFLINE_JPEG_LIB__OFFLINE_JPEG_COMMON_HPP_
