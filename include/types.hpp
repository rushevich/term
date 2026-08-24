#pragma once
#include <array>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <variant>
namespace rushevich::parsing {
    enum State : size_t {
        ground,           // ground
        csi_param,        // csi param
        csi_ignore,       // csi ignore
        csi_entry,        // csi entry
        csi_intermediate, // csi intermediate
        esc,              // escape
        esc_intermediate, // escape intermediate
        osc_string,       // osc string
        dcs_entry,        // dcs entry
        dcs_param,        // dcs param
        dcs_ignore,       // dcs ignore
        dcs_intermediate, // dcs intermediate
        dcs_passthrough,  // dcs passthrough
        sos_pm_apc_string,
        num_states
    };

    // This namespace contains strong-typed Actions that are a payload dispatched to the handling
    // code. The strong typing ensures that Actions do not clash and are truly distinct
    // This also contains only actions that are meant to be treated by the caller. Parser
    // bookkeeping actions are omitted and handled internally
    // omitted actions:
    // - clear
    // - collect
    // - param
    //
    enum TransitionAction {
        none,
        ignore,
        print,
        execute,
        param,
        collect,
        csi_dispatch,
        esc_dispatch,
    };
    namespace Actions {

        static constexpr int MAX_PARAMS { 16 };
        static constexpr int MAX_INTERMEDIATES { 4 };
        // codepoint to be printed
        struct Print {
            char32_t c;
        };

        // Control to be executed
        struct Execute {
            uint8_t c;
        };

        struct EscDispatch {
            std::array<uint8_t, MAX_INTERMEDIATES> intermediates;
            uint8_t final_c;
        };

        struct CsiDispatch {
            std::array<uint8_t, MAX_INTERMEDIATES> intermediates;
            std::array<uint16_t, MAX_PARAMS> params;
            // 0 -> ;  1 -> :
            std::bitset<MAX_PARAMS> separators;
            uint8_t final_c;
        };
    } // namespace Actions

    // Encapsulates the response to a particular input
    // These are the values that the LUT holds
    struct Response {
        State state {}; // Next state
        TransitionAction action {};
    };

    using Action = std::variant<Actions::Print, Actions::Execute, Actions::EscDispatch,
                                Actions::CsiDispatch>;

} // namespace rushevich::parsing
