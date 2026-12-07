#include "abstract_subject.h"
#include "sensor/observer/abstract_observer/abstract_observer.h"

namespace SensoriAE::Dev_stuff
{

    void Abstract_Subject::attach(Abstract_Observer &ob)
    {
        auto it = std::find(_colleague_observer_list.begin(), _colleague_observer_list.end(), &ob);

        if (it != _colleague_observer_list.end())
        {
            SensoriAE_ERR("Observer già presente in questo subject!");
            return;
        }

        if (ob.is_already_attached())
        {
            SensoriAE_ERR("Observer already attached to another object!");
            return;
        }

        _colleague_observer_list.push_back(&ob);
        ob._is_attached = true;
    }

    bool Abstract_Subject::notify(const Abstract_Sample &temp_sample)
    {
        // Track whether any observer reports the sample as handled.
        bool discard_or_updated = false;

        if (this->_colleague_observer_list.empty())
        {
            // SensoriAE_DBG("nessun observer attaccato");
            return true;
        }

        for (auto *ob : _colleague_observer_list)
        {
            if (ob->update(temp_sample))
                discard_or_updated = true;
        }

        if (!discard_or_updated)
        {
            SensoriAE_WARN("📩 NOTIFY NOT HANDLED! Check your attached observers! - if you are not using some sensor you can disable notify individually");
        }

        return discard_or_updated;
    }
}
