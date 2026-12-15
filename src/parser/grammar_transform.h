#pragma once

#include "grammar.h"

// Removes direct and indirect left recursion or throws for recursive cycles
// that cannot derive a base string.
Grammar eliminateLeftRecursion(const Grammar& grammar);

// Pulls out prefixes shared by alternatives of the same nonterminal.
Grammar leftFactor(const Grammar& grammar);
