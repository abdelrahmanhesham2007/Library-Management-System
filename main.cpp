/**
 * @file   main.cpp
 * @brief  Library Management System – interactive CLI entry point.
 *
 * Provides a full menu-driven interface for managing books, members,
 * borrowing / returns, reservations, and a statistics dashboard.
 *
 * Build:  cmake -B build && cmake --build build
 * Run:    ./build/LibraryMS
 */

#include "Library.h"
#include "Book.h"
#include "Member.h"

#include <iostream>
#include <limits>
#include <string>
#include <sstream>
#include <algorithm>
#include <cctype>

// ─────────────────────────────────────────────────────────────────────────────
//  Utility helpers
// ─────────────────────────────────────────────────────────────────────────────

static void clearInput() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

static std::string getLine(const std::string& prompt) {
    std::cout << prompt;
    std::string s;
    std::getline(std::cin, s);
    // Trim leading/trailing whitespace
    auto start = s.find_first_not_of(" \t\r\n");
    auto end   = s.find_last_not_of(" \t\r\n");
    return (start == std::string::npos) ? "" : s.substr(start, end - start + 1);
}

static int getInt(const std::string& prompt, int lo = 0, int hi = 999999) {
    while (true) {
        std::cout << prompt;
        int v;
        if (std::cin >> v && v >= lo && v <= hi) {
            clearInput();
            return v;
        }
        std::cerr << "  Please enter an integer between " << lo << " and " << hi << ".\n";
        clearInput();
    }
}

static void pressEnter() {
    std::cout << "\n  Press Enter to continue...";
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

static void printHeader(const std::string& title) {
    const int W = 60;
    std::cout << "\n" << std::string(W, '=') << "\n";
    int pad = static_cast<int>((W - title.size()) / 2);
    std::cout << std::string(pad > 0 ? pad : 0, ' ') << title << "\n";
    std::cout << std::string(W, '=') << "\n";
}

// ─────────────────────────────────────────────────────────────────────────────
//  ID generators (simple counters prefixed by type)
// ─────────────────────────────────────────────────────────────────────────────

static int bookCounter   = 1000;
static int memberCounter = 2000;

static std::string nextBookId()   { return "B" + std::to_string(++bookCounter); }
static std::string nextMemberId() { return "M" + std::to_string(++memberCounter); }

// ─────────────────────────────────────────────────────────────────────────────
//  Validation helpers
// ─────────────────────────────────────────────────────────────────────────────

static bool isValidEmail(const std::string& email) {
    auto at = email.find('@');
    auto dot = email.rfind('.');
    return at != std::string::npos && dot != std::string::npos
           && dot > at + 1 && dot < email.size() - 1;
}

static bool isValidIsbn(const std::string& isbn) {
    // Accept 10 or 13 digit ISBNs (digits only, dashes stripped)
    std::string digits;
    for (char c : isbn) if (std::isdigit(c)) digits += c;
    return digits.size() == 10 || digits.size() == 13;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Sub-menus
// ─────────────────────────────────────────────────────────────────────────────

// ── Book sub-menu ─────────────────────────────────────────────────────────────

static void menuAddBook(Library& lib) {
    printHeader("Add New Book");

    std::string id = nextBookId();
    std::cout << "  Auto-assigned ID: " << id << "\n\n";

    std::string title, author, isbn, genre;
    int copies = 1;

    while ((title = getLine("  Title  : ")).empty())
        std::cerr << "  Title cannot be empty.\n";

    while ((author = getLine("  Author : ")).empty())
        std::cerr << "  Author cannot be empty.\n";

    while (true) {
        isbn = getLine("  ISBN   : ");
        if (isValidIsbn(isbn)) break;
        std::cerr << "  Invalid ISBN (must be 10 or 13 digits).\n";
    }

    while ((genre = getLine("  Genre  : ")).empty())
        std::cerr << "  Genre cannot be empty.\n";

    copies = getInt("  Copies : ", 1, 100);

    try {
        lib.addBook(Book(id, title, author, isbn, genre, copies));
    } catch (const std::exception& e) {
        std::cerr << "[ERROR] " << e.what() << "\n";
    }
}

static void menuRemoveBook(Library& lib) {
    printHeader("Remove Book");
    std::string id = getLine("  Book ID to remove: ");
    lib.removeBook(id);
}

static void menuSearchBook(Library& lib) {
    printHeader("Search Books");
    std::cout << "  1. By ID\n"
              << "  2. By Title\n"
              << "  3. By Author\n"
              << "  4. By Genre\n";
    int choice = getInt("  Choice: ", 1, 4);

    if (choice == 1) {
        std::string id = getLine("  Book ID: ");
        auto opt = lib.findBookById(id);
        if (opt) opt->get().displayDetailed();
        else std::cout << "  Book not found.\n";
    } else {
        std::string kw = getLine("  Keyword: ");
        std::vector<std::reference_wrapper<Book>> results;
        if (choice == 2)      results = lib.searchBookByTitle(kw);
        else if (choice == 3) results = lib.searchBookByAuthor(kw);
        else                  results = lib.searchBookByGenre(kw);

        if (results.empty()) { std::cout << "  No matches found.\n"; return; }
        std::cout << "  Found " << results.size() << " result(s):\n";
        for (auto& r : results) r.get().displayDetailed();
    }
}

static void menuUpdateBook(Library& lib) {
    printHeader("Update Book");
    std::string id = getLine("  Book ID to update: ");
    auto opt = lib.findBookById(id);
    if (!opt) { std::cout << "  Book not found.\n"; return; }
    opt->get().displayDetailed();

    std::cout << "  Fields: title, author, isbn, genre, copies\n";
    std::string field = getLine("  Field to update: ");
    std::string value = getLine("  New value      : ");
    lib.updateBook(id, field, value);
}

static void bookMenu(Library& lib) {
    bool running = true;
    while (running) {
        printHeader("Book Management");
        std::cout << "  1. Add Book\n"
                  << "  2. Remove Book\n"
                  << "  3. Search Book\n"
                  << "  4. Update Book\n"
                  << "  5. Display All Books\n"
                  << "  6. Display Available Books\n"
                  << "  0. Back\n";
        int ch = getInt("  Choice: ", 0, 6);
        switch (ch) {
            case 1: menuAddBook(lib);         break;
            case 2: menuRemoveBook(lib);      break;
            case 3: menuSearchBook(lib);      break;
            case 4: menuUpdateBook(lib);      break;
            case 5: lib.displayAllBooks();    break;
            case 6: lib.displayAvailableBooks(); break;
            case 0: running = false;          break;
        }
        if (running) pressEnter();
    }
}

// ── Member sub-menu ───────────────────────────────────────────────────────────

static void menuAddMember(Library& lib) {
    printHeader("Register New Member");

    std::string id = nextMemberId();
    std::cout << "  Auto-assigned ID: " << id << "\n\n";

    std::string name, email, phone, type;

    while ((name = getLine("  Name  : ")).empty())
        std::cerr << "  Name cannot be empty.\n";

    while (true) {
        email = getLine("  Email : ");
        if (isValidEmail(email)) break;
        std::cerr << "  Invalid email address.\n";
    }

    phone = getLine("  Phone : ");

    std::cout << "  Membership types: Standard, Premium, Student\n";
    while (true) {
        type = getLine("  Type  : ");
        if (type == "Standard" || type == "Premium" || type == "Student") break;
        std::cerr << "  Please enter Standard, Premium, or Student.\n";
    }

    lib.addMember(Member(id, name, email, phone, type));
}

static void menuRemoveMember(Library& lib) {
    printHeader("Remove Member");
    std::string id = getLine("  Member ID to remove: ");
    lib.removeMember(id);
}

static void menuSearchMember(Library& lib) {
    printHeader("Search Members");
    std::cout << "  1. By ID\n"
              << "  2. By Name\n";
    int choice = getInt("  Choice: ", 1, 2);
    if (choice == 1) {
        std::string id = getLine("  Member ID: ");
        auto opt = lib.findMemberById(id);
        if (opt) opt->get().displayDetailed();
        else std::cout << "  Member not found.\n";
    } else {
        std::string kw = getLine("  Name keyword: ");
        auto results = lib.searchMemberByName(kw);
        if (results.empty()) { std::cout << "  No matches.\n"; return; }
        for (auto& r : results) r.get().displayDetailed();
    }
}

static void menuUpdateMember(Library& lib) {
    printHeader("Update Member");
    std::string id = getLine("  Member ID to update: ");
    auto opt = lib.findMemberById(id);
    if (!opt) { std::cout << "  Member not found.\n"; return; }
    opt->get().displayDetailed();

    std::cout << "  Fields: name, email, phone, type\n";
    std::string field = getLine("  Field to update: ");
    std::string value = getLine("  New value      : ");
    lib.updateMember(id, field, value);
}

static void memberMenu(Library& lib) {
    bool running = true;
    while (running) {
        printHeader("Member Management");
        std::cout << "  1. Register Member\n"
                  << "  2. Remove Member\n"
                  << "  3. Search Member\n"
                  << "  4. Update Member\n"
                  << "  5. Display All Members\n"
                  << "  0. Back\n";
        int ch = getInt("  Choice: ", 0, 5);
        switch (ch) {
            case 1: menuAddMember(lib);      break;
            case 2: menuRemoveMember(lib);   break;
            case 3: menuSearchMember(lib);   break;
            case 4: menuUpdateMember(lib);   break;
            case 5: lib.displayAllMembers(); break;
            case 0: running = false;         break;
        }
        if (running) pressEnter();
    }
}

// ── Borrowing sub-menu ────────────────────────────────────────────────────────

static void borrowMenu(Library& lib) {
    bool running = true;
    while (running) {
        printHeader("Borrowing System");
        std::cout << "  1. Borrow Book\n"
                  << "  2. Return Book\n"
                  << "  0. Back\n";
        int ch = getInt("  Choice: ", 0, 2);
        if (ch == 0) { running = false; break; }

        std::string mid = getLine("  Member ID : ");
        std::string bid = getLine("  Book ID   : ");
        if (ch == 1) lib.borrowBook(mid, bid);
        else         lib.returnBook(mid, bid);
        pressEnter();
    }
}

// ── Reservation sub-menu ──────────────────────────────────────────────────────

static void reservationMenu(Library& lib) {
    bool running = true;
    while (running) {
        printHeader("Reservation System");
        std::cout << "  1. Reserve Book\n"
                  << "  2. Cancel Reservation\n"
                  << "  3. View Reservations for Book\n"
                  << "  0. Back\n";
        int ch = getInt("  Choice: ", 0, 3);
        switch (ch) {
            case 0: running = false; break;
            case 1: {
                std::string mid = getLine("  Member ID : ");
                std::string bid = getLine("  Book ID   : ");
                lib.reserveBook(mid, bid);
                pressEnter(); break;
            }
            case 2: {
                std::string mid = getLine("  Member ID : ");
                std::string bid = getLine("  Book ID   : ");
                lib.cancelReservation(mid, bid);
                pressEnter(); break;
            }
            case 3: {
                std::string bid = getLine("  Book ID   : ");
                lib.displayReservations(bid);
                pressEnter(); break;
            }
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Seed data (runs only when no saved data exists)
// ─────────────────────────────────────────────────────────────────────────────

static void seedDemoData(Library& lib) {
    // Only seed if both collections are empty
    // (checked by attempting a non-existent lookup)
    if (lib.findBookById("B1001")) return; // already seeded

    lib.addBook({"B1001","Clean Code","Robert C. Martin","9780132350884","Technology",3});
    lib.addBook({"B1002","The Pragmatic Programmer","David Thomas","9780201616224","Technology",2});
    lib.addBook({"B1003","Design Patterns","Gang of Four","9780201633610","Technology",2});
    lib.addBook({"B1004","The Great Gatsby","F. Scott Fitzgerald","9780743273565","Fiction",4});
    lib.addBook({"B1005","Dune","Frank Herbert","9780441013593","Sci-Fi",3});

    lib.addMember({"M2001","Alice Johnson","alice@example.com","555-0101","Premium"});
    lib.addMember({"M2002","Bob Smith","bob@example.com","555-0102","Standard"});
    lib.addMember({"M2003","Carol Davis","carol@example.com","555-0103","Student"});

    bookCounter   = 1005;
    memberCounter = 2003;

    std::cout << "[INFO] Demo data loaded.\n";
}

// ─────────────────────────────────────────────────────────────────────────────
//  Main
// ─────────────────────────────────────────────────────────────────────────────

int main() {
    try {
        Library lib("City Central Library");
        seedDemoData(lib);

        bool running = true;
        while (running) {
            printHeader("🏛  LIBRARY MANAGEMENT SYSTEM");
            std::cout << "  Library: " << lib.getName() << "\n\n"
                      << "  1. Book Management\n"
                      << "  2. Member Management\n"
                      << "  3. Borrowing System\n"
                      << "  4. Reservation System\n"
                      << "  5. Statistics Dashboard\n"
                      << "  6. Recent Activity\n"
                      << "  7. Save Data\n"
                      << "  0. Exit\n";

            int ch = getInt("  Choice: ", 0, 7);
            switch (ch) {
                case 1: bookMenu(lib);                    break;
                case 2: memberMenu(lib);                  break;
                case 3: borrowMenu(lib);                  break;
                case 4: reservationMenu(lib);             break;
                case 5: lib.displayStatistics(); pressEnter(); break;
                case 6: lib.displayRecentActivity(15); pressEnter(); break;
                case 7:
                    lib.saveData();
                    std::cout << "[OK] Data saved.\n";
                    pressEnter();
                    break;
                case 0:
                    std::cout << "\n  Goodbye! Data saved automatically.\n\n";
                    running = false;
                    break;
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "\n[FATAL] " << e.what() << "\n";
        return 1;
    }
    return 0;
}
