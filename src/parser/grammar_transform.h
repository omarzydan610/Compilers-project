#pragma once

#include "grammar.h"

// Bonus: rewrites a grammar so that it can be parsed predictively.

// Removes direct and indirect left recursion (A -> A x ...).
Grammar eliminateLeftRecursion(const Grammar& grammar);

// Pulls out prefixes shared by alternatives of the same nonterminal (A -> x y | x z).
Grammar leftFactor(const Grammar& grammar);
