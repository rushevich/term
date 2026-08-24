#include "types.hpp"

/* Virtual Terminal State Machine */
// Designed to be initialized once and used throughout the lifetime of the program
namespace rushevich::parsing {
    class VTSM {
    private:
        [[maybe_unused]] State m_state { ground };
    };
} // namespace rushevich::parsing
