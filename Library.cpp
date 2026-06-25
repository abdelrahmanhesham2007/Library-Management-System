#include "Library.h"

#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <algorithm>
#include <filesystem>

namespace fs = std::filesystem;

// ─────────────────────────────────────────────────────────────────────────────
//  Construction / Persistence
// ─────────────────────────────────────────────────────────────────────────────

Library::Library(std::string name, std::string booksFile, std::string membersFile)
    : name_(std::move(name))
    , booksFile_(std::move(booksFile))
    , membersFile_(std::move(membersFile))
{
    // Ensure the data directory exists
    fs::create_directories("data");
    loadData();
}

Library::~Library() {
    try { saveData(); }
    catch (...) { /* swallow in destructor */ }
}

void Library::loadData() {
    // ── Load books ────────────────────────────────────────────────────────────
    if (std::ifstream bFile(booksFile_); bFile.is_open()) {
        std::string line;
        int lineNum = 0;
        while (std::getline(bFile, line)) {
            ++lineNum;
            if (line.empty() || line[0] == '#') continue;
            try {
                Book b = Book::deserialise(line);
                books_.emplace(b.getId(), std::move(b));
            } catch (const std::exception& e) {
                std::cerr << "[WARN] Skipping malformed book on line "
                          << lineNum << ": " << e.what() << "\n";
            }
        }
        std::cout << "[INFO] Loaded " << books_.size() << " book(s) from '"
                  << booksFile_ << "'.\n";
    } else {
        std::cout << "[INFO] Books file not found – starting fresh.\n";
    }

    // ── Load members ──────────────────────────────────────────────────────────
    if (std::ifstream mFile(membersFile_); mFile.is_open()) {
        std::string line;
        int lineNum = 0;
        while (std::getline(mFile, line)) {
            ++lineNum;
            if (line.empty() || line[0] == '#') continue;
            try {
                Member m = Member::deserialise(line);
                members_.emplace(m.getId(), std::move(m));
            } catch (const std::exception& e) {
                std::cerr << "[WARN] Skipping malformed member on line "
                          << lineNum << ": " << e.what() << "\n";
            }
        }
        std::cout << "[INFO] Loaded " << members_.size() << " member(s) from '"
                  << membersFile_ << "'.\n";
    } else {
        std::cout << "[INFO] Members file not found – starting fresh.\n";
    }
}

void Library::saveData() const {
    // ── Save books ────────────────────────────────────────────────────────────
    if (std::ofstream bFile(booksFile_); bFile.is_open()) {
        bFile << "# Library Management System – Books Data\n";
        for (const auto& [id, book] : books_)
            bFile << book.serialise() << "\n";
    } else {
        throw std::runtime_error("Cannot open '" + booksFile_ + "' for writing.");
    }

    // ── Save members ──────────────────────────────────────────────────────────
    if (std::ofstream mFile(membersFile_); mFile.is_open()) {
        mFile << "# Library Management System – Members Data\n";
        for (const auto& [id, member] : members_)
            mFile << member.serialise() << "\n";
    } else {
        throw std::runtime_error("Cannot open '" + membersFile_ + "' for writing.");
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Book Management
// ─────────────────────────────────────────────────────────────────────────────

bool Library::addBook(const Book& book) {
    if (books_.count(book.getId())) {
        std::cerr << "[ERROR] Book with ID '" << book.getId() << "' already exists.\n";
        return false;
    }
    books_.emplace(book.getId(), book);
    logActivity("Added book: [" + book.getId() + "] " + book.getTitle());
    std::cout << "[OK] Book '" << book.getTitle() << "' added successfully.\n";
    return true;
}

bool Library::removeBook(const std::string& bookId) {
    auto it = books_.find(bookId);
    if (it == books_.end()) {
        std::cerr << "[ERROR] Book '" << bookId << "' not found.\n";
        return false;
    }
    if (it->second.getAvailableCopies() < it->second.getTotalCopies()) {
        std::cerr << "[ERROR] Cannot remove '" << bookId
                  << "' – some copies are currently borrowed.\n";
        return false;
    }
    logActivity("Removed book: [" + bookId + "] " + it->second.getTitle());
    books_.erase(it);
    reservations_.erase(bookId);
    std::cout << "[OK] Book removed.\n";
    return true;
}

bool Library::updateBook(const std::string& bookId,
                         const std::string& field,
                         const std::string& value) {
    auto it = books_.find(bookId);
    if (it == books_.end()) {
        std::cerr << "[ERROR] Book '" << bookId << "' not found.\n";
        return false;
    }
    Book& b = it->second;
    if (field == "title")  { b.setTitle(value);  }
    else if (field == "author") { b.setAuthor(value); }
    else if (field == "isbn")   { b.setIsbn(value);   }
    else if (field == "genre")  { b.setGenre(value);  }
    else if (field == "copies") {
        try { b.setTotalCopies(std::stoi(value)); }
        catch (...) {
            std::cerr << "[ERROR] Invalid copies value.\n";
            return false;
        }
    } else {
        std::cerr << "[ERROR] Unknown field '" << field << "'.\n";
        return false;
    }
    logActivity("Updated book [" + bookId + "] field=" + field);
    std::cout << "[OK] Book updated.\n";
    return true;
}

std::optional<std::reference_wrapper<Book>>
Library::findBookById(const std::string& bookId) {
    auto it = books_.find(bookId);
    if (it == books_.end()) return std::nullopt;
    return std::ref(it->second);
}

std::vector<std::reference_wrapper<Book>>
Library::searchBookByTitle(const std::string& keyword) const {
    std::vector<std::reference_wrapper<Book>> results;
    std::string kw = keyword;
    std::transform(kw.begin(), kw.end(), kw.begin(), ::tolower);
    for (auto& [id, book] : books_) {
        std::string t = book.getTitle();
        std::transform(t.begin(), t.end(), t.begin(), ::tolower);
        if (t.find(kw) != std::string::npos)
            results.push_back(std::ref(const_cast<Book&>(book)));
    }
    return results;
}

std::vector<std::reference_wrapper<Book>>
Library::searchBookByAuthor(const std::string& keyword) const {
    std::vector<std::reference_wrapper<Book>> results;
    std::string kw = keyword;
    std::transform(kw.begin(), kw.end(), kw.begin(), ::tolower);
    for (auto& [id, book] : books_) {
        std::string a = book.getAuthor();
        std::transform(a.begin(), a.end(), a.begin(), ::tolower);
        if (a.find(kw) != std::string::npos)
            results.push_back(std::ref(const_cast<Book&>(book)));
    }
    return results;
}

std::vector<std::reference_wrapper<Book>>
Library::searchBookByGenre(const std::string& genre) const {
    std::vector<std::reference_wrapper<Book>> results;
    std::string kw = genre;
    std::transform(kw.begin(), kw.end(), kw.begin(), ::tolower);
    for (auto& [id, book] : books_) {
        std::string g = book.getGenre();
        std::transform(g.begin(), g.end(), g.begin(), ::tolower);
        if (g.find(kw) != std::string::npos)
            results.push_back(std::ref(const_cast<Book&>(book)));
    }
    return results;
}

void Library::displayAllBooks() const {
    if (books_.empty()) { std::cout << "  No books in the library.\n"; return; }
    std::cout << "\n" << std::string(90, '=') << "\n"
              << std::left
              << std::setw(10) << "ID"
              << std::setw(35) << "Title"
              << std::setw(25) << "Author"
              << std::setw(15) << "Genre"
              << "Avail/Total\n"
              << std::string(90, '-') << "\n";
    for (const auto& [id, book] : books_) book.display();
    std::cout << std::string(90, '=') << "\n";
}

void Library::displayAvailableBooks() const {
    bool found = false;
    std::cout << "\n" << std::string(90, '=') << "\n"
              << std::left
              << std::setw(10) << "ID"
              << std::setw(35) << "Title"
              << std::setw(25) << "Author"
              << std::setw(15) << "Genre"
              << "Avail/Total\n"
              << std::string(90, '-') << "\n";
    for (const auto& [id, book] : books_) {
        if (book.isAvailable()) { book.display(); found = true; }
    }
    if (!found) std::cout << "  No books currently available.\n";
    std::cout << std::string(90, '=') << "\n";
}

// ─────────────────────────────────────────────────────────────────────────────
//  Member Management
// ─────────────────────────────────────────────────────────────────────────────

bool Library::addMember(const Member& member) {
    if (members_.count(member.getId())) {
        std::cerr << "[ERROR] Member with ID '" << member.getId() << "' already exists.\n";
        return false;
    }
    members_.emplace(member.getId(), member);
    logActivity("Registered member: [" + member.getId() + "] " + member.getName());
    std::cout << "[OK] Member '" << member.getName() << "' registered.\n";
    return true;
}

bool Library::removeMember(const std::string& memberId) {
    auto it = members_.find(memberId);
    if (it == members_.end()) {
        std::cerr << "[ERROR] Member '" << memberId << "' not found.\n";
        return false;
    }
    if (!it->second.getCurrentBorrows().empty()) {
        std::cerr << "[ERROR] Member has unreturned books – cannot remove.\n";
        return false;
    }
    logActivity("Removed member: [" + memberId + "] " + it->second.getName());
    members_.erase(it);
    std::cout << "[OK] Member removed.\n";
    return true;
}

bool Library::updateMember(const std::string& memberId,
                           const std::string& field,
                           const std::string& value) {
    auto it = members_.find(memberId);
    if (it == members_.end()) {
        std::cerr << "[ERROR] Member '" << memberId << "' not found.\n";
        return false;
    }
    Member& m = it->second;
    if (field == "name")       { m.setName(value);           }
    else if (field == "email") { m.setEmail(value);          }
    else if (field == "phone") { m.setPhone(value);          }
    else if (field == "type")  { m.setMembershipType(value); }
    else {
        std::cerr << "[ERROR] Unknown field '" << field << "'.\n";
        return false;
    }
    logActivity("Updated member [" + memberId + "] field=" + field);
    std::cout << "[OK] Member updated.\n";
    return true;
}

std::optional<std::reference_wrapper<Member>>
Library::findMemberById(const std::string& memberId) {
    auto it = members_.find(memberId);
    if (it == members_.end()) return std::nullopt;
    return std::ref(it->second);
}

std::vector<std::reference_wrapper<Member>>
Library::searchMemberByName(const std::string& keyword) const {
    std::vector<std::reference_wrapper<Member>> results;
    std::string kw = keyword;
    std::transform(kw.begin(), kw.end(), kw.begin(), ::tolower);
    for (auto& [id, member] : members_) {
        std::string n = member.getName();
        std::transform(n.begin(), n.end(), n.begin(), ::tolower);
        if (n.find(kw) != std::string::npos)
            results.push_back(std::ref(const_cast<Member&>(member)));
    }
    return results;
}

void Library::displayAllMembers() const {
    if (members_.empty()) { std::cout << "  No registered members.\n"; return; }
    std::cout << "\n" << std::string(90, '=') << "\n"
              << std::left
              << std::setw(10) << "ID"
              << std::setw(25) << "Name"
              << std::setw(30) << "Email"
              << std::setw(15) << "Type"
              << "Borrowed\n"
              << std::string(90, '-') << "\n";
    for (const auto& [id, member] : members_) member.display();
    std::cout << std::string(90, '=') << "\n";
}

// ─────────────────────────────────────────────────────────────────────────────
//  Borrowing System
// ─────────────────────────────────────────────────────────────────────────────

bool Library::borrowBook(const std::string& memberId, const std::string& bookId) {
    auto mIt = members_.find(memberId);
    if (mIt == members_.end()) {
        std::cerr << "[ERROR] Member '" << memberId << "' not found.\n";
        return false;
    }
    auto bIt = books_.find(bookId);
    if (bIt == books_.end()) {
        std::cerr << "[ERROR] Book '" << bookId << "' not found.\n";
        return false;
    }
    Member& member = mIt->second;
    Book&   book   = bIt->second;

    if (member.hasBorrowed(bookId)) {
        std::cerr << "[ERROR] Member already has a copy of this book.\n";
        return false;
    }
    if (!member.canBorrow()) {
        std::cerr << "[ERROR] Member has reached the borrow limit ("
                  << Member::MAX_BORROW_LIMIT << ").\n";
        return false;
    }
    if (!book.isAvailable()) {
        std::cerr << "[INFO] No copies available. Consider reserving the book.\n";
        return false;
    }

    book.checkOut(memberId);
    member.addBorrow(bookId);
    logActivity("Borrow: Member [" + memberId + "] borrowed Book [" + bookId + "] \""
                + book.getTitle() + "\"");
    std::cout << "[OK] '" << member.getName() << "' borrowed '"
              << book.getTitle() << "'.\n";
    return true;
}

bool Library::returnBook(const std::string& memberId, const std::string& bookId) {
    auto mIt = members_.find(memberId);
    if (mIt == members_.end()) {
        std::cerr << "[ERROR] Member '" << memberId << "' not found.\n";
        return false;
    }
    auto bIt = books_.find(bookId);
    if (bIt == books_.end()) {
        std::cerr << "[ERROR] Book '" << bookId << "' not found.\n";
        return false;
    }
    Member& member = mIt->second;
    Book&   book   = bIt->second;

    if (!member.hasBorrowed(bookId)) {
        std::cerr << "[ERROR] Member does not have this book checked out.\n";
        return false;
    }

    member.returnBook(bookId);
    book.checkIn(memberId);
    logActivity("Return: Member [" + memberId + "] returned Book [" + bookId + "] \""
                + book.getTitle() + "\"");
    std::cout << "[OK] '" << member.getName() << "' returned '"
              << book.getTitle() << "'.\n";

    // Fulfill any pending reservation
    processNextReservation(bookId);
    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Reservation System
// ─────────────────────────────────────────────────────────────────────────────

bool Library::reserveBook(const std::string& memberId, const std::string& bookId) {
    if (!members_.count(memberId)) {
        std::cerr << "[ERROR] Member '" << memberId << "' not found.\n";
        return false;
    }
    if (!books_.count(bookId)) {
        std::cerr << "[ERROR] Book '" << bookId << "' not found.\n";
        return false;
    }

    auto& q = reservations_[bookId];
    // Duplicate reservation check
    std::queue<std::string> tmp = q;
    while (!tmp.empty()) {
        if (tmp.front() == memberId) {
            std::cerr << "[ERROR] Member already has a reservation for this book.\n";
            return false;
        }
        tmp.pop();
    }

    q.push(memberId);
    logActivity("Reservation: Member [" + memberId + "] reserved Book [" + bookId + "]");
    std::cout << "[OK] Reservation added. Position in queue: " << q.size() << ".\n";
    return true;
}

bool Library::cancelReservation(const std::string& memberId, const std::string& bookId) {
    auto it = reservations_.find(bookId);
    if (it == reservations_.end() || it->second.empty()) {
        std::cerr << "[ERROR] No reservations found for book '" << bookId << "'.\n";
        return false;
    }

    std::queue<std::string>& q = it->second;
    std::queue<std::string>  newQ;
    bool found = false;
    while (!q.empty()) {
        if (q.front() == memberId && !found) { found = true; }
        else newQ.push(q.front());
        q.pop();
    }
    if (!found) {
        std::cerr << "[ERROR] Member '" << memberId << "' has no reservation for '"
                  << bookId << "'.\n";
        return false;
    }
    it->second = newQ;
    logActivity("Cancelled reservation: Member [" + memberId + "] for Book [" + bookId + "]");
    std::cout << "[OK] Reservation cancelled.\n";
    return true;
}

void Library::displayReservations(const std::string& bookId) const {
    auto it = reservations_.find(bookId);
    if (it == reservations_.end() || it->second.empty()) {
        std::cout << "  No reservations for book '" << bookId << "'.\n";
        return;
    }
    std::cout << "\n  Reservation queue for [" << bookId << "]:\n";
    std::queue<std::string> tmp = it->second;
    int pos = 1;
    while (!tmp.empty()) {
        const std::string& mid = tmp.front();
        std::string name = "(unknown)";
        if (auto mIt = members_.find(mid); mIt != members_.end())
            name = mIt->second.getName();
        std::cout << "    " << pos++ << ". [" << mid << "] " << name << "\n";
        tmp.pop();
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Statistics Dashboard
// ─────────────────────────────────────────────────────────────────────────────

void Library::displayStatistics() const {
    // Compute derived stats
    int totalCopies     = 0;
    int availableCopies = 0;
    int totalBorrows    = 0;
    std::string mostBorrowedId;
    int  maxBorrows = 0;

    for (const auto& [id, book] : books_) {
        totalCopies     += book.getTotalCopies();
        availableCopies += book.getAvailableCopies();
        totalBorrows    += book.getTotalBorrowCount();
        if (book.getTotalBorrowCount() > maxBorrows) {
            maxBorrows     = book.getTotalBorrowCount();
            mostBorrowedId = id;
        }
    }

    int activeBorrowers = 0;
    int totalMemberBorrows = 0;
    for (const auto& [id, member] : members_) {
        if (!member.getCurrentBorrows().empty()) ++activeBorrowers;
        totalMemberBorrows += member.getTotalBorrowCount();
    }

    int totalReservations = 0;
    for (const auto& [bid, q] : reservations_)
        totalReservations += static_cast<int>(q.size());

    const std::string BOLD  = "\033[1m";
    const std::string RESET = "\033[0m";
    const std::string CYAN  = "\033[36m";
    const std::string sep   = std::string(50, '=');

    std::cout << "\n" << sep << "\n"
              << BOLD << CYAN << "  📊  LIBRARY STATISTICS DASHBOARD" << RESET << "\n"
              << sep << "\n\n"

              << "  📚  COLLECTION\n"
              << "  ├─ Unique Titles     : " << books_.size()  << "\n"
              << "  ├─ Total Copies      : " << totalCopies    << "\n"
              << "  └─ Available Copies  : " << availableCopies
                   << " (" << (totalCopies ? (availableCopies * 100 / totalCopies) : 0)
                   << "% free)\n\n"

              << "  👥  MEMBERS\n"
              << "  ├─ Registered        : " << members_.size() << "\n"
              << "  ├─ Active Borrowers  : " << activeBorrowers  << "\n"
              << "  └─ Pending Reservations: " << totalReservations << "\n\n"

              << "  🔄  BORROWING\n"
              << "  ├─ Total Borrow Events : " << totalBorrows << "\n"
              << "  ├─ Books In Circulation: " << (totalCopies - availableCopies) << "\n";

    if (!mostBorrowedId.empty()) {
        const Book& mb = books_.at(mostBorrowedId);
        std::cout << "  └─ Most Borrowed       : \""
                  << mb.getTitle() << "\" (" << maxBorrows << " times)\n";
    } else {
        std::cout << "  └─ Most Borrowed       : N/A\n";
    }

    std::cout << "\n" << sep << "\n\n";
}

// ─────────────────────────────────────────────────────────────────────────────
//  Recent Activity
// ─────────────────────────────────────────────────────────────────────────────

void Library::displayRecentActivity(int n) const {
    std::cout << "\n  Recent Activity (last " << n << " events):\n"
              << std::string(50, '-') << "\n";
    std::stack<std::string> tmp = activityLog_;
    int count = 0;
    while (!tmp.empty() && count < n) {
        std::cout << "  " << tmp.top() << "\n";
        tmp.pop();
        ++count;
    }
    if (count == 0) std::cout << "  (no activity recorded yet)\n";
    std::cout << std::string(50, '-') << "\n";
}

// ─────────────────────────────────────────────────────────────────────────────
//  Private Helpers
// ─────────────────────────────────────────────────────────────────────────────

void Library::processNextReservation(const std::string& bookId) {
    auto rIt = reservations_.find(bookId);
    if (rIt == reservations_.end() || rIt->second.empty()) return;

    const std::string& nextMemberId = rIt->second.front();
    auto mIt = members_.find(nextMemberId);

    if (mIt == members_.end()) {
        // Member no longer exists – skip
        rIt->second.pop();
        processNextReservation(bookId);
        return;
    }

    Member& member = mIt->second;
    Book&   book   = books_.at(bookId);

    if (member.canBorrow() && book.isAvailable()) {
        rIt->second.pop();
        book.checkOut(nextMemberId);
        member.addBorrow(bookId);
        logActivity("Auto-borrow (reservation): Member [" + nextMemberId
                    + "] auto-borrowed Book [" + bookId + "]");
        std::cout << "[INFO] Reservation fulfilled: '"
                  << member.getName() << "' automatically received '"
                  << book.getTitle() << "'.\n";
    } else {
        std::cout << "[INFO] Next reservation holder (" << nextMemberId
                  << ") could not receive the book automatically "
                     "(borrow limit reached or no copies).\n";
    }
}

void Library::logActivity(const std::string& entry) {
    // Get current time
    std::time_t now = std::time(nullptr);
    char buf[20];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
    activityLog_.push(std::string(buf) + " | " + entry);
    // Cap size
    if (activityLog_.size() > MAX_LOG_SIZE) {
        // Rebuild without oldest (top = newest for stack-as-log)
        std::stack<std::string> tmp;
        std::size_t keep = MAX_LOG_SIZE - 1;
        while (!activityLog_.empty() && keep > 0) {
            tmp.push(activityLog_.top());
            activityLog_.pop();
            --keep;
        }
        activityLog_ = std::move(tmp);
    }
}
