#pragma once
#include "measurement_unit.h"

namespace SensoriAE::Dev_stuff
{
    template <Measurement_Unit MU>
    struct derivative_of
    {
        static constexpr Measurement_Unit measurement_unit = Measurement_Unit::error_INVALID;
    };

    //! distance -> speed
    template <> struct derivative_of<Measurement_Unit::distance_METERS>     { static constexpr Measurement_Unit measurement_unit = Measurement_Unit::speed_METERS_PER_SECOND; };
    template <> struct derivative_of<Measurement_Unit::distance_KILOMETERS> { static constexpr Measurement_Unit measurement_unit = Measurement_Unit::speed_KILOMETERS_PER_SECOND; };
    template <> struct derivative_of<Measurement_Unit::distance_FEET>       { static constexpr Measurement_Unit measurement_unit = Measurement_Unit::speed_FEET_PER_SECOND; };
    template <> struct derivative_of<Measurement_Unit::distance_MILES>      { static constexpr Measurement_Unit measurement_unit = Measurement_Unit::speed_MILES_PER_SECOND; };

    //! acceleration -> jerk
    template <> struct derivative_of<Measurement_Unit::acceleration_METERS_PER_SECOND_SQUARED>      { static constexpr Measurement_Unit measurement_unit = Measurement_Unit::jerk_METERS_PER_SECOND_CUBED; };
    template <> struct derivative_of<Measurement_Unit::acceleration_CENTIMETERS_PER_SECOND_SQUARED> { static constexpr Measurement_Unit measurement_unit = Measurement_Unit::jerk_CENTIMETERS_PER_SECOND_CUBED; };
    template <> struct derivative_of<Measurement_Unit::acceleration_MILLIMETERS_PER_SECOND_SQUARED> { static constexpr Measurement_Unit measurement_unit = Measurement_Unit::jerk_MILLIMETERS_PER_SECOND_CUBED; };
}

#define SensoriAE_DERIVATIVE_OF(x) \
    SensoriAE::Dev_stuff::derivative_of<(x)>::measurement_unit
