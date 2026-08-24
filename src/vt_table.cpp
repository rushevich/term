#include "types.hpp"

#include <array>
#include <cstdint>
#include <utility>

namespace rushevich::parsing {
    using std::array;
    using lut_type = array<array<Response, num_states>, 256>;
    consteval void single_entry(lut_type& table, State source, State dest, uint8_t c,
                                TransitionAction action) {
        table[c][source] = { dest, action };
    }

    consteval void range_entry(lut_type& table, State source, State dest, uint8_t fc, uint8_t tc,
                               TransitionAction action) {
        while (tc <= fc) {
            single_entry(table, source, dest, fc, action);
            ++tc;
        }
    }

    consteval auto build_lut() {
        lut_type lut;
        { // Anywhere transitions
            for (size_t index {}; index < num_states; ++index) {
                auto src { State { index } };

                // t: ground
                single_entry(lut, src, ground, 0x18, execute);
                single_entry(lut, src, ground, 0x1A, execute);
                range_entry(lut, src, ground, 0x80, 0x8F, execute);
                range_entry(lut, src, ground, 0x91, 0x97, execute);
                single_entry(lut, src, ground, 0x99, execute);
                single_entry(lut, src, ground, 0x9A, execute);
                single_entry(lut, src, ground, 0x9C, none);

                // t: escape
                single_entry(lut, src, esc, 0x1B, none);

                // t: osc strng
                single_entry(lut, src, osc_string, 0x9D, none);

                // t: csi_entry
                single_entry(lut, src, csi_entry, 0x9B, none);

                // t: dcs entry
                single_entry(lut, src, dcs_entry, 0x90, none);

                // t: apc string
                single_entry(lut, src, sos_pm_apc_string, 0x98, none);
                single_entry(lut, src, sos_pm_apc_string, 0x9E, none);
                single_entry(lut, src, sos_pm_apc_string, 0x9F, none);
            }
        }

        // Transitions from & to ground
        {
            // f: ground
            range_entry(lut, ground, ground, 0x00, 0x17, execute);
            single_entry(lut, ground, ground, 0x19, execute);
            range_entry(lut, ground, ground, 0x1C, 0x1F, execute);
            range_entry(lut, ground, ground, 0x20, 0x7F, execute);
        }
    }
} // namespace rushevich::parsing
