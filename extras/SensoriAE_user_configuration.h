#pragma once

// Copy this file to include/SensoriAE_user_configuration.h in your PlatformIO project.
// Uncomment only the options your project needs. If you don't use any optional
// devices or settings, leave the file as it is.

// Custom timers: declare your functions here before enabling the overrides.
// #define USER_DEFINED_GET_MICROS
// #define USER_DEFINED_GET_MICROS_FUNCTION() project_micros()
// #define USER_DEFINED_GET_MILLIS
// #define USER_DEFINED_GET_MILLIS_FUNCTION() project_millis()

// I2C devices: enable only what you use and add the matching driver to lib_deps.
// #define BME280_I2C_ADAFRUIT_LIBRARY_MOUNTED
// #define BMP280_I2C_ADAFRUIT_LIBRARY_MOUNTED
// #define INA228_I2C_ADAFRUIT_LIBRARY_MOUNTED
// #define INA237_I2C_ADAFRUIT_LIBRARY_MOUNTED
// #define DFROBOT_MULTI_GAS_SENSOR_LIBRARY_MOUNTED
// #define MPU6050_I2C_TOCKN_LIBRARY_MOUNTED
// #define LSM9DS1_I2C_ARDUINO_LIBRARY_MOUNTED
// #define LSM6DSOX_I2C_ARDUINO_LIBRARY_MOUNTED

// GPS: add TinyGPSPlus and enable the common flag and any module flag you need.
// #define TINY_GPS_PLUS_LIBRARY_MOUNTED
// #define QUECTEL_L76L_M33_TINY_GPS_PLUS_LIBRARY_MOUNTED
// #define QUECTEL_LC76G_TINY_GPS_PLUS_LIBRARY_MOUNTED

// Diagnostics
// #define NO_DEBUG_MESSAGES
// #define NO_WARNING_MESSAGES
// #define SENSORIAE_GPS_DEBUG 1
