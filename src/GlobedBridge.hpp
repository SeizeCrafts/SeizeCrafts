#pragma once

#include <dankmeme.globed2/soft-link/API.hpp>

namespace SeizeCrafts {

    inline bool isGlobedAvailable() {
        return globed::api::available();
    }

    inline bool isGlobedConnected() {
        if (!isGlobedAvailable()) {
            return false;
        }

        return globed::api::net::isConnected();
    }

}
