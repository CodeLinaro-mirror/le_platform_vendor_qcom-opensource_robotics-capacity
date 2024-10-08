/*
**************************************************************************************************
* Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
* SPDX-License-Identifier: BSD-3-Clause-Clear
**************************************************************************************************
*/

#ifndef QRB_VIDEO_V4L2__LOG_HPP_
#define QRB_VIDEO_V4L2__LOG_HPP_

#include <glog/logging.h>

#include <cstdarg>
#include <mutex>

namespace qrb::video_v4l2
{
class Log
{
public:
  Log() = default;
  ~Log() = default;

  static std::once_flag flag;

  static void init()
  {
    std::call_once(flag, []() {
      google::InitGoogleLogging("video_v4l2");
      google::LogToStderr();
    });
  }

  static void logError(const char * fmt, ...)
  {
    init();
    va_list args;
    va_start(args, fmt);
    LOG(ERROR) << format(fmt, args);
    va_end(args);
  }

  static void logWarning(const char * fmt, ...)
  {
    init();
    va_list args;
    va_start(args, fmt);
    LOG(WARNING) << format(fmt, args);
    va_end(args);
  }

  static void logInfo(const char * fmt, ...)
  {
    init();
    va_list args;
    va_start(args, fmt);
    LOG(INFO) << format(fmt, args);
    va_end(args);
  }

  static std::string format(const char * fmt, std::va_list args)
  {
    const int n = vsnprintf(nullptr, 0, fmt, args);
    std::string s;
    if (s.capacity() < n) {
      s.reserve(n);
    }
    s.resize(n);
    vsnprintf(s.data(), n + 1, fmt, args);

    return s;
  }
};

#define LOGI(fmt, ...) Log::logInfo(fmt, ##__VA_ARGS__)
#define LOGW(fmt, ...) Log::logWarning(fmt, ##__VA_ARGS__)
#define LOGE(fmt, ...) Log::logError(fmt, ##__VA_ARGS__)

}  // namespace qrb::video_v4l2

#endif  // QRB_VIDEO_V4L2__LOG_HPP_
