#include "abstract_node.hpp"

namespace SensoriAE::Dev_stuff
{

    NODE_OP_RESULT Abstract_Node::sample_is_available_at(const int64_t &epoch_in_micros, const int64_t &offset) const
    {
        if (epoch_in_micros < 0 || offset < 0)
        {
            SensoriAE_DBG("ZOH Node -> sample_is_available_at -> epoch_in_micros < 0 or offset < 0. epoch_in_micros and offset must be >= 0");
            return NODE_OP_RESULT::ERROR_INVALID_REQUEST;
        }

        int64_t target_time = epoch_in_micros - offset;
        if (target_time < 0)
            return NODE_OP_RESULT::ERROR_TARGET_TIME_IS_NEGATIVE;

        if ((uint64_t)target_time >= _t_oldest && (uint64_t)target_time <= _t_newest)
            return NODE_OP_RESULT::OK;

        if ((uint64_t)target_time < _t_oldest)
            return NODE_OP_RESULT::SAMPLE_TOO_OLD;

        if ((uint64_t)target_time > _t_newest)
            return NODE_OP_RESULT::SAMPLE_NOT_YET_AVAILABLE;

        // fallback
        return NODE_OP_RESULT::ERROR_INVALID_REQUEST;
    }

    void Abstract_Node::set_mediator(Abstract_Mediator_For_Node &mediator)
    {
        if (_mediator == &mediator)
            return; // già impostato sullo stesso mediator

        // se siamo già registrati ad un altro mediator, chiedi a quello vecchio di rimuoverci
        if (_mediator)
            _mediator->remove_colleague(*this);

        // ora imposta il nuovo mediator
        _mediator = &mediator;
    }

    void Abstract_Node::clear_mediator()
    {
        _mediator = nullptr;
    }

    bool Abstract_Node::has_mediator(const Abstract_Mediator_For_Node *mediator) const
    {
        return _mediator == mediator;
    }

}
