#pragma once
#include <string>
#include <vector>

// check if s is a valid "double number" string per lab rules
bool isValidDoubleString(const std::string &s);

// add two valid numeric strings (they can have sign and decimal)
// PRECONDITION: both inputs are valid under isValidDoubleString
std::string addStringDoubles(const std::string &a, const std::string &b);

// helpers exposed for main
// split one line like "123   456" or "123.456   +1"
std::vector<std::string> splitTwoTokens(const std::string &line);

// normalize string number for math:
//   - keep sign separately
//   - strip leading zeros in integer part
//   - ensure there's a decimal point with digits on both sides
// This is mostly used internally, but we'll keep it here for clarity/debug.
struct NormalizedNumber {
    bool negative;          // true if '-'
    std::string intPart;    // digits left of decimal, no leading zeros unless "0"
    std::string fracPart;   // digits right of decimal (may be empty "" if no decimal given)
};

NormalizedNumber normalizeNumber(const std::string &s);
