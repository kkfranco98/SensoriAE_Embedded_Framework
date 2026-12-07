#include "abstract_mediator.hpp"
#include "sensor/node/abstract_node/abstract_node.hpp"

namespace SensoriAE::Dev_stuff
{

    void Abstract_Mediator_For_Node::add_colleague(Abstract_Node &coll)
    {
        if (std::find(_colleagues_list.begin(), _colleagues_list.end(), &coll) == _colleagues_list.end())
        {
            // chiedi al nodo di staccarsi dal suo vecchio mediator (se esiste) e impostare il nuovo
            coll.set_mediator(*this);

            // ora registralo nella nostra lista
            _colleagues_list.push_back(&coll);

            // hook per le classi figle
            on_colleague_added(coll);
        }
        else
        {
            SensoriAE_WARN("Colleague already added");
        }
    }

    void Abstract_Mediator_For_Node::remove_colleague(Abstract_Node &coll)
    {
        auto it = std::find(_colleagues_list.begin(), _colleagues_list.end(), &coll);

        if (it != _colleagues_list.end())
        {
            on_colleague_removed(coll);
            _colleagues_list.erase(it);
        }

        // Se il nodo punta ancora a questo mediator, puliamo il suo puntatore.
        // (utile se remove_colleague viene chiamato dall'esterno)
        if (coll.has_mediator(this))
            coll.clear_mediator();
    }

}