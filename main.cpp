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

#ifdef _WIN32
#include <windows.h>
#else
#include <cstdlib>
#endif

// --- UTILITY FUNCTIONS ---
void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void sleepMs(int ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

void flushInput() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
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
    std::string password;
    double bankBalance = 0.0;
    bool specialProtocol = false;
    int fileOpenCount = 0;
    int balanceCheckCount = 0;

    void saveToFile() const {
        std::ofstream outFile(username + ".txt");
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

    static bool loadFromFile(const std::string& userStr, User& outUser) {
        std::ifstream inFile(userStr + ".txt");
        if (!inFile.is_open()) return false;

        std::string line;
        while (std::getline(inFile, line)) {
            size_t colon = line.find(": ");
            if (colon == std::string::npos) continue;
            std::string key = line.substr(0, colon);
            std::string val = line.substr(colon + 2);
            
            if (key == "Username") outUser.username = val;
            else if (key == "Name") outUser.name = val;
            else if (key == "Age") outUser.age = std::stoi(val);
            else if (key == "Gender") outUser.gender = val;
            else if (key == "CNIC") outUser.cnic = val;
            else if (key == "Phone Number") outUser.phoneNo = val;
            else if (key == "Password") outUser.password = val;
            else if (key == "Bank Balance") outUser.bankBalance = std::stod(val);
            else if (key == "Special Protocol") outUser.specialProtocol = (val == "Yes");
            else if (key == "File Open Count") outUser.fileOpenCount = std::stoi(val);
            else if (key == "Balance Check Count") outUser.balanceCheckCount = std::stoi(val);
        }
        return true;
    }

    static bool isUsernameUnique(const std::string& username) {
        std::ifstream file(username + ".txt");
        return !file.is_open(); // Unique if file does NOT exist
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

    const double BUSINESS_PRICE = 399.0;
    const double FIRST_CLASS_PRICE = 199.0;
    const double ECONOMY_PRICE = 99.0;
    const double WINDOW_EXTRA = 25.0;

    void displaySeats(const std::vector<std::string>& seats, int choice) {
        std::cout << "    12 345 67\n";
        std::cout << "    ---------\n";
        char rowLabels[] = {'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I'};
        
        for (int i = 0; i < 9; i++) {
            if ((choice == 1 && i > 2) || (choice == 2 && (i < 3 || i > 5)) || (choice == 3 && i < 6)) {
                continue; // Skip irrelevant class rows
            }
            std::cout << rowLabels[i] << "   ";
            const std::string& r = seats[i];
            // Format 7 chars visually into blocks: XX XXX XX
            std::cout << r.substr(0, 2) << " " << r.substr(2, 3) << " " << r.substr(5, 2) << "\n";
        }
    }

    void loadSeats(const std::string& filename, std::vector<std::string>& seats) {
        std::ifstream file(filename);
        if (!file.is_open()) return; // If doesn't exist, keeps default "0000000"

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

    void processBooking(User& user, const Flight& flight, int timingIndex) {
        std::string filename = flight.destination + "_" + std::to_string(timingIndex + 1) + ".txt";
        std::vector<std::string> seats(9, "0000000"); // 9 rows, 7 columns mapping
        loadSeats(filename, seats);

        double totalBill = 0;
        int windowSeats = 0;

        while (true) {
            clearScreen();
            std::cout << "Available Classes and Prices:\n";
            std::cout << "1. Business Class (Rows A-C) - $" << BUSINESS_PRICE << "\n";
            std::cout << "2. First Class (Rows D-F) - $" << FIRST_CLASS_PRICE << "\n";
            std::cout << "3. Economy Class (Rows G-I) - $" << ECONOMY_PRICE << "\n";
            std::cout << "Extra Cost for Window Seats: $" << WINDOW_EXTRA << "\n\n";

            int choice;
            std::cout << "Select class (1-3): ";
            if (!(std::cin >> choice) || choice < 1 || choice > 3) {
                std::cout << "Invalid input. Redirecting...\n";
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
                std::cout << "Invalid row. Redirecting...\n";
                flushInput(); sleepMs(1500); continue;
            }

            std::cout << "Enter column (1-7): ";
            int col;
            if (!(std::cin >> col) || col < 1 || col > 7) {
                std::cout << "Invalid column. Redirecting...\n";
                flushInput(); sleepMs(1500); continue;
            }
            
            int actualCol = col - 1; // Convert 1-7 to 0-6 index

            if (seats[row][actualCol] == '1') {
                std::cout << "Seat already booked. Redirecting...\n";
                sleepMs(1500); continue;
            }

            seats[row][actualCol] = '1';
            std::cout << "Seat booked successfully!\n";
            
            totalBill += (choice == 1) ? BUSINESS_PRICE : (choice == 2) ? FIRST_CLASS_PRICE : ECONOMY_PRICE;
            if (actualCol == 0 || actualCol == 6) { // Windows are boundaries
                windowSeats++;
                totalBill += WINDOW_EXTRA;
            }

            std::cout << "1. Book more\n2. Finish and Checkout\nChoice: ";
            int nextAction;
            std::cin >> nextAction;
            if (nextAction == 2) break;
        }

        // Apply Disount logic correctly to the BILL
        double discountedBill = totalBill;
        if (user.specialProtocol) {
            discountedBill -= (discountedBill * 0.20);
        }
        if (user.balanceCheckCount > 10) {
            discountedBill -= (discountedBill * 0.05);
            discountedBill -= (discountedBill * 0.02 * (user.balanceCheckCount / 5));
        }
        if (user.fileOpenCount > 20) {
            discountedBill -= (discountedBill * 0.05);
            discountedBill -= (discountedBill * 0.02 * (user.fileOpenCount / 5));
        }
        
        double finalBill = discountedBill;
        double discountAmount = totalBill - discountedBill;

        clearScreen();
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "\n------ Receipt ------\n";
        std::cout << "Destination: " << flight.destination << "\n";
        std::cout << "Timing: " << flight.timings[timingIndex] << "\n";
        std::cout << "Total initial bill: $" << totalBill << "\n";
        
        if (discountAmount > 0) std::cout << "Discounts applied: -$" << discountAmount << "\n";
        std::cout << "Final Bill: $" << finalBill << "\n";

        if (user.bankBalance >= finalBill) {
            user.bankBalance -= finalBill;
            saveSeats(filename, seats); // Apply transaction only if they have enough balance
            user.saveToFile();
            std::cout << "Payment successful! Remaining bank balance: $" << user.bankBalance << "\n";
        } else {
            std::cout << "Payment failed! Insufficient bank balance ($" << user.bankBalance << ").\n";
            std::cout << "Booking canceled.\n";
        }
        
        std::cout << "Press Enter to continue...";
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
        std::cout << std::left << std::setw(15) << "Destination" 
                  << std::setw(12) << "Timing 1" << std::setw(12) << "Timing 2" 
                  << std::setw(12) << "Timing 3" << std::setw(12) << "Timing 4" << "\n";
        std::cout << std::string(63, '-') << "\n";
        
        for (size_t i = 0; i < flights.size(); ++i) {
            std::cout << i + 1 << ". " << std::left << std::setw(12) << flights[i].destination;
            for (const auto& t : flights[i].timings) std::cout << std::setw(12) << t;
            std::cout << "\n";
        }
    }

    void bookFlight(User& user) {
        while (true) {
            clearScreen();
            std::cout << "Select flight type:\n1. Domestic\n2. International\n3. Back\nChoice: ";
            int type;
            if (!(std::cin >> type) || type < 1 || type > 3) { flushInput(); continue; }
            if (type == 3) return;
            
            bool isDom = (type == 1);
            std::cout << "\n";
            displayFlights(isDom);
            
            std::cout << "\nSelect a flight destination (1-5): ";
            int fIndex;
            if (!(std::cin >> fIndex) || fIndex < 1 || fIndex > 5) {
                std::cout << "Invalid selection.\n"; flushInput(); sleepMs(1000); continue;
            }
            
            std::cout << "Select a timing (1-4): ";
            int tIndex;
            if (!(std::cin >> tIndex) || tIndex < 1 || tIndex > 4) {
                std::cout << "Invalid timing.\n"; flushInput(); sleepMs(1000); continue;
            }
            
            const Flight& flight = isDom ? domesticFlights[fIndex - 1] : internationalFlights[fIndex - 1];
            std::cout << "Loading. Please wait...\n";
            sleepMs(1000);
            processBooking(user, flight, tIndex - 1);
            return;
        }
    }
};

// --- APP FLOW (CONTROLLERS) ---
void signUp() {
    User user;
    clearScreen();
    std::cout << "--- SIGN UP ---\n";
    
    while (true) {
        std::cout << "Enter a unique Username: ";
        std::cin >> user.username;
        if (User::isUsernameUnique(user.username)) break;
        std::cout << "Username already exists.\n";
    }
    
    flushInput();
    std::cout << "Enter your Name (alphabets only): ";
    while (true) {
        std::getline(std::cin, user.name);
        bool valid = true;
        for (char c : user.name) {
            if (!std::isalpha(c) && c != ' ') { valid = false; break; }
        }
        if (valid && !user.name.empty()) break;
        std::cout << "Invalid name. Please enter only alphabets: ";
    }
    
    std::cout << "Enter your Age (5-79): ";
    while (!(std::cin >> user.age) || user.age < 5 || user.age > 79) {
        std::cout << "Invalid age. Enter a number between 5 and 79: ";
        flushInput();
    }
    
    flushInput();
    std::cout << "Enter your Gender (Male/Female): ";
    while (true) {
        std::getline(std::cin, user.gender);
        std::string lower = user.gender;
        std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
        if (lower == "male" || lower == "female") {
            user.gender = (lower == "male") ? "Male" : "Female";
            break;
        }
        std::cout << "Invalid gender. Please enter 'Male' or 'Female': ";
    }
    
    std::cout << "Enter your CNIC number (XXXXX-XXXXXXX-X): ";
    while (true) {
        std::cin >> user.cnic;
        if (user.cnic.length() == 15 && user.cnic[5] == '-' && user.cnic[13] == '-') break;
        std::cout << "Invalid CNIC format. Follow XXXXX-XXXXXXX-X: ";
    }
    
    std::cout << "Enter your Phone Number (0333-XXXXXXX): ";
    while (true) {
        std::cin >> user.phoneNo;
        if (user.phoneNo.length() == 12 && user.phoneNo[4] == '-') break;
        std::cout << "Invalid format. Follow 0333-XXXXXXX: ";
    }
    
    flushInput();
    std::cout << "Enter a Password: ";
    std::getline(std::cin, user.password);
    
    std::cout << "Enter your initial Bank Balance: ";
    while (!(std::cin >> user.bankBalance) || user.bankBalance < 0) {
        std::cout << "Invalid balance. Enter a non-negative number: ";
        flushInput();
    }
    
    std::cout << "Are you from any of the following professions?\n";
    std::cout << "1. Army Official\n2. Judiciary Person\n3. Bureaucrat\n4. Politician\n5. Staff Member\n6. None of them\nChoice: ";
    int prof;
    if (!(std::cin >> prof)) { flushInput(); prof = 6; }
    user.specialProtocol = (prof >= 1 && prof <= 5);
    
    user.saveToFile();
    
    // Add logic to save inside general username db
    std::ofstream usernamesFile("usernames.txt", std::ios::app);
    if(usernamesFile.is_open()) usernamesFile << user.username << "\n";
    
    std::cout << "\nAccount created successfully! Press Enter to continue...";
    flushInput(); std::cin.get();
}

bool login(User& loggedInUser) {
    clearScreen();
    std::cout << "--- LOG IN ---\n";
    std::string inputUsername, inputPassword;
    
    std::cout << "Enter your Username: ";
    std::cin >> inputUsername;
    
    User tempUser;
    if (!User::loadFromFile(inputUsername, tempUser)) {
        std::cout << "Error: Username not found.\nPress Enter to continue...";
        flushInput(); std::cin.get();
        return false;
    }
    
    std::cout << "Enter your Password: ";
    std::cin >> inputPassword;
    
    if (tempUser.password == inputPassword) {
        loggedInUser = tempUser;
        loggedInUser.fileOpenCount++;
        loggedInUser.saveToFile();
        std::cout << "Login successful! Press Enter to continue...";
        flushInput(); std::cin.get();
        return true;
    } else {
        std::cout << "Error: Invalid credentials.\nPress Enter to continue...";
        flushInput(); std::cin.get();
        return false;
    }
}

void flightMenu(User& user) {
    AirlineBookingSystem abs;
    while (true) {
        clearScreen();
        std::cout << "\nWelcome, " << user.name << "! Select an option:\n";
        std::cout << "1. Book a Flight\n";
        std::cout << "2. View Flight Menu\n";
        std::cout << "3. Check Your Balance\n";
        std::cout << "4. Exit Booking System\n";
        std::cout << "Choice: ";
        
        int choice;
        if (!(std::cin >> choice)) { flushInput(); continue; }
        
        if (choice == 1) {
            abs.bookFlight(user);
        } else if (choice == 2) {
            while (true) {
                clearScreen();
                std::cout << "1. View Domestic Flights\n2. View International Flights\n3. Back\nChoice: ";
                int sub;
                if (!(std::cin >> sub)) { flushInput(); continue; }
                if (sub == 1) { abs.displayFlights(true); std::cout << "Press Enter..."; flushInput(); std::cin.get(); }
                else if (sub == 2) { abs.displayFlights(false); std::cout << "Press Enter..."; flushInput(); std::cin.get(); }
                else break;
            }
        } else if (choice == 3) {
            user.balanceCheckCount++;
            user.saveToFile();
            std::cout << "Current bank balance: $" << std::fixed << std::setprecision(2) << user.bankBalance << "\n";
            std::cout << "Press Enter to continue...";
            flushInput(); std::cin.get();
        } else if (choice == 4) {
            break;
        }
    }
}

// --- MAIN RUNNER ---
int main() {
    clearScreen();
    std::cout << "\t\t\t\tAerius - Your Wings to Seamless Travel.\t\t\t\t\n";
    std::cout << "Press Enter to continue...";
    std::cin.get();
    
    clearScreen();
    std::cout << "Loading... Please wait.\n";
    sleepMs(1500);
    
    while (true) {
        clearScreen();
        std::cout << "Welcome to our App - Make Your Plans Practical\n";
        std::cout << "1. SIGN-UP\n";
        std::cout << "2. LOG-IN\n";
        std::cout << "3. Exit\n";
        std::cout << "Enter your choice (1, 2, or 3): ";
        
        int choice;
        if (!(std::cin >> choice)) {
            flushInput();
            continue;
        }
        
        if (choice == 1) {
            signUp();
        } else if (choice == 2) {
            User user;
            if (login(user)) flightMenu(user);
        } else if (choice == 3) {
            std::cout << "Exiting the program. Safe travels!\n";
            break;
        }
    }
    return 0;
}