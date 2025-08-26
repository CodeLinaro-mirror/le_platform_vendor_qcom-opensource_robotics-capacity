// Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "qrb_offline_jpeg_lib/offline_jpeg_common.hpp"

#include <iostream>

namespace qrb::offline_jpeg_lib
{
OfflineJPEG::OfflineJPEG()
{
  recorder_ = std::make_shared<qmmf::recorder::Recorder>();
  if (!recorder_) {
    std::cerr << "QMMF Recorder creation failed!" << std::endl;
    return;
  }

  qmmf::recorder::RecorderCb cbs;
  cbs.event_cb = [&](qmmf::recorder::EventType type, void * data, size_t size) {
    (void)data;
    (void)size;
    std::cerr << "qmmf recorder type: " << static_cast<uint32_t>(type) << std::endl;
  };

  if (recorder_->Connect(cbs)) {
    std::cerr << "QMMF Recorder Connect failed!" << std::endl;
  }
}

OfflineJPEG::~OfflineJPEG()
{
  recorder_->Disconnect();
}

// only support NV12 to JPEG
bool OfflineJPEG::JPEGCreate(unsigned int width,
    unsigned int height,
    qmmf::recorder::OfflineJpegCb callback)
{
  qmmf::OfflineJpegCreateParams jpeg_params;

  jpeg_params.process_mode = 0;
  jpeg_params.in_buffer.width = width;
  jpeg_params.in_buffer.height = height;
  jpeg_params.in_buffer.format = qmmf::recorder::VideoFormat::kNV12;

  jpeg_params.out_buffer.width = width;
  jpeg_params.out_buffer.height = height;
  jpeg_params.out_buffer.format = qmmf::recorder::VideoFormat::kJPEG;

  if (!recorder_) {
    return false;
  }

  if (uint32_t ret = recorder_->CreateOfflineJPEG(jpeg_params, callback) != 0) {
    std::cerr << "Cannot create the JPEG encoder, ret: " << ret << std::endl;
    return false;
  }

  return true;
}

bool OfflineJPEG::JPEGProcess(int in_fd, int out_fd)
{
  qmmf::OfflineJpegProcessParams proc_params;
  proc_params.in_buf_fd = in_fd;
  proc_params.out_buf_fd = out_fd;

  if (!recorder_) {
    return false;
  }

  if (recorder_->EncodeOfflineJPEG(proc_params) != 0) {
    std::cerr << "Failed to execute the Jpeg encoder" << std::endl;
    return false;
  }

  return true;
}

bool OfflineJPEG::JPEGDestroy()
{
  if (!recorder_) {
    return false;
  }
  if (recorder_->DestroyOfflineJPEG() != 0) {
    std::cerr << "Failed to destroy OfflineJPEG" << std::endl;
    return false;
  }

  return true;
}

}  // namespace qrb::offline_jpeg_lib
