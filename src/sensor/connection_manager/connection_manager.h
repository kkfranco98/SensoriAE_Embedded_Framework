#pragma once

#include "sensor/subject/include.h"
#include "sensor/observer/include.h"
#include "sensor/block/include.h"

namespace SensoriAE
{
    class Connection_Manager // TODO aggiungere un recap delle connessioni per l'editor grafico (vedere poi se è la scelta migliore)
    {
    public:
        static Connection_Manager &instance()
        {
            static Connection_Manager inst;
            return inst;
        }

        template <class SUBJECT, class OBSERVER>
        void connect(SUBJECT &subject, OBSERVER &observer)
        {
            static_assert(SUBJECT::output_type_id() == OBSERVER::input_type_id(),
                          "Cannot connect: subject output type != observer input type");

            subject.attach(observer);
        }

    private:
        Connection_Manager() = default;
        Connection_Manager(const Connection_Manager &) = delete;
        void operator=(const Connection_Manager &) = delete;
    };

}

#define SensoriAE_CONNECT SensoriAE::Connection_Manager::instance().connect
