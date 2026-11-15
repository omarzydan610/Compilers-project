#include "nfa.h"

#include <stdexcept>

namespace {

using Kind = Symbol::Kind;

// A piece of NFA with one entry state and one exit state.
struct Fragment {
    int start;
    int end;
};

// Thompson's construction, parsing the pattern by recursive descent:
//   union  := concat ('|' concat)*
//   concat := repeat repeat*
//   repeat := atom ('*' | '+')*
//   atom   := Chars | Lambda | '(' union ')'
class ThompsonBuilder {
public:
    ThompsonBuilder(Nfa& nfa, const TokenRule& rule) : nfa_(nfa), rule_(rule) {}

    Fragment build() {
        Fragment fragment = parseUnion();
        if (pos_ != rule_.pattern.size()) fail();
        return fragment;
    }

private:
    Nfa& nfa_;
    const TokenRule& rule_;
    size_t pos_ = 0;

    bool at(Kind kind) const {
        return pos_ < rule_.pattern.size() && rule_.pattern[pos_].kind == kind;
    }

    bool atAtomStart() const {
        return at(Kind::Chars) || at(Kind::Lambda) || at(Kind::LParen);
    }

    [[noreturn]] void fail() const {
        throw std::runtime_error("invalid regular expression for '" + rule_.name + "'");
    }

    Fragment newFragment() {
        nfa_.states.resize(nfa_.states.size() + 2);
        int start = static_cast<int>(nfa_.states.size()) - 2;
        return {start, start + 1};
    }

    void addEpsilon(int from, int to) {
        nfa_.states[from].epsilon.push_back(to);
    }

    Fragment parseUnion() {
        Fragment option = parseConcat();
        if (!at(Kind::Or)) return option;

        Fragment result = newFragment();
        while (true) {
            addEpsilon(result.start, option.start);
            addEpsilon(option.end, result.end);
            if (!at(Kind::Or)) return result;
            pos_++;
            option = parseConcat();
        }
    }

    Fragment parseConcat() {
        Fragment result = parseRepeat();
        while (atAtomStart()) {
            Fragment next = parseRepeat();
            addEpsilon(result.end, next.start);
            result.end = next.end;
        }
        return result;
    }

    Fragment parseRepeat() {
        Fragment result = parseAtom();
        while (at(Kind::Star) || at(Kind::Plus)) {
            bool canSkip = at(Kind::Star);
            pos_++;

            Fragment loop = newFragment();
            addEpsilon(loop.start, result.start);
            addEpsilon(result.end, loop.end);
            addEpsilon(result.end, result.start);         // repeat
            if (canSkip) addEpsilon(loop.start, loop.end);  // zero times
            result = loop;
        }
        return result;
    }

    Fragment parseAtom() {
        if (at(Kind::LParen)) {
            pos_++;
            Fragment inner = parseUnion();
            if (!at(Kind::RParen)) fail();
            pos_++;
            return inner;
        } else if (at(Kind::Lambda)) {
            pos_++;
            Fragment fragment = newFragment();
            addEpsilon(fragment.start, fragment.end);
            return fragment;
        } else if (at(Kind::Chars)) {
            const Symbol& symbol = rule_.pattern[pos_++];
            Fragment fragment = newFragment();
            for (int c = symbol.from; c <= symbol.to; c++) {
                nfa_.states[fragment.start].moves[static_cast<char>(c)].push_back(fragment.end);
            }
            return fragment;
        } else {
            fail();
        }
    }
};

}  // namespace

Nfa buildNfa(const std::vector<TokenRule>& rules) {
    Nfa nfa;
    nfa.states.resize(1);  // state 0: the new common start state
    nfa.start = 0;

    for (size_t i = 0; i < rules.size(); i++) {
        Fragment fragment = ThompsonBuilder(nfa, rules[i]).build();
        nfa.states[nfa.start].epsilon.push_back(fragment.start);
        nfa.states[fragment.end].token = static_cast<int>(i);
    }
    return nfa;
}
