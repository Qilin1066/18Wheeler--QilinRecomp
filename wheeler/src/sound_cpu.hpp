#pragma once

#include <cstddef>

namespace wheeler::sound_cpu {

class Session {
public:
    explicit Session(std::size_t driver_size);
    ~Session();
    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;
};

}  // namespace wheeler::sound_cpu
