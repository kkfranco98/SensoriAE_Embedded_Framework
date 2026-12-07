#pragma once

// Storage is currently enabled only on ESP32.
// Support for other platforms, including Arduino Nano 33 BLE, is in development.
#if defined(ESP32)

//? include backend
#include "backend/FS_backend_arduino/FS_backend_arduino.hpp"
#include "backend/FS_backend_sd_managed/FS_backend_sd_managed.hpp"

//? include layout
// // #include "layout/minute_dir_layout/minute_dir_layout.hpp"
#include "layout/bucket_dir_layout/bucket_dir_layout.hpp"

//? include sample_packet_saver
#include "sample_packet_saver/sample_packet_saver.hpp"

#include "writer/append_file_sample_logger/append_file_sample_logger.hpp"
#include "writer/queue/bucket_dir_sample_queue/bucket_dir_sample_queue.hpp"
// TODO altri

#endif