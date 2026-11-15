#include "nfa.h"

#include <stdexcept>

// Thompson's construction, done with loops in three steps:
//   1. addConcatenation  make concatenation explicit    a b* | c    ->  a · b* | c
//   2. toPostfix         put operators after operands   a · b* | c  ->  a b * · c |
//   3. ThompsonBuilder   read the postfix symbols with a stack of NFA fragments,
//                        calling one handler per symbol type

namespace {

using Kind = Symbol::Kind;

[[noreturn]] void invalid(const std::string& reason) {
    throw std::runtime_error(reason);
}

// ---------- Step 1: explicit concatenation ----------

// Can a symbol of this kind be the last symbol of an operand?  a  \L  )  *  +
bool endsOperand(Kind kind) {
    return kind == Kind::Chars || kind == Kind::Lambda || kind == Kind::RParen ||
           kind == Kind::Star || kind == Kind::Plus;
}

// Can a symbol of this kind be the first symbol of an operand?  a  \L  (
bool startsOperand(Kind kind) {
    return kind == Kind::Chars || kind == Kind::Lambda || kind == Kind::LParen;
}

// Inserts a Concat symbol between every two operands that stand next to each other.
Pattern addConcatenation(const Pattern& pattern) {
    Pattern result;
    for (const Symbol& symbol : pattern) {
        if (!result.empty() && endsOperand(result.back().kind) && startsOperand(symbol.kind)) {
            result.push_back({Kind::Concat});
        }
        result.push_back(symbol);
    }
    return result;
}

// ---------- Step 2: infix to postfix (shunting-yard) ----------

// How strongly a binary operator binds. "(" is the weakest, so nothing is popped past it.
int precedence(Kind kind) {
    switch (kind) {
        case Kind::Concat: return 2;
        case Kind::Or:     return 1;
        default:           return 0;
    }
}

void moveTop(std::vector<Symbol>& operators, Pattern& output) {
    output.push_back(operators.back());
    operators.pop_back();
}

Pattern toPostfix(const Pattern& infix) {
    Pattern output;
    std::vector<Symbol> operators;  // stack of operators and "(" waiting to be output

    for (const Symbol& symbol : infix) {
        switch (symbol.kind) {
            case Kind::Chars:
            case Kind::Lambda:
            case Kind::Star:  // * and + already come right after their operand
            case Kind::Plus:
                output.push_back(symbol);
                break;

            case Kind::LParen:
                operators.push_back(symbol);
                break;

            case Kind::RParen:
                while (!operators.empty() && operators.back().kind != Kind::LParen) {
                    moveTop(operators, output);
                }
                if (operators.empty()) invalid("')' without '('");
                operators.pop_back();  // drop the "("
                break;

            case Kind::Concat:
            case Kind::Or:
                while (!operators.empty() && precedence(operators.back().kind) >= precedence(symbol.kind)) {
                    moveTop(operators, output);
                }
                operators.push_back(symbol);
                break;
        }
    }

    while (!operators.empty()) {
        if (operators.back().kind == Kind::LParen) invalid("'(' without ')'");
        moveTop(operators, output);
    }
    return output;
}

// ---------- Step 3: postfix to NFA ----------

// A piece of NFA with one entry state and one exit state.
struct Fragment {
    int start;
    int end;
};

class ThompsonBuilder {
public:
    explicit ThompsonBuilder(Nfa& nfa) : nfa_(nfa) {}

    Fragment build(const Pattern& postfix) {
        for (const Symbol& symbol : postfix) {
            switch (symbol.kind) {
                case Kind::Chars:  handleChars(symbol); break;
                case Kind::Lambda: handleLambda();      break;
                case Kind::Concat: handleConcat();      break;
                case Kind::Or:     handleOr();          break;
                case Kind::Star:   handleStar();        break;
                case Kind::Plus:   handlePlus();        break;
                case Kind::LParen:
                case Kind::RParen: break;  // never in postfix
            }
        }
        if (fragments_.size() != 1) invalid("incomplete expression");
        return fragments_.back();
    }

private:
    Nfa& nfa_;
    std::vector<Fragment> fragments_;  // stack of finished pieces

    // a:  start --a--> end  (one edge per character for a range such as a-z)
    void handleChars(const Symbol& symbol) {
        Fragment piece = newFragment();
        for (int c = symbol.from; c <= symbol.to; c++) {
            addMove(piece.start, static_cast<char>(c), piece.end);
        }
        push(piece);
    }

    // \L:  start --ε--> end
    void handleLambda() {
        Fragment piece = newFragment();
        addEpsilon(piece.start, piece.end);
        push(piece);
    }

    // first · second:  first.end --ε--> second.start
    void handleConcat() {
        Fragment second = pop();
        Fragment first = pop();
        addEpsilon(first.end, second.start);
        Fragment piece = {first.start, second.end};
        push(piece);
    }

    // first | second:  a new start leads into both, and both lead to a new end
    void handleOr() {
        Fragment second = pop();
        Fragment first = pop();
        Fragment piece = newFragment();
        addEpsilon(piece.start, first.start);
        addEpsilon(piece.start, second.start);
        addEpsilon(first.end, piece.end);
        addEpsilon(second.end, piece.end);
        push(piece);
    }

    // body+:  go through body once, then go back to its start as often as needed
    void handlePlus() {
        Fragment body = pop();
        Fragment piece = newFragment();
        addEpsilon(piece.start, body.start);
        addEpsilon(body.end, piece.end);
        addEpsilon(body.end, body.start);  // repeat
        push(piece);
    }

    // body*:  the same as body+, plus a way to skip body entirely
    void handleStar() {
        handlePlus();
        Fragment piece = fragments_.back();
        addEpsilon(piece.start, piece.end);  // zero times
    }

    Fragment newFragment() {
        nfa_.states.resize(nfa_.states.size() + 2);
        int start = static_cast<int>(nfa_.states.size()) - 2;
        return {start, start + 1};
    }

    void addMove(int from, char c, int to) {
        nfa_.states[from].moves[c].push_back(to);
    }

    void addEpsilon(int from, int to) {
        nfa_.states[from].epsilon.push_back(to);
    }

    void push(Fragment piece) {
        fragments_.push_back(piece);
    }

    Fragment pop() {
        if (fragments_.empty()) invalid("operator without an operand");
        Fragment top = fragments_.back();
        fragments_.pop_back();
        return top;
    }
};

// Builds the NFA fragment of one rule.
Fragment buildFragment(Nfa& nfa, const TokenRule& rule) {
    try {
        Pattern postfix = toPostfix(addConcatenation(rule.pattern));
        return ThompsonBuilder(nfa).build(postfix);
    } catch (const std::runtime_error& error) {
        throw std::runtime_error("invalid regular expression for '" + rule.name + "': " + error.what());
    }
}

}  // namespace

Nfa buildNfa(const std::vector<TokenRule>& rules) {
    Nfa nfa;
    nfa.states.resize(1);  // state 0: the new common start state
    nfa.start = 0;

    for (size_t i = 0; i < rules.size(); i++) {
        Fragment fragment = buildFragment(nfa, rules[i]);
        nfa.states[nfa.start].epsilon.push_back(fragment.start);
        nfa.states[fragment.end].token = static_cast<int>(i);
    }
    return nfa;
}
