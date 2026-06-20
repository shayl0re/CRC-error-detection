// ============================================================
//  CRC Error Detection — Enhanced Edition
//  Features:
//    • CRC-8, CRC-16, CRC-32 standard presets
//    • Custom generator polynomial
//    • Multi-bit, burst, and random error injection
//    • Step-by-step verbose division trace
//    • File I/O mode (encode/check binary files)
//    • Statistics mode: run N trials, report detection rate
// ============================================================

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <random>
#include <iomanip>
#include <bitset>
#include <cstring>
#include <algorithm>
using namespace std;

// ─────────────────────────────────────────────
//  ANSI Color Helpers
// ─────────────────────────────────────────────
#define RESET   "\033[0m"
#define BOLD    "\033[1m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define CYAN    "\033[36m"
#define MAGENTA "\033[35m"
#define DIM     "\033[2m"

// ─────────────────────────────────────────────
//  Preset Generator Polynomials
// ─────────────────────────────────────────────
map<string, string> PRESETS = {
    {"CRC-4",    "10011"},                          // x^4 + x + 1
    {"CRC-8",    "100000111"},                      // x^8 + x^2 + x + 1
    {"CRC-16",   "11000000000000101"},               // CRC-16-IBM
    {"CRC-32",   "100000100110000010001110110110111"}, // CRC-32 (Ethernet)
    {"CRC-CCITT","10001000000100001"},               // x^16 + x^12 + x^5 + 1
};

// ─────────────────────────────────────────────
//  Core: XOR two equal-length binary strings
// ─────────────────────────────────────────────
string xorStrings(const string& a, const string& b) {
    string result;
    result.reserve(b.size() - 1);
    for (int i = 1; i < (int)b.size(); i++)
        result += (a[i] == b[i]) ? '0' : '1';
    return result;
}

// ─────────────────────────────────────────────
//  Core: Modulo-2 Division (optionally verbose)
// ─────────────────────────────────────────────
string mod2Division(string dividend, const string& divisor, bool verbose = false) {
    int dlen = divisor.size();
    int step = dlen;
    string pick = dividend.substr(0, step);
    int stepNum = 1;
    string zeros(dlen, '0'); // always use divisor length for zero padding

    while (step < (int)dividend.size()) {
        if (verbose) {
            cout << DIM << "  Step " << setw(2) << stepNum++ << ": " << RESET;
            cout << pick << " XOR ";
        }
        if (pick[0] == '1') {
            if (verbose) cout << divisor << " = ";
            pick = xorStrings(pick, divisor) + dividend[step];
        } else {
            if (verbose) cout << zeros << " = ";
            pick = xorStrings(pick, zeros) + dividend[step];
        }
        if (verbose) cout << pick << "\n";
        step++;
    }

    // Last step
    if (verbose) cout << DIM << "  Step " << setw(2) << stepNum << ": " << RESET;
    if (pick[0] == '1') {
        if (verbose) cout << pick << " XOR " << divisor << " = ";
        pick = xorStrings(pick, divisor);
    } else {
        if (verbose) cout << pick << " XOR " << zeros << " = ";
        pick = xorStrings(pick, zeros);
    }
    if (verbose) cout << pick << YELLOW << "  <- remainder" << RESET << "\n";

    return pick;
}

// ─────────────────────────────────────────────
//  Encode: data → transmitted frame
// ─────────────────────────────────────────────
string encodeCRC(const string& data, const string& generator, bool verbose = false) {
    int n = generator.size() - 1;
    string augmented = data + string(n, '0');
    if (verbose) {
        cout << "  " << CYAN << "Augmented data:" << RESET << " " << augmented
             << "  (appended " << n << " zeros)\n";
        cout << "  " << CYAN << "XOR division steps:\n" << RESET;
    }
    string crc = mod2Division(augmented, generator, verbose);
    return data + crc;
}

// ─────────────────────────────────────────────
//  Check: received frame → pass / fail
// ─────────────────────────────────────────────
bool checkCRC(const string& received, const string& generator, bool verbose = false) {
    if (verbose) {
        cout << "  " << CYAN << "XOR division steps:\n" << RESET;
    }
    string remainder = mod2Division(received, generator, verbose);
    for (char c : remainder)
        if (c == '1') return false;
    return true;
}

// ─────────────────────────────────────────────
//  Error Injection
// ─────────────────────────────────────────────
enum class ErrorType { SINGLE, MULTI, BURST, RANDOM };

string injectError(const string& frame, ErrorType type,
                   int bitPos = 0, int count = 1, int burstLen = 4,
                   mt19937& rng = *((mt19937*)nullptr)) {
    string corrupted = frame;
    int len = frame.size();

    if (type == ErrorType::SINGLE) {
        int pos = bitPos % len;
        corrupted[pos] = (corrupted[pos] == '0') ? '1' : '0';
    }
    else if (type == ErrorType::MULTI) {
        // Flip `count` specific evenly-spaced bits
        for (int i = 0; i < count; i++) {
            int pos = (bitPos + i * (len / max(count, 1))) % len;
            corrupted[pos] = (corrupted[pos] == '0') ? '1' : '0';
        }
    }
    else if (type == ErrorType::BURST) {
        // Flip a contiguous burst of `burstLen` bits starting at bitPos
        for (int i = 0; i < burstLen && (bitPos + i) < len; i++) {
            int pos = bitPos + i;
            corrupted[pos] = (corrupted[pos] == '0') ? '1' : '0';
        }
    }
    else if (type == ErrorType::RANDOM) {
        // Flip `count` random bits
        uniform_int_distribution<int> dist(0, len - 1);
        for (int i = 0; i < count; i++) {
            int pos = dist(rng);
            corrupted[pos] = (corrupted[pos] == '0') ? '1' : '0';
        }
    }

    return corrupted;
}

// Show bit-diff between original and corrupted
void showDiff(const string& original, const string& corrupted) {
    cout << "  Original:  " << original << "\n";
    cout << "  Corrupted: ";
    for (int i = 0; i < (int)original.size(); i++) {
        if (original[i] != corrupted[i])
            cout << RED << BOLD << corrupted[i] << RESET;
        else
            cout << corrupted[i];
    }
    cout << "\n";
    cout << DIM << "  Diff:      ";
    for (int i = 0; i < (int)original.size(); i++)
        cout << (original[i] != corrupted[i] ? "^" : " ");
    cout << RESET << "\n";
}

// ─────────────────────────────────────────────
//  Statistics Mode
// ─────────────────────────────────────────────
void runStatistics(const string& data, const string& generator, int trials = 1000) {
    mt19937 rng(42);
    string frame = encodeCRC(data, generator);
    int frameLen = frame.size();

    int detected_single = 0, detected_double = 0,
        detected_burst4 = 0, undetected_random = 0, total_random = 0;

    // Single-bit: test every possible position
    for (int i = 0; i < frameLen; i++) {
        string c = injectError(frame, ErrorType::SINGLE, i);
        if (!checkCRC(c, generator)) detected_single++;
    }

    // Double-bit: random pairs
    uniform_int_distribution<int> dist(0, frameLen - 1);
    for (int t = 0; t < trials; t++) {
        string c = injectError(frame, ErrorType::MULTI, dist(rng), 2);
        if (!checkCRC(c, generator)) detected_double++;
    }

    // Burst-4: all starting positions
    int detected_burst = 0;
    for (int i = 0; i < frameLen - 4; i++) {
        string c = injectError(frame, ErrorType::BURST, i, 1, 4);
        if (!checkCRC(c, generator)) detected_burst++;
    }

    // Random 3-bit errors
    for (int t = 0; t < trials; t++) {
        total_random++;
        string c = injectError(frame, ErrorType::RANDOM, 0, 3, 0, rng);
        if (!checkCRC(c, generator)) detected_burst4++;
        else undetected_random++;
    }

    cout << "\n" << BOLD << CYAN << "  ┌─ Detection Statistics ────────────────────────┐\n" << RESET;
    cout << CYAN << "  │" << RESET << BOLD << "  Frame length   : " << RESET << frameLen << " bits\n";
    cout << CYAN << "  │" << RESET << BOLD << "  Generator      : " << RESET << generator << "\n";
    cout << CYAN << "  │\n" << RESET;

    auto pct = [](int a, int b) { return b ? 100.0 * a / b : 0.0; };

    cout << CYAN << "  │" << RESET << "  Single-bit errors detected  : "
         << GREEN << detected_single << "/" << frameLen
         << " (" << fixed << setprecision(1) << pct(detected_single, frameLen) << "%)\n" << RESET;

    cout << CYAN << "  │" << RESET << "  Double-bit errors detected  : "
         << GREEN << detected_double << "/" << trials
         << " (" << pct(detected_double, trials) << "%)\n" << RESET;

    cout << CYAN << "  │" << RESET << "  Burst-4 errors detected     : "
         << GREEN << detected_burst << "/" << (frameLen - 4)
         << " (" << pct(detected_burst, frameLen - 4) << "%)\n" << RESET;

    cout << CYAN << "  │" << RESET << "  Random 3-bit errors detected: "
         << GREEN << detected_burst4 << "/" << total_random
         << " (" << pct(detected_burst4, total_random) << "%)\n" << RESET;

    if (undetected_random > 0)
        cout << CYAN << "  │" << RESET << RED << "  Undetected random errors     : "
             << undetected_random << RESET << "\n";

    cout << CYAN << "  └───────────────────────────────────────────────┘\n" << RESET;
}

// ─────────────────────────────────────────────
//  File I/O Mode
// ─────────────────────────────────────────────
string fileToBinary(const string& filename) {
    ifstream file(filename, ios::binary);
    if (!file) { cerr << "Error: cannot open " << filename << "\n"; exit(1); }
    string binary;
    char byte;
    while (file.get(byte))
        binary += bitset<8>((unsigned char)byte).to_string();
    return binary;
}

void binaryToFile(const string& binary, const string& filename) {
    ofstream file(filename, ios::binary);
    for (int i = 0; i + 8 <= (int)binary.size(); i += 8) {
        char byte = (char)bitset<8>(binary.substr(i, 8)).to_ulong();
        file.put(byte);
    }
}

void runFileMode(const string& inputFile, const string& generator) {
    cout << BOLD << CYAN << "\n  ── File Mode ──────────────────────────────────\n" << RESET;
    cout << "  Reading: " << inputFile << "\n";

    string data = fileToBinary(inputFile);
    cout << "  Data size: " << data.size() << " bits (" << data.size() / 8 << " bytes)\n";

    string frame = encodeCRC(data, generator);
    string crcBits = frame.substr(data.size());

    cout << "  CRC (" << generator.size() - 1 << " bits): " << crcBits << "\n";

    string outFile = inputFile + ".crc";
    binaryToFile(frame, outFile);
    cout << GREEN << "  ✔ Encoded frame written to: " << outFile << RESET << "\n";

    // Verify it
    string readBack = fileToBinary(outFile);
    bool ok = checkCRC(readBack, generator);
    cout << (ok ? GREEN : RED)
         << "  Verification: " << (ok ? "✔ PASS" : "✘ FAIL") << RESET << "\n";
}

// ─────────────────────────────────────────────
//  Interactive Demo Mode
// ─────────────────────────────────────────────
void printSeparator(const string& title = "") {
    cout << "\n" << CYAN << "  ══════════════════════════════════════════════\n";
    if (!title.empty())
        cout << "  " << BOLD << title << RESET << CYAN << "\n";
    cout << "  ══════════════════════════════════════════════\n" << RESET;
}

void printHeader() {
    cout << "\n";
    cout << CYAN << "  ╔══════════════════════════════════════════╗\n";
    cout << "  ║" << RESET << BOLD << "        CRC Error Detection — Enhanced      " << RESET << CYAN << "║\n";
    cout << "  ╚══════════════════════════════════════════╝\n" << RESET;
}

void runInteractiveDemo(const string& data, const string& generator, bool verbose) {

    printSeparator("SENDER SIDE");
    cout << "  Original data      : " << BOLD << data << RESET << "\n";
    cout << "  Generator poly     : " << BOLD << generator << RESET << "\n";

    if (verbose) cout << "\n";
    string frame = encodeCRC(data, generator, verbose);
    string crc = frame.substr(data.size());

    if (verbose) cout << "\n";
    cout << "  CRC checksum       : " << YELLOW << crc << RESET << "\n";
    cout << "  Transmitted frame  : " << GREEN << data << RESET << "|" << YELLOW << crc << RESET << "\n";
    cout << DIM << "                       (data)   (crc)\n" << RESET;

    // Test 1: Clean
    printSeparator("RECEIVER — Test 1: Clean Transmission");
    cout << "  Received frame: " << frame << "\n";
    if (verbose) cout << "\n";
    bool ok = checkCRC(frame, generator, verbose);
    if (verbose) cout << "\n";
    cout << (ok ? GREEN "  ✔ No error detected. Data accepted.\n" RESET
                : RED "  ✘ Error detected! Data rejected.\n" RESET);

    // Test 2: Single-bit error
    printSeparator("RECEIVER — Test 2: Single-Bit Error (bit 0)");
    string c1 = injectError(frame, ErrorType::SINGLE, 0);
    showDiff(frame, c1);
    cout << (checkCRC(c1, generator) ? GREEN "  ✔ NOT detected (false negative!)\n" RESET
                                     : RED "  ✘ Error detected! Frame rejected.\n" RESET);

    // Test 3: Burst error
    printSeparator("RECEIVER — Test 3: Burst Error (4 bits at position 2)");
    mt19937 rng(0);
    string c2 = injectError(frame, ErrorType::BURST, 2, 1, 4);
    showDiff(frame, c2);
    cout << (checkCRC(c2, generator) ? GREEN "  ✔ NOT detected\n" RESET
                                     : RED "  ✘ Error detected! Frame rejected.\n" RESET);

    // Test 4: Multi-bit error
    printSeparator("RECEIVER — Test 4: 3 Random Bit Errors");
    string c3 = injectError(frame, ErrorType::RANDOM, 0, 3, 0, rng);
    showDiff(frame, c3);
    cout << (checkCRC(c3, generator) ? GREEN "  ✔ NOT detected\n" RESET
                                     : RED "  ✘ Error detected! Frame rejected.\n" RESET);

    // Statistics
    printSeparator("DETECTION STATISTICS");
    runStatistics(data, generator);

    // Interactive check
    printSeparator("INTERACTIVE CHECK");
    cout << "  Enter a frame to verify (or 'skip'): ";
    string userFrame;
    cin >> userFrame;
    if (userFrame != "skip") {
        bool res = checkCRC(userFrame, generator);
        cout << (res ? GREEN "  ✔ No error detected.\n" RESET
                     : RED "  ✘ Error detected in frame!\n" RESET);
    }

    cout << "\n";
}

// ─────────────────────────────────────────────
//  Main
// ─────────────────────────────────────────────
int main(int argc, char* argv[]) {

    // ── File mode: ./crc --file <file> [--preset CRC-16] ──
    if (argc >= 3 && string(argv[1]) == "--file") {
        string gen = (argc >= 5 && string(argv[3]) == "--preset")
                     ? PRESETS[argv[4]]
                     : PRESETS["CRC-16"];
        runFileMode(argv[2], gen);
        return 0;
    }

    // ── Stats mode: ./crc --stats <data> <gen> ──
    if (argc >= 4 && string(argv[1]) == "--stats") {
        runStatistics(argv[2], argv[3]);
        return 0;
    }

    printHeader();

    // Preset menu
    cout << "\n  " << BOLD << "Select generator polynomial:\n" << RESET;
    int i = 1;
    vector<string> presetKeys;
    for (auto& [k, v] : PRESETS) {
        cout << "  [" << i++ << "] " << setw(10) << left << k << " " << DIM << v << RESET << "\n";
        presetKeys.push_back(k);
    }
    cout << "  [" << i << "] Custom\n";
    cout << "\n  Choice: ";
    int choice;
    cin >> choice;

    string generator;
    if (choice >= 1 && choice <= (int)presetKeys.size()) {
        generator = PRESETS[presetKeys[choice - 1]];
        cout << "  Using " << presetKeys[choice - 1] << ": " << DIM << generator << RESET << "\n";
    } else {
        cout << "  Enter generator polynomial (binary): ";
        cin >> generator;
    }

    cout << "\n  Enter binary data: ";
    string data;
    cin >> data;

    cout << "\n  Verbose step-by-step trace? [y/n]: ";
    char v;
    cin >> v;
    bool verbose = (v == 'y' || v == 'Y');

    runInteractiveDemo(data, generator, verbose);

    return 0;
}
