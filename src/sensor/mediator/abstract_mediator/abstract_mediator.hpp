#pragma once

#include "utility/utility.h"
#include "sample/include.h"

namespace SensoriAE::Dev_stuff
{
    /*---forward declaration---*/ class Abstract_Node;

    //-------------------------------------------------------------------
    class Abstract_Mediator_For_Node
    {
    protected:
        std::vector<Abstract_Node *> _colleagues_list;

        virtual void on_colleague_added(Abstract_Node &) {}
        virtual void on_colleague_removed(Abstract_Node &) {}

    public:
        void add_colleague(Abstract_Node &coll);
        void remove_colleague(Abstract_Node &coll);

        uint32_t how_many_colleagues() { return _colleagues_list.size(); }

        virtual void update(const Abstract_Node &) = 0;
        virtual bool is_ready() const = 0;
    };
}
