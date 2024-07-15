// Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "qrb_audio_common_lib/audio_common_wrapper.hpp"
#include "stdio.h"
#include <fcntl.h>
#include <set>
#include <stdexcept>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

namespace qrb {
namespace audio_common_lib {

intptr_t audio_stream_open(const audio_stream_info &stream_info,
                           stream_event_callback_func event_callback) {
  return (intptr_t)CommonAudioStream::audio_stream_open(stream_info,
                                                        event_callback);
}

int audio_stream_start(intptr_t stream) {
  if (stream) {
    CommonAudioStream *current_stream = ((CommonAudioStream *)stream);

    if (current_stream)
      return current_stream->start_stream();
  } else {
    printf("Invailed ptr\n");
    return -EIO;
  }
}

int audio_stream_mute(intptr_t stream, bool mute) {
  if (stream) {
    CommonAudioStream *current_stream = ((CommonAudioStream *)stream);
    if (current_stream)
      return current_stream->mute_stream(mute);
  } else {
    printf("Invailed ptr\n");
    return -EIO;
  }
}

int audio_stream_stop(intptr_t stream) {
  if (stream) {
    CommonAudioStream *current_stream = ((CommonAudioStream *)stream);
    if (current_stream)
      return current_stream->stop_stream();
  } else {
    printf("Invailed ptr\n");
    return -EIO;
  }
}

int audio_stream_close(intptr_t stream) {
  if (stream) {
    CommonAudioStream *current_stream = ((CommonAudioStream *)stream);
    int ret = current_stream->close_stream();
    if (!ret) {
      if (current_stream)
        delete current_stream;
      return 0;
    }
  } else {
    printf("Invailed ptr\n");
  }
  return -EIO;
}

size_t audio_stream_write(intptr_t stream, size_t length, void *buf) {
  CommonAudioStream *current_stream = ((CommonAudioStream *)stream);
  pa_stream *pulse_stream = (pa_stream *)(current_stream->get_stream_handle());

  if (!stream) {
    printf("Invailed ptr\n");
    return -EIO;
  }

  void *pulse_buf;
  size_t bytes_written;
  size_t bytes_total_written = 0;

  if (current_stream->get_stream_state() == PA_STREAM_READY) {
    for (;;) {
      bytes_written = length;
      if (pa_stream_begin_write(pulse_stream, &pulse_buf, &bytes_written) < 0) {
        printf("%s: failed to pa_stream_begin_write, length %d\n", __func__,
               length);
        return -EIO;
      }
      if (bytes_written > 0) {
        memcpy(pulse_buf, buf, bytes_written);
        pa_stream_write(pulse_stream, pulse_buf, bytes_written, nullptr, 0,
                        PA_SEEK_RELATIVE);
      }
      if (bytes_written >= length)
        break;
      buf += bytes_written;
      length -= bytes_written;
      bytes_total_written += bytes_written;
    }
  } else {
    printf("stream not start\n");
  }

  return bytes_total_written;
}

} // namespace audio_common_lib
} // namespace qrb