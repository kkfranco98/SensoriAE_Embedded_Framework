#pragma once

#include "../abstract_mediator/abstract_mediator.hpp"
#include "sensor/node/include.h"

#include "sensor/node/node_op_result.h"
#include "utility/DBG.h"

namespace SensoriAE::Mediator
{
    class Samples_Retriever_Mediator : public Dev_stuff::Abstract_Mediator_For_Node
    {
    private:
        struct Pending_Collection
        {
            int64_t target_epoch_in_micros;
            int64_t offset;
            Samples::Sample_Packet packet;
            std::vector<Dev_stuff::Abstract_Node *> pending_nodes;
            bool failed;

            Pending_Collection(const int64_t &epoch, const int64_t &off)
                : target_epoch_in_micros(epoch), offset(off), packet(epoch), failed(false) {}

            bool is_ready() const { return pending_nodes.empty() && !failed; }
        };

        Pending_Collection *_current_request;
        Pending_Collection _request_storage;

        bool _reset_request_on_got_packet = false;

    public:
        Samples_Retriever_Mediator()
            : _current_request(NULL), _request_storage(0, 0) {}

        // Returning true means collection can start, not that all samples are ready.
        bool can_collect_samples_at(const int64_t &epoch_in_micros, const int64_t &offset)
        {
            bool can_collect_all_samples = true;
            Dev_stuff::NODE_OP_RESULT op_result;

            if (!this->how_many_colleagues())
            {
                SensoriAE_WARN("Samples_Retriever_Mediator::collect_and_wait_all_samples_at -> no colleagues");
                can_collect_all_samples = false;
            }
            else
            {
                for (auto &coll : _colleagues_list)
                {
                    op_result = coll->sample_is_available_at(epoch_in_micros, offset);
                    SensoriAE_DBG("Samples_Retriever_Mediator::collect_and_wait_all_samples_at -> op_result: " + String((int)op_result));

                    if (op_result != Dev_stuff::NODE_OP_RESULT::OK and op_result != Dev_stuff::NODE_OP_RESULT::SAMPLE_NOT_YET_AVAILABLE)
                        can_collect_all_samples = false;
                }
            }

            return can_collect_all_samples; //* restituisce false se il tempo che richiedo è minore del sample più vecchio e quindi non sarà possibile soddisfarlo, basta che almeno 1 non è soddisfatto per restituire false
        }

        void start_collection(const int64_t &epoch, const int64_t &offset) //* fa partire una richiesta
        // TODO magari aggiungere un timeout? forse non ha molto senso perché può essere gestito esternamente
        {
            _request_storage = Pending_Collection(epoch, offset); //* crea la nuova richiesta

            for (auto *node : _colleagues_list) //* analizza tutti i nodi, se i nodi hanno già il sample pronto allora lo aggiunge direttamente al buffer di uscita, altrimenti lo mette nella lista di pending
            {
                Dev_stuff::NODE_OP_RESULT op;
                const Dev_stuff::Abstract_Sample &sample =
                    node->retrieve_processed_sample_at(op, epoch, offset);

                if (op == Dev_stuff::NODE_OP_RESULT::OK)
                {
                    _request_storage.packet.add_sample(sample);
                }
                else if (op == Dev_stuff::NODE_OP_RESULT::SAMPLE_NOT_YET_AVAILABLE)
                {
                    _request_storage.pending_nodes.push_back(node);
                }
                else if (op == Dev_stuff::NODE_OP_RESULT::SAMPLE_TOO_OLD)
                {
                    _request_storage.failed = true;
                }
            }

            _current_request = &_request_storage;
        }

        void update(const Dev_stuff::Abstract_Node &incoming_node) override
        {
            if (!_current_request) // se non ci sono richieste attive ritorna e non fa nulla
                return;

            for (size_t i = 0; i < _current_request->pending_nodes.size(); ++i) // controlla tutti i pending node di current request
            {
                if (_current_request->pending_nodes[i] == &incoming_node) // intercetta incoming node e se è nella lista di quelli pending allora prosegue
                {
                    Dev_stuff::NODE_OP_RESULT op;
                    const Dev_stuff::Abstract_Sample &sample =
                        incoming_node.retrieve_processed_sample_at(op,
                                                                  _current_request->target_epoch_in_micros,
                                                                  _current_request->offset);

                    if (op == Dev_stuff::NODE_OP_RESULT::OK)
                    {
                        _current_request->packet.add_sample(sample);
                        _current_request->pending_nodes.erase(_current_request->pending_nodes.begin() + i);
                    }
                    else if (op == Dev_stuff::NODE_OP_RESULT::SAMPLE_TOO_OLD)
                    {
                        _current_request->failed = true;
                    }
                    break;
                }
            }
        }

        bool is_ready() const override { return _current_request && _current_request->is_ready(); }

        Samples::Sample_Packet &get_packet()
        {
            if (_reset_request_on_got_packet)
                reset_request();

            return _request_storage.packet;
        }

        void reset_request() { _current_request = NULL; }

        bool has_failed() const { return _current_request && _current_request->failed; }

        void reset_request_on_got_packet(const bool &r) { this->_reset_request_on_got_packet = r; }
    };
}
