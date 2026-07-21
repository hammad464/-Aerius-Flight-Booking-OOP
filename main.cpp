#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <iomanip>
#include <thread>
#include <chrono>
#include <limits>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <sstream>
#include <cstring>

#ifdef _WIN32
#include <windows.h>
#else
#include <cstdlib>
#endif

// --- ANSI TERMINAL COLORS & UI UTILITIES ---
namespace TUI {
    const std::string RESET   = "\033[0m";
    const std::string BOLD    = "\033[1m";
    const std::string RED     = "\033[31m";
    const std::string GREEN   = "\033[32m";
    const std::string YELLOW  = "\033[33m";
    const std::string BLUE    = "\033[34m";
    const std::string MAGENTA = "\033[35m";
    const std::string CYAN    = "\033[36m";
    const std::string WHITE   = "\033[37m";

    // Renders a stylized block header for terminal menus
    void drawHeader(const std::string& title) {
        std::cout << BLUE << BOLD << "\n=========================================================\n";
        std::cout << "                 " << CYAN << title << "\n";
        std::cout << BLUE << "=========================================================\n" << RESET;
    }

    void drawLine() {
        std::cout << BLUE << "---------------------------------------------------------\n" << RESET;
    }

    void printSuccess(const std::string& msg) {
        std::cout << GREEN << BOLD << "[✔] " << RESET << GREEN << msg << "\n" << RESET;
    }

    void printError(const std::string& msg) {
        std::cout << RED << BOLD << "[✘] " << RESET << RED << msg << "\n" << RESET;
    }

    void printInfo(const std::string& msg) {
        std::cout << CYAN << BOLD << "[i] " << RESET << CYAN << msg << "\n" << RESET;
    }
}

// Configures console mode on Windows to native ANSI escape sequence support
#ifdef _WIN32
void enableVirtualTerminalProcessing() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE) return;
    DWORD dwMode = 0;
    if (!GetConsoleMode(hOut, &dwMode)) return;
    dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(hOut, dwMode);
}
#else
void enableVirtualTerminalProcessing() {}
#endif

// --- GENERAL UTILITY FUNCTIONS ---

// Instant screen clear using ANSI escape sequences (bypasses high overhead of spawning system shell)
void clearScreen() {
    std::cout << "\033[2J\033[1;1H";
}

void sleepMs(int ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

// Flushes standard input buffer to recover from invalid format inputs
void flushInput() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

// Exception-safe string-to-integer conversion (prevents crashes from corrupt DB files)
bool safeStoi(const std::string& str, int& outVal) {
    try {
        outVal = std::stoi(str);
        return true;
    } catch (...) {
        outVal = 0;
        return false;
    }
}

// Exception-safe string-to-double conversion
bool safeStod(const std::string& str, double& outVal) {
    try {
        outVal = std::stod(str);
        return true;
    } catch (...) {
        outVal = 0.0;
        return false;
    }
}

// Trims leading and trailing whitespace characters
std::string trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, last - first + 1);
}

// Prevents directory traversal attacks by limiting usernames to alphanumeric/underscores
bool sanitizeUsername(const std::string& username) {
    if (username.empty() || username.length() > 30) return false;
    for (char c : username) {
        if (!std::isalnum(c) && c != '_') return false;
    }
    return true;
}

// Validates strict CNIC pattern: XXXXX-XXXXXXX-X with all-digit check
bool isValidCNIC(const std::string& cnic) {
    if (cnic.length() != 15) return false;
    for (int i = 0; i < 15; ++i) {
        if (i == 5 || i == 13) {
            if (cnic[i] != '-') return false;
        } else {
            if (!std::isdigit(cnic[i])) return false;
        }
    }
    return true;
}

// Validates strict Phone pattern: XXXX-XXXXXXX with all-digit check
bool isValidPhone(const std::string& phone) {
    if (phone.length() != 12) return false;
    for (int i = 0; i < 12; ++i) {
        if (i == 4) {
            if (phone[i] != '-') return false;
        } else {
            if (!std::isdigit(phone[i])) return false;
        }
    }
    return true;
}

// Enforces name consists only of alphabet letters and spaces
bool isValidName(const std::string& name) {
    std::string trimmed = trim(name);
    if (trimmed.empty()) return false;
    for (char c : trimmed) {
        if (!std::isalpha(c) && c != ' ') return false;
    }
    return true;
}

// Dynamically sets up localized data filesystem structure
void initDirectories() {
    std::filesystem::create_directories("data/users");
    std::filesystem::create_directories("data/seats");
}

// --- SHA-256 CRYPTOGRAPHIC HASH IMPLEMENTATION ---
class SHA256 {
private:
    typedef unsigned char uint8;
    typedef unsigned int uint32;
    typedef unsigned long long uint64;

    const static uint32 sha256_k[];
    static const unsigned int SHA224_256_BLOCK_SIZE = (512/8);

    uint32 m_h[8];
    uint8 m_data[64];
    uint32 m_len;
    uint64 m_tot_len;

    // Compresses 512-bit message blocks using logical functions and SHA constants
    void transform(const uint8 *message, uint32 block_nb) {
        uint32 w[64];
        uint32 wv[8];
        uint32 t1, t2;
        int i, j;
        for (uint32 b = 0; b < block_nb; b++) {
            const uint8 *sub_message = message + b * 64;
            for (i = 0; i < 16; i++) {
                w[i] = ((uint32)sub_message[i*4] << 24)
                     | ((uint32)sub_message[i*4 + 1] << 16)
                     | ((uint32)sub_message[i*4 + 2] << 8)
                     | ((uint32)sub_message[i*4 + 3]);
            }
            for (i = 16; i < 64; i++) {
                w[i] = s1(w[i-2]) + w[i-7] + s0(w[i-15]) + w[i-16];
            }
            for (j = 0; j < 8; j++) {
                wv[j] = m_h[j];
            }
            for (i = 0; i < 64; i++) {
                t1 = wv[7] + choose(wv[4], wv[5], wv[6]) + sig1(wv[4]) + sha256_k[i] + w[i];
                t2 = sig0(wv[0]) + maj(wv[0], wv[1], wv[2]);
                wv[7] = wv[6];
                wv[6] = wv[5];
                wv[5] = wv[4];
                wv[4] = wv[3] + t1;
                wv[3] = wv[2];
                wv[2] = wv[1];
                wv[1] = wv[0];
                wv[0] = t1 + t2;
            }
            for (i = 0; i < 8; i++) {
                m_h[i] += wv[i];
            }
        }
    }

    static inline uint32 rotr(uint32 x, uint32 n) { return (x >> n) | (x << (32 - n)); }
    static inline uint32 choose(uint32 x, uint32 y, uint32 z) { return (x & y) ^ (~x & z); }
    static inline uint32 maj(uint32 x, uint32 y, uint32 z) { return (x & y) ^ (x & z) ^ (y & z); }
    static inline uint32 sig0(uint32 x) { return rotr(x, 2) ^ rotr(x, 13) ^ rotr(x, 22); }
    static inline uint32 sig1(uint32 x) { return rotr(x, 6) ^ rotr(x, 11) ^ rotr(x, 25); }
    static inline uint32 s0(uint32 x) { return rotr(x, 7) ^ rotr(x, 18) ^ (x >> 3); }
    static inline uint32 s1(uint32 x) { return rotr(x, 17) ^ rotr(x, 19) ^ (x >> 10); }

public:
    void init() {
        m_h[0] = 0x6a09e667;
        m_h[1] = 0xbb67ae85;
        m_h[2] = 0x3c6ef372;
        m_h[3] = 0xa54ff53a;
        m_h[4] = 0x510e527f;
        m_h[5] = 0x9b05688c;
        m_h[6] = 0x1f83d9ab;
        m_h[7] = 0x5be0cd19;
        m_len = 0;
        m_tot_len = 0;
    }

    void update(const uint8 *message, uint32 len) {
        uint32 block_nb;
        uint32 new_len, rem_len, tmp_len;
        const uint8 *shifted_message;
        tmp_len = SHA224_256_BLOCK_SIZE - m_len;
        rem_len = len < tmp_len ? len : tmp_len;
        std::memcpy(&m_data[m_len], message, rem_len);
        if (m_len + len < SHA224_256_BLOCK_SIZE) {
            m_len += len;
            return;
        }
        new_len = len - rem_len;
        block_nb = new_len / SHA224_256_BLOCK_SIZE;
        shifted_message = message + rem_len;
        transform(m_data, 1);
        transform(shifted_message, block_nb);
        rem_len = new_len % SHA224_256_BLOCK_SIZE;
        std::memcpy(m_data, shifted_message + block_nb * SHA224_256_BLOCK_SIZE, rem_len);
        m_len = rem_len;
        m_tot_len += (block_nb + 1) * SHA224_256_BLOCK_SIZE;
    }

    void final(uint8 *digest) {
        uint32 block_nb;
        uint32 pm_len;
        uint64 len_b;
        block_nb = (1 + ((SHA224_256_BLOCK_SIZE - 9) < m_len));
        len_b = (m_tot_len + m_len) << 3;
        pm_len = block_nb * SHA224_256_BLOCK_SIZE;
        std::memset(m_data + m_len, 0, pm_len - m_len);
        m_data[m_len] = 0x80;
        m_data[pm_len - 8] = (uint8)(len_b >> 56);
        m_data[pm_len - 7] = (uint8)(len_b >> 48);
        m_data[pm_len - 6] = (uint8)(len_b >> 40);
        m_data[pm_len - 5] = (uint8)(len_b >> 32);
        m_data[pm_len - 4] = (uint8)(len_b >> 24);
        m_data[pm_len - 3] = (uint8)(len_b >> 16);
        m_data[pm_len - 2] = (uint8)(len_b >> 8);
        m_data[pm_len - 1] = (uint8)(len_b);
        transform(m_data, block_nb);
        for (int i = 0 ; i < 8; i++) {
            digest[i*4]     = (uint8)(m_h[i] >> 24);
            digest[i*4 + 1] = (uint8)(m_h[i] >> 16);
            digest[i*4 + 2] = (uint8)(m_h[i] >> 8);
            digest[i*4 + 3] = (uint8)(m_h[i]);
        }
    }
};

const unsigned int SHA256::sha256_k[] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

// Hashes plaintext password string to hexadecimal SHA-256 signature
std::string hashPassword(const std::string& input) {
    SHA256 ctx;
    ctx.init();
    ctx.update((const unsigned char*)input.c_str(), input.length());
    unsigned char digest[32];
    ctx.final(digest);
    std::stringstream ss;
    for (int i = 0; i < 32; ++i) {
        ss << std::hex << std::setw(2) << std::setfill('0') << (int)digest[i];
    }
    return ss.str();
}

// --- DATA MODELS ---
class User {
public:
    std::string username;
    std::string name;
    int age = 0;
    std::string gender;
    std::string cnic;
    std::string phoneNo;
    std::string password; // Saved as SHA-256 hash
    double bankBalance = 0.0;
    bool specialProtocol = false;
    int fileOpenCount = 0;
    int balanceCheckCount = 0;

    // Writes user object fields to data directory safely
    void saveToFile() const {
        if (!sanitizeUsername(username)) return;
        std::ofstream outFile("data/users/" + username + ".txt");
        if (outFile.is_open()) {
            outFile << "Username: " << username << "\n"
                    << "Name: " << name << "\n"
                    << "Age: " << age << "\n"
                    << "Gender: " << gender << "\n"
                    << "CNIC: " << cnic << "\n"
                    << "Phone Number: " << phoneNo << "\n"
                    << "Password: " << password << "\n"
                    << "Bank Balance: " << bankBalance << "\n"
                    << "Special Protocol: " << (specialProtocol ? "Yes" : "No") << "\n"
                    << "File Open Count: " << fileOpenCount << "\n"
                    << "Balance Check Count: " << balanceCheckCount << "\n";
        }
    }

    // Loads user data from file, utilizing robust parsing helpers
    static bool loadFromFile(const std::string& userStr, User& outUser) {
        if (!sanitizeUsername(userStr)) return false;
        std::ifstream inFile("data/users/" + userStr + ".txt");
        if (!inFile.is_open()) return false;

        std::string line;
        while (std::getline(inFile, line)) {
            size_t colon = line.find(": ");
            if (colon == std::string::npos) continue;
            std::string key = line.substr(0, colon);
            std::string val = line.substr(colon + 2);
            
            if (key == "Username") outUser.username = val;
            else if (key == "Name") outUser.name = val;
            else if (key == "Age") safeStoi(val, outUser.age);
            else if (key == "Gender") outUser.gender = val;
            else if (key == "CNIC") outUser.cnic = val;
            else if (key == "Phone Number") outUser.phoneNo = val;
            else if (key == "Password") outUser.password = val;
            else if (key == "Bank Balance") safeStod(val, outUser.bankBalance);
            else if (key == "Special Protocol") outUser.specialProtocol = (val == "Yes");
            else if (key == "File Open Count") safeStoi(val, outUser.fileOpenCount);
            else if (key == "Balance Check Count") safeStoi(val, outUser.balanceCheckCount);
        }
        return true;
    }

    static bool isUsernameUnique(const std::string& username) {
        if (!sanitizeUsername(username)) return false;
        std::ifstream file("data/users/" + username + ".txt");
        return !file.is_open();
    }
};

class Flight {
public:
    std::string destination;
    std::vector<std::string> timings;

    Flight(std::string dest, std::vector<std::string> times) 
        : destination(std::move(dest)), timings(std::move(times)) {}
};

// --- CORE SYSTEM ---
class AirlineBookingSystem {
private:
    std::vector<Flight> domesticFlights;
    std::vector<Flight> internationalFlights;

    static constexpr double BUSINESS_PRICE = 399.0;
    static constexpr double FIRST_CLASS_PRICE = 199.0;
    static constexpr double ECONOMY_PRICE = 99.0;
    static constexpr double WINDOW_EXTRA = 25.0;

    // Renders the seat layout grid using ANSI escape formatting: Green O (open) / Red X (booked)
    void displaySeats(const std::vector<std::string>& seats, int choice) {
        std::cout << "        1  2   3  4  5   6  7\n";
        std::cout << "      +---------------------+\n";
        char rowLabels[] = {'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I'};
        
        for (int i = 0; i < 9; i++) {
            if ((choice == 1 && i > 2) || (choice == 2 && (i < 3 || i > 5)) || (choice == 3 && i < 6)) {
                continue; // Skip rows outside selection class
            }
            std::cout << "  " << TUI::CYAN << rowLabels[i] << TUI::RESET << "   | ";
            const std::string& r = seats[i];
            
            auto printSeat = [](char s) {
                if (s == '0') {
                    std::cout << TUI::GREEN << "O" << TUI::RESET;
                } else {
                    std::cout << TUI::RED << "X" << TUI::RESET;
                }
            };
            
            printSeat(r[0]); std::cout << "  ";
            printSeat(r[1]); std::cout << "   ";
            printSeat(r[2]); std::cout << "  ";
            printSeat(r[3]); std::cout << "  ";
            printSeat(r[4]); std::cout << "   ";
            printSeat(r[5]); std::cout << "  ";
            printSeat(r[6]);
            std::cout << " |\n";
        }
        std::cout << "      +---------------------+\n";
        std::cout << "      (" << TUI::GREEN << "O" << TUI::RESET << " = Available, " << TUI::RED << "X" << TUI::RESET << " = Booked)\n\n";
    }

    void loadSeats(const std::string& filename, std::vector<std::string>& seats) {
        std::ifstream file(filename);
        if (!file.is_open()) return;

        std::string line;
        int i = 0;
        while (std::getline(file, line) && i < 9) {
            if (line.length() >= 7) seats[i] = line.substr(0, 7);
            i++;
        }
    }

    void saveSeats(const std::string& filename, const std::vector<std::string>& seats) {
        std::ofstream file(filename);
        for (const auto& row : seats) file << row << "\n";
    }

    // Handles flight seat booking logic, balance deductions, and discount computations
    void processBooking(User& user, const Flight& flight, int timingIndex) {
        // Sanitize destination to ensure only valid path name is used
        std::string sanitizedDest = flight.destination;
        sanitizedDest.erase(std::remove_if(sanitizedDest.begin(), sanitizedDest.end(), [](char c) {
            return !std::isalnum(c) && c != '_';
        }), sanitizedDest.end());

        std::string filename = "data/seats/" + sanitizedDest + "_" + std::to_string(timingIndex + 1) + ".txt";
        std::vector<std::string> seats(9, "0000000");
        loadSeats(filename, seats);

        double totalBill = 0;
        int windowSeats = 0;

        while (true) {
            clearScreen();
            TUI::drawHeader("SEAT SELECTION");
            std::cout << "Available Classes and Prices:\n";
            std::cout << "1. Business Class (Rows A-C) - $" << BUSINESS_PRICE << "\n";
            std::cout << "2. First Class (Rows D-F) - $" << FIRST_CLASS_PRICE << "\n";
            std::cout << "3. Economy Class (Rows G-I) - $" << ECONOMY_PRICE << "\n";
            std::cout << "Extra Cost for Window Seats: $" << WINDOW_EXTRA << "\n";
            TUI::drawLine();

            int choice;
            std::cout << "Select class (1-3): ";
            if (!(std::cin >> choice) || choice < 1 || choice > 3) {
                TUI::printError("Invalid input. Redirecting...");
                flushInput(); sleepMs(1500); continue;
            }

            std::cout << "\n";
            displaySeats(seats, choice);

            char rowStart = (choice == 1) ? 'A' : (choice == 2) ? 'D' : 'G';
            char rowEnd = (choice == 1) ? 'C' : (choice == 2) ? 'F' : 'I';

            std::cout << "Enter row (" << rowStart << "-" << rowEnd << "): ";
            char rowChar;
            std::cin >> rowChar;
            rowChar = std::toupper(rowChar);
            int row = rowChar - 'A';

            if (row < rowStart - 'A' || row > rowEnd - 'A') {
                TUI::printError("Invalid row selected. Redirecting...");
                flushInput(); sleepMs(1500); continue;
            }

            std::cout << "Enter column (1-7): ";
            int col;
            if (!(std::cin >> col) || col < 1 || col > 7) {
                TUI::printError("Invalid column selected. Redirecting...");
                flushInput(); sleepMs(1500); continue;
            }
            
            int actualCol = col - 1;

            if (seats[row][actualCol] == '1') {
                TUI::printError("Seat already booked. Redirecting...");
                sleepMs(1500); continue;
            }

            seats[row][actualCol] = '1';
            TUI::printSuccess("Seat booked successfully in memory!");
            
            totalBill += (choice == 1) ? BUSINESS_PRICE : (choice == 2) ? FIRST_CLASS_PRICE : ECONOMY_PRICE;
            if (actualCol == 0 || actualCol == 6) { // Leftmost & rightmost column represent window seats
                windowSeats++;
                totalBill += WINDOW_EXTRA;
            }

            std::cout << "\n1. Book another seat\n2. Finish and Checkout\nChoice: ";
            int nextAction;
            if (!(std::cin >> nextAction)) {
                flushInput();
                break;
            }
            if (nextAction == 2) break;
        }

        // Apply discount logic and cap total discounts to 50% max to protect ledger integrity
        double discountedBill = totalBill;
        double discountFactor = 0.0;

        if (user.specialProtocol) {
            discountFactor += 0.20; // flat 20% professional discount
        }
        
        double loyaltyDiscount = 0.0;
        if (user.balanceCheckCount > 10) {
            loyaltyDiscount += 0.05;
            loyaltyDiscount += (0.02 * (user.balanceCheckCount / 5));
        }
        if (user.fileOpenCount > 20) {
            loyaltyDiscount += 0.05;
            loyaltyDiscount += (0.02 * (user.fileOpenCount / 5));
        }

        // Cap loyalty discount component to 30% max
        if (loyaltyDiscount > 0.30) {
            loyaltyDiscount = 0.30;
        }
        discountFactor += loyaltyDiscount;

        // Cap absolute combined discount factor to 50% max
        if (discountFactor > 0.50) {
            discountFactor = 0.50;
        }

        discountedBill -= (totalBill * discountFactor);
        if (discountedBill < 0.0) {
            discountedBill = 0.0;
        }
        
        double finalBill = discountedBill;
        double discountAmount = totalBill - discountedBill;

        clearScreen();
        TUI::drawHeader("BOOKING RECEIPT");
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "Destination:       " << TUI::YELLOW << flight.destination << TUI::RESET << "\n";
        std::cout << "Timing:            " << flight.timings[timingIndex] << "\n";
        std::cout << "Total Initial Bill: $" << totalBill << "\n";
        
        if (discountAmount > 0) {
            std::cout << "Discounts Applied: -$" << TUI::GREEN << discountAmount << TUI::RESET << " (" << (discountFactor * 100) << "% off)\n";
        }
        std::cout << "Final Bill:        " << TUI::BOLD << TUI::CYAN << "$" << finalBill << TUI::RESET << "\n";
        TUI::drawLine();

        // Perform transaction logic (commit modifications only on balance verify success)
        if (user.bankBalance >= finalBill) {
            user.bankBalance -= finalBill;
            saveSeats(filename, seats);
            user.saveToFile();
            TUI::printSuccess("Payment successful!");
            std::cout << "Remaining bank balance: $" << TUI::GREEN << user.bankBalance << TUI::RESET << "\n";
        } else {
            TUI::printError("Payment failed! Insufficient bank balance.");
            std::cout << "Required: $" << finalBill << " | Available: $" << user.bankBalance << "\n";
            std::cout << "Booking canceled.\n";
        }
        
        std::cout << "\nPress Enter to return to the menu...";
        flushInput(); std::cin.get();
    }

public:
    AirlineBookingSystem() {
        std::vector<std::string> standardTimes = {"10:00 AM", "01:00 PM", "04:00 PM", "07:00 PM"};
        domesticFlights = {
            {"Islamabad", standardTimes}, {"Multan", standardTimes}, 
            {"Skardu", standardTimes}, {"Karachi", standardTimes}, 
            {"Peshawar", standardTimes}
        };
        internationalFlights = {
            {"Oman", standardTimes}, {"Nigeria", standardTimes}, 
            {"Dubai", standardTimes}, {"Toronto", standardTimes}, 
            {"Saudi_Arabia", standardTimes}
        };
    }

    void displayFlights(bool isDomestic) {
        const auto& flights = isDomestic ? domesticFlights : internationalFlights;
        TUI::drawHeader(isDomestic ? "DOMESTIC FLIGHTS" : "INTERNATIONAL FLIGHTS");
        std::cout << std::left << std::setw(6) << "ID" 
                  << std::setw(16) << "Destination" 
                  << std::setw(13) << "Timing 1" << std::setw(13) << "Timing 2" 
                  << std::setw(13) << "Timing 3" << std::setw(13) << "Timing 4" << "\n";
        TUI::drawLine();
        
        for (size_t i = 0; i < flights.size(); ++i) {
            std::cout << std::left << std::setw(6) << (i + 1)
                      << TUI::YELLOW << std::setw(16) << flights[i].destination << TUI::RESET;
            for (const auto& t : flights[i].timings) std::cout << std::setw(13) << t;
            std::cout << "\n";
        }
        TUI::drawLine();
    }

    void bookFlight(User& user) {
        while (true) {
            clearScreen();
            TUI::drawHeader("BOOK A FLIGHT");
            std::cout << "1. Domestic Flights\n2. International Flights\n3. Back\n";
            TUI::drawLine();
            std::cout << "Choice: ";
            int type;
            if (!(std::cin >> type) || type < 1 || type > 3) { 
                TUI::printError("Invalid selection. Try again.");
                flushInput(); sleepMs(1000); continue; 
            }
            if (type == 3) return;
            
            bool isDom = (type == 1);
            const auto& flightsList = isDom ? domesticFlights : internationalFlights;
            
            clearScreen();
            displayFlights(isDom);
            
            std::cout << "\nSelect a flight destination (1-" << flightsList.size() << "): ";
            int fIndex;
            if (!(std::cin >> fIndex) || fIndex < 1 || fIndex > (int)flightsList.size()) {
                TUI::printError("Invalid selection."); 
                flushInput(); sleepMs(1000); continue;
            }
            
            const Flight& flight = flightsList[fIndex - 1];
            
            std::cout << "Select a timing (1-" << flight.timings.size() << "): ";
            int tIndex;
            if (!(std::cin >> tIndex) || tIndex < 1 || tIndex > (int)flight.timings.size()) {
                TUI::printError("Invalid timing."); 
                flushInput(); sleepMs(1000); continue;
            }
            
            std::cout << "\n" << TUI::CYAN << "Checking status. Please wait..." << TUI::RESET << "\n";
            sleepMs(1000);
            processBooking(user, flight, tIndex - 1);
            return;
        }
    }
};

// --- APP FLOW (CONTROLLERS) ---

// Handles registration workflow with strict field validations
void signUp() {
    User user;
    clearScreen();
    TUI::drawHeader("REGISTRATION SYSTEM");
    
    while (true) {
        std::cout << "Enter a unique Username: ";
        std::cin >> user.username;
        if (!sanitizeUsername(user.username)) {
            TUI::printError("Invalid username! Only alphanumeric characters and underscores are allowed (no spaces, max 30 chars).");
            continue;
        }
        if (User::isUsernameUnique(user.username)) break;
        TUI::printError("Username already exists. Please choose another.");
    }
    
    flushInput();
    std::cout << "Enter your Full Name (letters & spaces only): ";
    while (true) {
        std::getline(std::cin, user.name);
        if (isValidName(user.name)) {
            user.name = trim(user.name);
            break;
        }
        TUI::printError("Invalid name format. Letters and spaces only: ");
    }
    
    std::cout << "Enter your Age (5-79): ";
    while (!(std::cin >> user.age) || user.age < 5 || user.age > 79) {
        TUI::printError("Invalid age. Enter a number between 5 and 79: ");
        flushInput();
    }
    
    flushInput();
    std::cout << "Enter your Gender (Male/Female): ";
    while (true) {
        std::string genderIn;
        std::getline(std::cin, genderIn);
        std::string lower = trim(genderIn);
        std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
        if (lower == "male" || lower == "female") {
            user.gender = (lower == "male") ? "Male" : "Female";
            break;
        }
        TUI::printError("Invalid gender. Please enter 'Male' or 'Female': ");
    }
    
    std::cout << "Enter your CNIC number (XXXXX-XXXXXXX-X): ";
    while (true) {
        std::cin >> user.cnic;
        if (isValidCNIC(user.cnic)) break;
        TUI::printError("Invalid CNIC format. Follow XXXXX-XXXXXXX-X (digits only with correct hyphen placement): ");
    }
    
    std::cout << "Enter your Phone Number (03XX-XXXXXXX): ";
    while (true) {
        std::cin >> user.phoneNo;
        if (isValidPhone(user.phoneNo)) break;
        TUI::printError("Invalid format. Follow XXXX-XXXXXXX (e.g., 0333-1234567): ");
    }
    
    flushInput();
    std::cout << "Enter a Password: ";
    std::string rawPassword;
    std::getline(std::cin, rawPassword);
    user.password = hashPassword(rawPassword); // Securely record password hash signature
    
    std::cout << "Enter your initial Bank Balance ($): ";
    while (!(std::cin >> user.bankBalance) || user.bankBalance < 0) {
        TUI::printError("Invalid balance. Enter a non-negative number: ");
        flushInput();
    }
    
    std::cout << "\nAre you from any of the following professions?\n";
    std::cout << "1. Army Official\n2. Judiciary Person\n3. Bureaucrat\n4. Politician\n5. Staff Member\n6. None of them\n";
    TUI::drawLine();
    std::cout << "Choice: ";
    int prof;
    if (!(std::cin >> prof)) { flushInput(); prof = 6; }
    user.specialProtocol = (prof >= 1 && prof <= 5);
    
    user.saveToFile();
    
    // Append username to master index file
    std::ofstream usernamesFile("data/usernames.txt", std::ios::app);
    if (usernamesFile.is_open()) {
        usernamesFile << user.username << "\n";
    }
    
    TUI::printSuccess("Account created successfully!");
    std::cout << "Press Enter to return to the main menu...";
    flushInput(); std::cin.get();
}

// Handles user sign-in validation via password hashing verification
bool login(User& loggedInUser) {
    clearScreen();
    TUI::drawHeader("LOGIN SYSTEM");
    std::string inputUsername, inputPassword;
    
    std::cout << "Enter your Username: ";
    std::cin >> inputUsername;
    
    if (!sanitizeUsername(inputUsername)) {
        TUI::printError("Invalid username input.");
        std::cout << "Press Enter to continue...";
        flushInput(); std::cin.get();
        return false;
    }
    
    User tempUser;
    if (!User::loadFromFile(inputUsername, tempUser)) {
        TUI::printError("Username not found.");
        std::cout << "Press Enter to continue...";
        flushInput(); std::cin.get();
        return false;
    }
    
    std::cout << "Enter your Password: ";
    std::cin >> inputPassword;
    
    // Hash input password and compare with stored signature
    if (tempUser.password == hashPassword(inputPassword)) {
        loggedInUser = tempUser;
        loggedInUser.fileOpenCount++;
        loggedInUser.saveToFile();
        
        TUI::printSuccess("Login successful!");
        std::cout << "Press Enter to continue to booking system...";
        flushInput(); std::cin.get();
        return true;
    } else {
        TUI::printError("Invalid credentials.");
        std::cout << "Press Enter to continue...";
        flushInput(); std::cin.get();
        return false;
    }
}

// Displays portal dashboard for logged in users
void flightMenu(User& user) {
    AirlineBookingSystem abs;
    while (true) {
        clearScreen();
        TUI::drawHeader("AERIUS BOOKING PORTAL");
        std::cout << "Welcome back, " << TUI::BOLD << TUI::YELLOW << user.name << TUI::RESET << "!\n\n";
        std::cout << "1. Book a Flight Ticket\n";
        std::cout << "2. View Flight Schedules\n";
        std::cout << "3. Check Bank Balance\n";
        std::cout << "4. Logout and Exit Portal\n";
        TUI::drawLine();
        std::cout << "Choice: ";
        
        int choice;
        if (!(std::cin >> choice)) { flushInput(); continue; }
        
        if (choice == 1) {
            abs.bookFlight(user);
        } else if (choice == 2) {
            while (true) {
                clearScreen();
                TUI::drawHeader("FLIGHT SCHEDULE SEARCH");
                std::cout << "1. Domestic Flights\n2. International Flights\n3. Back\n";
                TUI::drawLine();
                std::cout << "Choice: ";
                int sub;
                if (!(std::cin >> sub)) { flushInput(); continue; }
                if (sub == 1) { 
                    clearScreen();
                    abs.displayFlights(true); 
                    std::cout << "\nPress Enter to go back..."; 
                    flushInput(); std::cin.get(); 
                }
                else if (sub == 2) { 
                    clearScreen();
                    abs.displayFlights(false); 
                    std::cout << "\nPress Enter to go back..."; 
                    flushInput(); std::cin.get(); 
                }
                else break;
            }
        } else if (choice == 3) {
            user.balanceCheckCount++;
            user.saveToFile();
            clearScreen();
            TUI::drawHeader("ACCOUNT BALANCE");
            std::cout << "Current Account Balance: " << TUI::BOLD << TUI::GREEN << "$" << std::fixed << std::setprecision(2) << user.bankBalance << TUI::RESET << "\n";
            std::cout << "Total balance checks conducted: " << user.balanceCheckCount << "\n";
            std::cout << "\nPress Enter to continue...";
            flushInput(); std::cin.get();
        } else if (choice == 4) {
            TUI::printInfo("Logging out of portal...");
            sleepMs(1000);
            break;
        }
    }
}

// --- MAIN RUNNER ---
int main() {
    enableVirtualTerminalProcessing(); // Setup ANSI support for Windows Command Prompt/PowerShell
    initDirectories();                 // Setup localized directories
    
    clearScreen();
    std::cout << TUI::CYAN << TUI::BOLD << "\n\t\tAerius - Your Wings to Seamless Travel.\t\t\n" << TUI::RESET;
    std::cout << "\t----------------------------------------------------\n";
    std::cout << "\tPress Enter to launch application...";
    std::cin.get();
    
    clearScreen();
    std::cout << "Initializing system modules... Please wait.\n";
    sleepMs(1000);
    
    while (true) {
        clearScreen();
        TUI::drawHeader("AERIUS FLIGHT BOOKING SYSTEM");
        std::cout << "1. REGISTER NEW ACCOUNT\n";
        std::cout << "2. PORTAL LOGIN\n";
        std::cout << "3. EXIT APPLICATION\n";
        TUI::drawLine();
        std::cout << "Choice (1-3): ";
        
        int choice;
        if (!(std::cin >> choice)) {
            flushInput();
            continue;
        }
        
        if (choice == 1) {
            signUp();
        } else if (choice == 2) {
            User user;
            if (login(user)) {
                flightMenu(user);
            }
        } else if (choice == 3) {
            clearScreen();
            TUI::drawHeader("THANK YOU FOR FLYING AERIUS");
            std::cout << TUI::GREEN << "Exiting application. Have a safe and seamless journey!\n" << TUI::RESET;
            sleepMs(1500);
            break;
        }
    }
    return 0;
}