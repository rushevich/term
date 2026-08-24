# Parsing Design Document

Let's ask, how do we want the parsing interface, to appear on the highest level. i.e., when we are instantiating and using the parser in `main`
```cpp
int main() {
    VTParser p;
    while (true) { // Main program loop
        input = get_bytes_from_pty();
        p.parse(input);
    }
}
```

So pretty simple, at least at the high-level.
Let's think about what the parser is doing under-the-hood.
It receives this long buffer of characters. Effectively, it has to consume characters one-by-one, tracking what state it is currently in, and taking necessary actions depending on input whether it's switching states, consuming parameters, or sending commands

now what should parse do?
```cpp
fn parse(char* chunks) {
    while (chunks) {
        // at a particular time
        actions = parse.getNext(c);
        // based on next, we have to execute at most three actions
        // getNext should handle all of the internal manipulations for the parse and then spit out a list of 3 actions to do
        // the parser just spits out actions, doesnt care about what to do with them
        terminal.exec(actions); // Terminal can use a has-a relationship to reference the Parser to use its current state for the actions
        // but ideally the actions should be packaged up so that the parser's state is not necessary for the terminal to execute
        // this suggests that an action shouldn't just be a primitive enum, but rather a variant of potential payloads depending on the action
        // if print, carries a character
        // if control dispatch, carries the params and intermediates.
    }
}
```

So perhaps the best split is the following

Actions struct:
- carries action count
- carries a static array of actions

Action type:
- a variant that can be a number of different types that represent the different actions

Parser
- carries state
- params (of a current control sequence or device control sequence)
- markers or intermediate characters for a control function

so roughly we can already lay out the parser
```cpp
class Parser {
    
    private:
        State m_state;
        Intermediates m_int; // Struct that holds intermediate char and                             // index but can also embody utf8 semantics
        Params m_pars; // Encapsulates the parameters and respective bookkeeping
};
```

the lookup table will map mode and bytes to a response struct that contains a next state and a transition action
this allows us to act for potential exit of the current state, a transition action, and an entry to the next state
