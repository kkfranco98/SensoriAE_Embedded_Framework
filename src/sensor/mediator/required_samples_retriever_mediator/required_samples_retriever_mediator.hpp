#pragma once

#include "../abstract_mediator/abstract_mediator.hpp"
#include "sensor/node/include.h"

#include "sensor/node/node_op_result.h"
#include "utility/DBG.h"

namespace SensoriAE::Mediator
{
    class Required_Samples_Retriever_Mediator : public Dev_stuff::Abstract_Mediator_For_Node
    {
    public:
        enum class COLLECTION_STATE
        {
            IDLE,
            WAITING_REQUIRED,
            GRACE_WINDOW,
            READY_PARTIAL,
            READY_COMPLETE,
            FAILED_REQUIRED
        };

    private:
        struct Pending_Collection
        {
            int64_t target_epoch_in_micros;
            int64_t offset;
            Samples::Sample_Packet packet;

            std::vector<Dev_stuff::Abstract_Node *> pending_required_nodes;
            std::vector<Dev_stuff::Abstract_Node *> pending_optional_nodes;

            bool required_failed;
            bool optional_failed;

            Pending_Collection(const int64_t &epoch, const int64_t &off)
                : target_epoch_in_micros(epoch),
                  offset(off),
                  packet(epoch),
                  required_failed(false),
                  optional_failed(false) {}
        };

    private:
        Pending_Collection *_current_request;
        Pending_Collection _request_storage;

        std::vector<Dev_stuff::Abstract_Node *> _required_colleagues;

        bool _reset_request_on_got_packet = false;

        uint32_t _required_ready_grace_ms = 0;
        bool _required_ready_latched = false;
        uint32_t _required_ready_since_ms = 0;

    private:
        bool contains_node(const std::vector<Dev_stuff::Abstract_Node *> &vec,
                           const Dev_stuff::Abstract_Node &node) const
        {
            return std::find(vec.begin(), vec.end(), &node) != vec.end();
        }

        bool remove_node_from_vector(std::vector<Dev_stuff::Abstract_Node *> &vec,
                                     const Dev_stuff::Abstract_Node &node)
        {
            auto it = std::find(vec.begin(), vec.end(), &node);
            if (it != vec.end())
            {
                vec.erase(it);
                return true;
            }
            return false;
        }

        bool is_required_node(const Dev_stuff::Abstract_Node &node) const
        {
            return contains_node(_required_colleagues, node);
        }

        void reset_grace_window_state()
        {
            _required_ready_latched = false;
            _required_ready_since_ms = 0;
        }

        bool has_required_samples_now() const
        {
            return _current_request &&
                   !_current_request->required_failed &&
                   _current_request->pending_required_nodes.empty();
        }

        bool has_all_samples_now() const
        {
            return _current_request &&
                   !_current_request->required_failed &&
                   _current_request->pending_required_nodes.empty() &&
                   _current_request->pending_optional_nodes.empty();
        }

        void latch_required_ready_if_needed()
        {
            if (!_current_request)
                return;

            if (_current_request->required_failed)
                return;

            if (!_required_ready_latched && has_required_samples_now())
            {
                _required_ready_latched = true;
                _required_ready_since_ms = millis();
            }
        }

    protected:
        void on_colleague_removed(Dev_stuff::Abstract_Node &node) override
        {
            remove_node_from_vector(_required_colleagues, node);

            if (_current_request)
            {
                remove_node_from_vector(_current_request->pending_required_nodes, node);
                remove_node_from_vector(_current_request->pending_optional_nodes, node);
            }
        }

    public:
        Required_Samples_Retriever_Mediator()
            : _current_request(NULL), _request_storage(0, 0) {}

        void add_required_colleague(Dev_stuff::Abstract_Node &coll)
        {
            this->add_colleague(coll);

            if (!contains_node(_required_colleagues, coll))
                _required_colleagues.push_back(&coll);
        }

        void set_required_ready_grace_ms(uint32_t grace_ms)
        {
            _required_ready_grace_ms = grace_ms;
        }

        uint32_t get_required_ready_grace_ms() const
        {
            return _required_ready_grace_ms;
        }

        bool can_collect_required_samples_at(const int64_t &epoch_in_micros, const int64_t &offset)
        {
            if (_required_colleagues.empty())
            {
                SensoriAE_WARN("Required_Samples_Retriever_Mediator::can_collect_required_samples_at -> no required colleagues");
                return false;
            }

            for (auto *node : _required_colleagues)
            {
                Dev_stuff::NODE_OP_RESULT op_result = node->sample_is_available_at(epoch_in_micros, offset);

                SensoriAE_DBG("Required_Samples_Retriever_Mediator::can_collect_required_samples_at -> op_result: " + String((int)op_result));

                if (op_result != Dev_stuff::NODE_OP_RESULT::OK &&
                    op_result != Dev_stuff::NODE_OP_RESULT::SAMPLE_NOT_YET_AVAILABLE)
                {
                    return false;
                }
            }

            return true;
        }

        bool can_collect_all_samples_at(const int64_t &epoch_in_micros, const int64_t &offset)
        {
            if (!this->how_many_colleagues())
            {
                SensoriAE_WARN("Required_Samples_Retriever_Mediator::can_collect_all_samples_at -> no colleagues");
                return false;
            }

            for (auto *node : _colleagues_list)
            {
                Dev_stuff::NODE_OP_RESULT op_result = node->sample_is_available_at(epoch_in_micros, offset);

                SensoriAE_DBG("Required_Samples_Retriever_Mediator::can_collect_all_samples_at -> op_result: " + String((int)op_result));

                if (op_result != Dev_stuff::NODE_OP_RESULT::OK &&
                    op_result != Dev_stuff::NODE_OP_RESULT::SAMPLE_NOT_YET_AVAILABLE)
                {
                    return false;
                }
            }

            return true;
        }

        void start_collection(const int64_t &epoch, const int64_t &offset)
        {
            _request_storage = Pending_Collection(epoch, offset);
            _current_request = &_request_storage;

            reset_grace_window_state();

            for (auto *node : _colleagues_list)
            {
                const bool required = is_required_node(*node);

                Dev_stuff::NODE_OP_RESULT op;
                const Dev_stuff::Abstract_Sample &sample =
                    node->retrieve_processed_sample_at(op, epoch, offset);

                if (op == Dev_stuff::NODE_OP_RESULT::OK)
                {
                    _request_storage.packet.add_sample(sample);
                }
                else if (op == Dev_stuff::NODE_OP_RESULT::SAMPLE_NOT_YET_AVAILABLE)
                {
                    if (required)
                        _request_storage.pending_required_nodes.push_back(node);
                    else
                        _request_storage.pending_optional_nodes.push_back(node);
                }
                else if (op == Dev_stuff::NODE_OP_RESULT::SAMPLE_TOO_OLD)
                {
                    if (required)
                        _request_storage.required_failed = true;
                    else
                        _request_storage.optional_failed = true;
                }
            }

            latch_required_ready_if_needed();
        }

        void update(const Dev_stuff::Abstract_Node &incoming_node) override
        {
            if (!_current_request)
                return;

            const bool required = is_required_node(incoming_node);

            if (required)
            {
                if (!contains_node(_current_request->pending_required_nodes, incoming_node))
                    return;
            }
            else
            {
                if (!contains_node(_current_request->pending_optional_nodes, incoming_node))
                    return;
            }

            Dev_stuff::NODE_OP_RESULT op;
            const Dev_stuff::Abstract_Sample &sample =
                incoming_node.retrieve_processed_sample_at(op,
                                                           _current_request->target_epoch_in_micros,
                                                           _current_request->offset);

            if (op == Dev_stuff::NODE_OP_RESULT::OK)
            {
                _current_request->packet.add_sample(sample);

                if (required)
                    remove_node_from_vector(_current_request->pending_required_nodes, incoming_node);
                else
                    remove_node_from_vector(_current_request->pending_optional_nodes, incoming_node);
            }
            else if (op == Dev_stuff::NODE_OP_RESULT::SAMPLE_TOO_OLD)
            {
                if (required)
                {
                    _current_request->required_failed = true;
                    remove_node_from_vector(_current_request->pending_required_nodes, incoming_node);
                }
                else
                {
                    _current_request->optional_failed = true;
                    remove_node_from_vector(_current_request->pending_optional_nodes, incoming_node);
                }
            }

            latch_required_ready_if_needed();
        }

        COLLECTION_STATE get_state() const
        {
            if (!_current_request)
                return COLLECTION_STATE::IDLE;

            if (_current_request->required_failed)
                return COLLECTION_STATE::FAILED_REQUIRED;

            if (has_all_samples_now())
                return COLLECTION_STATE::READY_COMPLETE;

            if (!has_required_samples_now())
                return COLLECTION_STATE::WAITING_REQUIRED;

            if (!_required_ready_latched)
                return COLLECTION_STATE::WAITING_REQUIRED;

            if ((uint32_t)(millis() - _required_ready_since_ms) < _required_ready_grace_ms)
                return COLLECTION_STATE::GRACE_WINDOW;

            return COLLECTION_STATE::READY_PARTIAL;
        }

        bool is_ready() const override
        {
            COLLECTION_STATE state = get_state();

            return state == COLLECTION_STATE::READY_PARTIAL ||
                   state == COLLECTION_STATE::READY_COMPLETE;
        }

        bool has_required_samples() const
        {
            return has_required_samples_now();
        }

        bool has_all_samples() const
        {
            return get_state() == COLLECTION_STATE::READY_COMPLETE;
        }

        bool has_only_required_samples() const
        {
            return get_state() == COLLECTION_STATE::READY_PARTIAL;
        }

        bool has_failed() const
        {
            return _current_request && _current_request->required_failed;
        }

        bool optional_collection_failed() const
        {
            return _current_request && _current_request->optional_failed;
        }

        Samples::Sample_Packet &get_packet()
        {
            if (_reset_request_on_got_packet)
                reset_request();

            return _request_storage.packet;
        }

        void reset_request()
        {
            _current_request = NULL;
            reset_grace_window_state();
        }

        void reset_request_on_got_packet(const bool &r)
        {
            _reset_request_on_got_packet = r;
        }
    };
}