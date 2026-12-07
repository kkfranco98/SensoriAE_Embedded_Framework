#pragma once

namespace SensoriAE
{
    enum class Measurement_Unit
    {
        error_INVALID = -1,

        none_DIMENSIONLESS = 0,

        //* Units of time
        time_HOURS,
        time_MINUTES,
        time_SECONDS,
        time_MILLI_SECONDS,
        time_MICRO_SECONDS,

        //* Units of distance
        distance_METERS,
        distance_KILOMETERS,
        distance_FEET,
        distance_MILES,

        //* Units of speed
        speed_METERS_PER_SECOND,
        speed_KILOMETERS_PER_HOUR,
        speed_KILOMETERS_PER_MINUTE,
        speed_KILOMETERS_PER_SECOND,
        speed_MILES_PER_HOUR,
        speed_MILES_PER_SECOND,
        speed_FEET_PER_SECOND,
        speed_FEET_PER_MINUTE,
        speed_KNOTS,

        //* Units of pressure
        pressure_PASCAL,
        pressure_HECTOPASCAL,
        pressure_MILLIBAR,
        pressure_BAR,
        pressure_ATMOSPHERE,

        //* Units of temperature
        temperature_CELSIUS,
        temperature_KELVIN,
        temperature_FAHRENHEIT,

        //* humidity
        humidity_PERCENTAGE,

        //* percentage
        percentage, // Percentage (0-100%), dimensionless
        ppm,        // Parts per million, dimensionless
        ppb,        // Parts per billion, dimensionless

        //* Units of current
        current_AMPERE,
        current_MILLI_AMPERE,
        current_MICRO_AMPERE,
        current_NANO_AMPERE,

        //* Units of voltage
        voltage_VOLT,
        voltage_MILLI_VOLT,
        voltage_MICRO_VOLT,
        voltage_NANO_VOLT,

        //* Units of power
        power_KILOWATT,
        power_WATT,
        power_MILLI_WATT,
        power_MICRO_WATT,
        power_NANO_WATT,

        //* Units of angle
        angle_DEGREE,
        angle_RADIAN,

        //* Units of angular speed
        angular_speed_DEGREE_PER_SECOND,
        angular_speed_DEGREE_PER_MINUTE,
        angular_speed_RADIAN_PER_SECOND,

        //* Units of acceleration
        acceleration_G,
        acceleration_METERS_PER_SECOND_SQUARED,
        acceleration_CENTIMETERS_PER_SECOND_SQUARED,
        acceleration_MILLIMETERS_PER_SECOND_SQUARED,

        //* Units of jerk (derivative of acceleration)
        jerk_METERS_PER_SECOND_CUBED,
        jerk_CENTIMETERS_PER_SECOND_CUBED,
        jerk_MILLIMETERS_PER_SECOND_CUBED,

        //* Units of magnetic field
        magnetic_field_TESLA,
        magnetic_field_MILLI_TESLA,
        magnetic_field_MICRO_TESLA,
        magnetic_field_GAUSS, // 1 Gauss = 100 µT

        //* Units of GPS coordinates
        gps_DEGREES,

    };
}