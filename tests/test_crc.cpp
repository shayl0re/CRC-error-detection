#include <iostream>
#include <string>
using namespace std;

#define RESET  "\033[0m"
#define GREEN  "\033[32m"
#define RED    "\033[31m"
#define BOLD   "\033[1m"
#define CYAN   "\033[36m"

string xorStrings(const string& a, const string& b) {
    string result;
    for (int i = 1; i < (int)b.size(); i++)
        result += (a[i] == b[i]) ? '0' : '1';
    return result;
}
string mod2Division(string dividend, const string& divisor) {
    int dlen = divisor.size();
    int step = dlen;
    string pick = dividend.substr(0, step);
    string zeros(dlen, '0');
    while (step < (int)dividend.size()) {
        if (pick[0] == '1') pick = xorStrings(pick, divisor) + dividend[step];
        else pick = xorStrings(pick, zeros) + dividend[step];
        step++;
    }
    if (pick[0] == '1') pick = xorStrings(pick, divisor);
    else pick = xorStrings(pick, zeros);
    return pick;
}
string encodeCRC(const string& data, const string& gen) {
    int n = gen.size() - 1;
    return data + mod2Division(data + string(n, '0'), gen);
}
bool checkCRC(const string& received, const string& gen) {
    string rem = mod2Division(received, gen);
    for (char c : rem) if (c == '1') return false;
    return true;
}

int passed = 0, failed = 0;
void test(const string& name, bool result) {
    if (result) { cout << GREEN << "  ✔ PASS" << RESET << "  " << name << "\n"; passed++; }
    else        { cout << RED   << "  ✘ FAIL" << RESET << "  " << name << "\n"; failed++; }
}

int main() {
    cout << "\n" << CYAN << BOLD << "  ── CRC Unit Tests ─────────────────────────\n" << RESET;

    test("xorStrings: 1001 XOR 1001 = 000",     xorStrings("1001","1001") == "000");
    test("xorStrings: 1010 XOR 1100 = 110",     xorStrings("1010","1100") == "110");

    // README example: data=10011101, gen=1001 -> frame=10011101100
    string f1 = encodeCRC("10011101", "1001");
    test("README example: frame is 10011101100",  f1 == "10011101100");
    test("README example: clean check passes",    checkCRC(f1, "1001"));

    // Corrupt and detect
    string c1 = f1; c1[0] ^= 1;
    test("Single-bit error detected",            !checkCRC(c1, "1001"));

    // All-zeros
    string f2 = encodeCRC("00000000", "1001");
    test("All-zeros data encodes clean",          checkCRC(f2, "1001"));

    // All-ones
    string f3 = encodeCRC("11111111", "10011");
    test("All-ones data encodes clean",           checkCRC(f3, "10011"));

    // CRC-8
    string gen8 = "100000111";
    string f4 = encodeCRC("10110101", gen8);
    test("CRC-8: clean frame passes",             checkCRC(f4, gen8));
    string c4 = f4; c4[4] = (c4[4]=='0')?'1':'0';
    test("CRC-8: corrupted frame detected",       !checkCRC(c4, gen8));

    // Remainder of valid frame must be all-zero
    string rem = mod2Division(f1, "1001");
    bool allZero = true;
    for (char c : rem) if (c == '1') { allZero = false; break; }
    test("Remainder of valid frame is all-zero",  allZero);

    cout << "\n  ───────────────────────────────────────────\n";
    cout << "  " << GREEN << passed << " passed" << RESET;
    if (failed) cout << "  " << RED << failed << " failed" << RESET;
    else cout << "  " << GREEN << "All tests passed! ✔" << RESET;
    cout << "\n\n";
    return failed ? 1 : 0;
}
