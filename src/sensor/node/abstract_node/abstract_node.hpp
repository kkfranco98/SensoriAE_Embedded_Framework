#pragma once

#include "sensor/observer/abstract_observer/abstract_observer.h"
#include "sensor/mediator/abstract_mediator/abstract_mediator.hpp"

#include "sensor/node/node_op_result.h"

namespace SensoriAE::Dev_stuff
{
    class Abstract_Node : public Abstract_Observer
    {
    protected:
        Abstract_Mediator_For_Node *_mediator;

        uint64_t _t_oldest, _t_newest;

    public:
        Abstract_Node() : _mediator(nullptr), _t_oldest(0), _t_newest(0) {};

        virtual ~Abstract_Node()
        {
            if (_mediator)
                _mediator->remove_colleague(*this);
        }

        NODE_OP_RESULT sample_is_available_at(const int64_t &epoch_in_micros, const int64_t &offset) const;

        virtual const Dev_stuff::Abstract_Sample &retrieve_processed_sample_at(NODE_OP_RESULT &node_op_result,
                                                                              const int64_t &,
                                                                              const int64_t &) const = 0;

        uint64_t get_oldest_sample_time() const { return _t_oldest; }

        bool clear_all_updates() override { return true; } // TODO da cambiare

        //* colleague stuff
        void send_message() const
        {
            if (_mediator)
            {
                SensoriAE_DBG("💫 Abstract_Node::send_message -> sending to mediator");
                _mediator->update(*this);
            }
            else
                SensoriAE_WARN("🫠  Abstract_Node::send_message -> no mediator");
        }

    private:
        void set_mediator(Abstract_Mediator_For_Node &mediator);
        void clear_mediator(); // svuota il puntatore senza chiamare altro
        bool has_mediator(const Abstract_Mediator_For_Node *mediator) const;

        // virtual void receive_message(Sensor_Observer *) {};

        friend class Abstract_Mediator_For_Node;
    };
};
