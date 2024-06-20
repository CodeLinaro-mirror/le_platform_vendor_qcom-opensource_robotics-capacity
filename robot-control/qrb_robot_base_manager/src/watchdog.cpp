// Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause-Clear
#include "qrb_robot_base_manager/watchdog.hpp"

#include <iostream>

#include "charger_control_msg.h"
#include "client_control_msg.h"
#include "config_msg.h"
#include "emergency_msg.h"
#include "imu_msg.h"
#include "misc_msg.h"
#include "motion_msg.h"
#include "time_sync_msg.h"

namespace qrb
{
namespace robot_base_manager
{
WatchdogException::WatchdogException() : Exception(ExceptionType::watchdog)
{
  init_exception_messages({ { static_cast<int>(WatchdogExceptionType::ROBOT_BASE_NOT_ALIVE),
      "ROBOT_BASE_NOT_"
      "ALIVE" } });
}

Watchdog::Watchdog(int timeout_interval) : running_(false), timeout_interval_(timeout_interval) {}

Watchdog & Watchdog::get_instance(int timeout_interval)
{
  static Watchdog instance(timeout_interval);
  return instance;
}

bool Watchdog::init_qrc()
{
  // qrc will reset robot base here
  if (!init_qrc_management()) {
    return false;
  }
  // TODO() workaround for pipe static create
  qrc_get_pipe(CONFIG_PIPE);
  qrc_get_pipe(MISC_PIPE);
  qrc_get_pipe(TIME_SYNC_PIPE);
  qrc_get_pipe(IMU_PIPE);
  qrc_get_pipe(ODOM_PIPE);
  qrc_get_pipe(MOTION_PIPE);
  qrc_get_pipe(CLIENT_PIPE);
  qrc_get_pipe(EMERG_PIPE);
  qrc_get_pipe(CHARGER_PIPE);
  return true;
}

void Watchdog::start_watch()
{
  running_ = true;
  pipe_ = qrc_get_pipe(MISC_PIPE);
  if (pipe_ == nullptr) {
    std::cerr << "get qrc pipe: " << CONFIG_PIPE << " failed" << std::endl;
    return;
  }
  qrc_register_message_cb(pipe_, &Watchdog::qrc_message_handle);
  sleep(3);
  monitor_thread_ = std::thread(&Watchdog::monitor, this);
}

void Watchdog::stop_watch()
{
  running_ = false;
  watchdog_msg_cond_.notify_all();
  if (monitor_thread_.joinable()) {
    monitor_thread_.join();
  }
}

void Watchdog::qrc_message_handle(struct qrc_pipe_s *, void * data, std::size_t, bool)
{
  std::unique_lock<std::mutex> lock(Watchdog::get_instance().watchdog_msg_mtx_);
  auto message = static_cast<struct watchdog_msg *>(data);

  Watchdog::get_instance().watchdog_msg_received_ = true;
  lock.unlock();
  Watchdog::get_instance().watchdog_msg_cond_.notify_all();
}

void Watchdog::monitor()
{
  WatchdogException exception{};

  while (running_) {
    std::unique_lock<std::mutex> lock(watchdog_msg_mtx_);
    if (watchdog_msg_cond_.wait_for(lock, std::chrono::seconds(timeout_interval_),
            [this] { return watchdog_msg_received_; })) {
      watchdog_msg_received_ = false;
    } else {
      std::cerr << "Watchdog warning: No message received in the last " << timeout_interval_
                << " seconds from robot base." << std::endl;
      exception.set_id(static_cast<int>(WatchdogExceptionType::ROBOT_BASE_NOT_ALIVE));
      exception.set_message(exception.get_exception_messages(
          static_cast<int>(WatchdogExceptionType::ROBOT_BASE_NOT_ALIVE)));
      if (exception_cb_) {
        exception_cb_(exception);
      }
    }
  }
}

bool Watchdog::deinit_qrc()
{
  // qrc will reset robot base
  return deinit_qrc_management();
}

void Watchdog::register_exception_callback(std::function<void(const WatchdogException &)> cb)
{
  exception_cb_ = std::move(cb);
}

}  // namespace robot_base_manager
}  // namespace qrb
