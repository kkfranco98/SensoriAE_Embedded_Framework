#pragma once

namespace SensoriAE::Dev_stuff
{
    enum class NODE_OP_RESULT
    {
        ERROR_INVALID_REQUEST = -2,
        ERROR_TARGET_TIME_IS_NEGATIVE = -1,
        OK = 1,
        SAMPLE_TOO_OLD,
        SAMPLE_NOT_YET_AVAILABLE
    };
}