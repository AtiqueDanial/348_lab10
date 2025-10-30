#include "string_calc.hpp"
#include <cctype>
#include <algorithm>

// trim spaces from both ends
static std::string trim(const std::string &s) {
    size_t start = 0;
    while (start < s.size() && std::isspace((unsigned char)s[start])) start++;
    size_t end = s.size();
    while (end > start && std::isspace((unsigned char)s[end-1])) end--;
    return s.substr(start, end - start);
}

// split a line into exactly two tokens separated by spaces
std::vector<std::string> splitTwoTokens(const std::string &line) {
    std::vector<std::string> result;
    std::string cur;
    bool inToken = false;
    for (char c : line) {
        if (std::isspace((unsigned char)c)) {
            if (inToken) {
                result.push_back(cur);
                cur.clear();
                inToken = false;
            }
        } else {
            cur.push_back(c);
            inToken = true;
        }
    }
    if (inToken) {
        result.push_back(cur);
    }
    return result;
}

// check validity rules from the lab
bool isValidDoubleString(const std::string &raw) {
    std::string s = trim(raw);
    if (s.empty()) return false;

    size_t i = 0;

    // optional sign
    bool neg = false;
    if (s[i] == '+' || s[i] == '-') {
        neg = (s[i] == '-');
        i++;
        if (i == s.size()) return false; // sign only is not allowed
    }

    // now we parse digits, maybe '.', then more digits
    bool seenDigitBeforeDot = false;
    bool seenDot = false;
    bool seenDigitAfterDot = false;

    // we also must ensure: 
    // - digits may include leading zeros (allowed)
    // - if '.' appears, must have >=1 digit on LEFT and >=1 digit on RIGHT

    while (i < s.size()) {
        char c = s[i];
        if (std::isdigit((unsigned char)c)) {
            if (!seenDot) {
                seenDigitBeforeDot = true;
            } else {
                seenDigitAfterDot = true;
            }
        } else if (c == '.') {
            if (seenDot) {
                // two dots -> invalid
                return false;
            }
            seenDot = true;
            // NOTE: we don't instantly reject here.
        } else {
            // invalid char
            return false;
        }
        i++;
    }

    // must have at least one digit overall
    if (!seenDigitBeforeDot && !seenDigitAfterDot) return false;

    // if there was a dot, need >=1 left and >=1 right of dot
    if (seenDot) {
        if (!seenDigitBeforeDot) return false;
        if (!seenDigitAfterDot) return false;
    }

    // strings like "+." or "-." or "." will fail above

    return true;
}

// helper: remove leading zeros from a digits string, but leave one '0' if all zeros
static std::string stripLeadingZeros(const std::string &digits) {
    size_t i = 0;
    while (i < digits.size() && digits[i] == '0') i++;
    if (i == digits.size()) {
        return "0";
    }
    return digits.substr(i);
}

// normalize: produce sign, intPart, fracPart
NormalizedNumber normalizeNumber(const std::string &raw) {
    std::string s = trim(raw);

    NormalizedNumber out;
    out.negative = false;
    out.intPart = "0";
    out.fracPart = "";

    size_t i = 0;
    if (s[i] == '+' || s[i] == '-') {
        out.negative = (s[i] == '-');
        i++;
    }

    // split around '.'
    std::string leftDigits;
    std::string rightDigits;
    bool seenDot = false;
    for (; i < s.size(); i++) {
        char c = s[i];
        if (c == '.') {
            seenDot = true;
        } else {
            if (!seenDot) {
                leftDigits.push_back(c);
            } else {
                rightDigits.push_back(c);
            }
        }
    }

    if (leftDigits.empty()) leftDigits = "0";
    out.intPart = stripLeadingZeros(leftDigits);

    // fracPart: trailing zeros can stay because for addition we need align length
    out.fracPart = rightDigits; // may be ""

    return out;
}

// add two non-negative integer strings (no sign, only digits)
static std::string addUnsignedIntegerStrings(const std::string &a,
                                             const std::string &b) {
    std::string A = a;
    std::string B = b;

    // make same length by padding front with zeros
    if (A.size() < B.size()) A = std::string(B.size() - A.size(), '0') + A;
    if (B.size() < A.size()) B = std::string(A.size() - B.size(), '0') + B;

    int carry = 0;
    std::string res;
    for (int i = (int)A.size()-1; i >= 0; --i) {
        int da = A[i] - '0';
        int db = B[i] - '0';
        int sum = da + db + carry;
        carry = sum / 10;
        int digit = sum % 10;
        res.push_back((char)('0' + digit));
    }
    if (carry) res.push_back((char)('0' + carry));
    std::reverse(res.begin(), res.end());
    return res;
}

// compare magnitudes (abs) of two normalized numbers
// return -1 if |x| < |y|, 0 if equal, 1 if |x| > |y|
static int compareAbs(const NormalizedNumber &x, const NormalizedNumber &y) {
    // compare integer length
    if (x.intPart.size() < y.intPart.size()) return -1;
    if (x.intPart.size() > y.intPart.size()) return 1;
    // same length
    if (x.intPart < y.intPart) return -1;
    if (x.intPart > y.intPart) return 1;

    // compare fractional part by padding
    std::string fx = x.fracPart;
    std::string fy = y.fracPart;
    size_t L = std::max(fx.size(), fy.size());
    fx += std::string(L - fx.size(), '0');
    fy += std::string(L - fy.size(), '0');

    if (fx < fy) return -1;
    if (fx > fy) return 1;
    return 0;
}

// subtract |b| from |a|, assuming |a| >= |b|, return unsigned result
// a and b each = intPart.fracPart (but split)
static NormalizedNumber subtractAbs(const NormalizedNumber &A,
                                    const NormalizedNumber &B) {
    // We'll do decimal subtraction by borrowing across frac/int.

    // Step 1: pad fractional parts to same length
    size_t L = std::max(A.fracPart.size(), B.fracPart.size());
    std::string af = A.fracPart + std::string(L - A.fracPart.size(), '0');
    std::string bf = B.fracPart + std::string(L - B.fracPart.size(), '0');

    // Step 2: subtract fractional bf from af (af >= bf not guaranteed, may borrow)
    std::string fracRes(L, '0');
    int borrow = 0;
    for (int i = (int)L-1; i >= 0; --i) {
        int da = (af[i]-'0') - borrow;
        int db = (bf[i]-'0');
        if (da < db) {
            da += 10;
            borrow = 1;
        } else {
            borrow = 0;
        }
        int diff = da - db;
        fracRes[i] = (char)('0' + diff);
    }

    // Step 3: subtract integer with borrow if any
    // make same length by padding front
    std::string ai = A.intPart;
    std::string bi = B.intPart;
    if (ai.size() < bi.size()) ai = std::string(bi.size() - ai.size(), '0') + ai;
    if (bi.size() < ai.size()) bi = std::string(ai.size() - bi.size(), '0') + bi;

    std::string intRes(ai.size(), '0');
    for (int i = (int)ai.size()-1; i >= 0; --i) {
        int da = (ai[i]-'0') - borrow;
        int db = (bi[i]-'0');
        if (da < db) {
            da += 10;
            borrow = 1;
        } else {
            borrow = 0;
        }
        int diff = da - db;
        intRes[i] = (char)('0' + diff);
    }

    // strip leading zeros from integer result
    NormalizedNumber out;
    out.negative = false;
    out.intPart = stripLeadingZeros(intRes);

    // strip trailing zeros in fractional? For display later we'll trim.
    out.fracPart = fracRes;
    return out;
}

// add magnitudes |A| + |B|  (both NormalizedNumber, ignoring sign)
static NormalizedNumber addAbs(const NormalizedNumber &A,
                               const NormalizedNumber &B) {
    // 1. pad fractional to same length
    size_t L = std::max(A.fracPart.size(), B.fracPart.size());
    std::string af = A.fracPart + std::string(L - A.fracPart.size(), '0');
    std::string bf = B.fracPart + std::string(L - B.fracPart.size(), '0');

    // 2. add fractional from right to left
    std::string fracRes(L, '0');
    int carry = 0;
    for (int i = (int)L-1; i >= 0; --i) {
        int da = af[i]-'0';
        int db = bf[i]-'0';
        int sum = da + db + carry;
        carry = sum / 10;
        int digit = sum % 10;
        fracRes[i] = (char)('0' + digit);
    }

    // 3. add integer + carry
    std::string intRes = addUnsignedIntegerStrings(A.intPart, B.intPart);
    if (carry) {
        // add carry to intRes
        intRes = addUnsignedIntegerStrings(intRes, std::to_string(carry));
        carry = 0;
    }

    // create result
    NormalizedNumber out;
    out.negative = false;
    out.intPart = stripLeadingZeros(intRes);
    out.fracPart = fracRes;
    return out;
}

// convert NormalizedNumber -> printable string
static std::string toPrintable(const NormalizedNumber &N, bool negSign) {
    // trim trailing zeros from fracPart
    std::string f = N.fracPart;
    while (!f.empty() && f.back() == '0') {
        f.pop_back();
    }

    std::string res;
    if (negSign && !(N.intPart == "0" && f.empty())) {
        res.push_back('-');
    }
    res += N.intPart;
    if (!f.empty()) {
        res.push_back('.');
        res += f;
    }
    return res;
}

// main adder with sign handling
std::string addStringDoubles(const std::string &a, const std::string &b) {
    NormalizedNumber A = normalizeNumber(a);
    NormalizedNumber B = normalizeNumber(b);

    // Cases:
    // (+A) + (+B)  -> addAbs
    // (-A) + (-B)  -> addAbs, sign negative
    // (+A) + (-B)  -> compareAbs, subtract bigger - smaller
    // (-A) + (+B)  -> same but with roles swapped

    if (!A.negative && !B.negative) {
        NormalizedNumber S = addAbs(A,B);
        return toPrintable(S, false);
    }
    if (A.negative && B.negative) {
        NormalizedNumber S = addAbs(A,B);
        return toPrintable(S, true);
    }

    // different signs: effectively A - B or B - A
    // we'll think of it as (+big) - (+small)
    bool Apos = !A.negative;
    bool Bpos = !B.negative;

    // compute |A| ? |B|
    int cmp = compareAbs(A,B);
    if (cmp == 0) {
        // they cancel
        return "0";
    }

    if (cmp > 0) {
        // |A| > |B|
        NormalizedNumber D = subtractAbs(A,B); // |A|-|B|
        bool neg = A.negative; // sign of the bigger magnitude
        return toPrintable(D, neg);
    } else {
        // |B| > |A|
        NormalizedNumber D = subtractAbs(B,A); // |B|-|A|
        bool neg = B.negative;
        return toPrintable(D, neg);
    }
}
