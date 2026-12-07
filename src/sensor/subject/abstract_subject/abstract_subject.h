#pragma once

#include "sample/include.h"

namespace SensoriAE
{
    class Connection_Manager; //? forward declaration
}



namespace SensoriAE::Dev_stuff
{
    class Abstract_Observer; //? forward declaration

    class Abstract_Subject
    {
    protected:
        std::vector<Abstract_Observer *> _colleague_observer_list;

    protected:
        Abstract_Subject() = default;
        ~Abstract_Subject() = default;

        Abstract_Subject(const Abstract_Subject &) = delete;
        Abstract_Subject &operator=(const Abstract_Subject &) = delete;

        Abstract_Subject(Abstract_Subject &&) = delete;
        Abstract_Subject &operator=(Abstract_Subject &&) = delete;

    private:
        void attach(Abstract_Observer &);

    protected:
        bool notify(const Abstract_Sample &);

    public:
        friend class SensoriAE::Connection_Manager;
    };
}