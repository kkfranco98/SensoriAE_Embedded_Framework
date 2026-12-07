#pragma once

#include "measurement_unit.h"

namespace SensoriAE::Utility
{
    inline const char *measurement_unit_to_string(Measurement_Unit mu)
    {
        switch (mu)
        {
        case Measurement_Unit::error_INVALID:
            return "INVALID";

        case Measurement_Unit::none_DIMENSIONLESS:
            return "dimensionless";

        // Units of time
        case Measurement_Unit::time_HOURS:
            return "h";
        case Measurement_Unit::time_MINUTES:
            return "min";
        case Measurement_Unit::time_SECONDS:
            return "s";
        case Measurement_Unit::time_MILLI_SECONDS:
            return "ms";
        case Measurement_Unit::time_MICRO_SECONDS:
            return "us";

        // Units of distance
        case Measurement_Unit::distance_METERS:
            return "m";
        case Measurement_Unit::distance_KILOMETERS:
            return "km";
        case Measurement_Unit::distance_FEET:
            return "ft";
        case Measurement_Unit::distance_MILES:
            return "mi";

        // Units of speed
        case Measurement_Unit::speed_METERS_PER_SECOND:
            return "m/s";
        case Measurement_Unit::speed_KILOMETERS_PER_HOUR:
            return "km/h";
        case Measurement_Unit::speed_KILOMETERS_PER_MINUTE:
            return "km/min";
        case Measurement_Unit::speed_MILES_PER_HOUR:
            return "mph";
        case Measurement_Unit::speed_MILES_PER_SECOND:
            return "mi/s";
        case Measurement_Unit::speed_FEET_PER_SECOND:
            return "ft/s";
        case Measurement_Unit::speed_FEET_PER_MINUTE:
            return "ft/min";
        case Measurement_Unit::speed_KNOTS:
            return "kn";

        // Units of pressure
        case Measurement_Unit::pressure_PASCAL:
            return "Pa";
        case Measurement_Unit::pressure_HECTOPASCAL:
            return "hPa";
        case Measurement_Unit::pressure_MILLIBAR:
            return "mbar";
        case Measurement_Unit::pressure_BAR:
            return "bar";
        case Measurement_Unit::pressure_ATMOSPHERE:
            return "atm";

        // Units of temperature
        case Measurement_Unit::temperature_CELSIUS:
            return "°C";
        case Measurement_Unit::temperature_KELVIN:
            return "°K";
        case Measurement_Unit::temperature_FAHRENHEIT:
            return "°F";

        // Humidity
        case Measurement_Unit::humidity_PERCENTAGE:
            return "%RH";

        // Percentage and concentration
        case Measurement_Unit::percentage:
            return "%";
        case Measurement_Unit::ppm:
            return "ppm";
        case Measurement_Unit::ppb:
            return "ppb";

        // Units of current
        case Measurement_Unit::current_AMPERE:
            return "A";
        case Measurement_Unit::current_MILLI_AMPERE:
            return "mA";
        case Measurement_Unit::current_MICRO_AMPERE:
            return "uA";
        case Measurement_Unit::current_NANO_AMPERE:
            return "nA";

        // Units of voltage
        case Measurement_Unit::voltage_VOLT:
            return "V";
        case Measurement_Unit::voltage_MILLI_VOLT:
            return "mV";
        case Measurement_Unit::voltage_MICRO_VOLT:
            return "uV";
        case Measurement_Unit::voltage_NANO_VOLT:
            return "nV";

        // Units of power
        case Measurement_Unit::power_KILOWATT:
            return "kW";
        case Measurement_Unit::power_WATT:
            return "W";
        case Measurement_Unit::power_MILLI_WATT:
            return "mW";
        case Measurement_Unit::power_MICRO_WATT:
            return "uW";
        case Measurement_Unit::power_NANO_WATT:
            return "nW";

        // Units of angle
        case Measurement_Unit::angle_DEGREE:
            return "deg";
        case Measurement_Unit::angle_RADIAN:
            return "rad";

        // Units of angular speed
        case Measurement_Unit::angular_speed_DEGREE_PER_SECOND:
            return "deg/s";
        case Measurement_Unit::angular_speed_DEGREE_PER_MINUTE:
            return "deg/min";
        case Measurement_Unit::angular_speed_RADIAN_PER_SECOND:
            return "rad/s";

        // Units of acceleration
        case Measurement_Unit::acceleration_G:
            return "g";
        case Measurement_Unit::acceleration_METERS_PER_SECOND_SQUARED:
            return "m/s^2";
        case Measurement_Unit::acceleration_CENTIMETERS_PER_SECOND_SQUARED:
            return "cm/s^2";
        case Measurement_Unit::acceleration_MILLIMETERS_PER_SECOND_SQUARED:
            return "mm/s^2";

        // Units of jerk (derivative of acceleration)
        case Measurement_Unit::jerk_METERS_PER_SECOND_CUBED:
            return "m/s^3";
        case Measurement_Unit::jerk_CENTIMETERS_PER_SECOND_CUBED:
            return "cm/s^3";
        case Measurement_Unit::jerk_MILLIMETERS_PER_SECOND_CUBED:
            return "mm/s^3";

        // Units of magnetic field
        case Measurement_Unit::magnetic_field_MICRO_TESLA:
            return "μT";
        case Measurement_Unit::magnetic_field_MILLI_TESLA:
            return "mT";
        case Measurement_Unit::magnetic_field_TESLA:
            return "T";
        case Measurement_Unit::magnetic_field_GAUSS:
            return "Gauss";

        // Units of GPS coordinates
        case Measurement_Unit::gps_DEGREES:
            return "°gps";

        default:
            return "UNKNOWN => (UPDATE measurement_unit_to_string.h)";
        }
    }

}