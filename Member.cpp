#include "Member.h"

#include <iostream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <algorithm>

// ── Construction ─────────────────────────────────────────────────────────────

Member::Member(std::string id, std::string name, std::string email,
               std::string phone, std::string membershipType)
    : id_(std::move(id))
    , name_(std::move(name))
    , email_(std::move(email))
    , phone_(std::move(phone))
    , membershipType_(std::move(membershipType))
{}

// ── Borrowing ─────────────────────────────────────────────────────────────────

bool Member::hasBorrowed(const std::string& bookId) const {
    return std::find(currentBorrows_.begin(), currentBorrows_.end(), bookId)
           != currentBorrows_.end();
}

bool Member::addBorrow(const std::string& bookId) {
    if (!canBorrow() || hasBorrowed(bookId)) return false;
    currentBorrows_.push_back(bookId);
    borrowHistory_.push_back(bookId);
    return true;
}

bool Member::returnBook(const std::string& bookId) {
    auto it = std::find(currentBorrows_.begin(), currentBorrows_.end(), bookId);
    if (it == currentBorrows_.end()) return false;
    currentBorrows_.erase(it);
    return true;
}

// ── Display ───────────────────────────────────────────────────────────────────

void Member::display() const {
    std::cout << std::left
              << std::setw(10) << id_
              << std::setw(25) << name_.substr(0, 23)
              << std::setw(30) << email_.substr(0, 28)
              << std::setw(15) << membershipType_
              << currentBorrows_.size() << " / " << MAX_BORROW_LIMIT
              << "\n";
}

void Member::displayDetailed() const {
    const std::string sep(60, '-');
    std::cout << sep << "\n"
              << "  Member ID       : " << id_             << "\n"
              << "  Name            : " << name_           << "\n"
              << "  Email           : " << email_          << "\n"
              << "  Phone           : " << phone_          << "\n"
              << "  Membership Type : " << membershipType_ << "\n"
              << "  Currently Borrowed (" << currentBorrows_.size() << "):\n";

    if (currentBorrows_.empty()) {
        std::cout << "    (none)\n";
    } else {
        for (const auto& bid : currentBorrows_)
            std::cout << "    - " << bid << "\n";
    }

    std::cout << "  Total Books Ever Borrowed: " << borrowHistory_.size() << "\n"
              << sep << "\n";
}

// ── Serialisation ─────────────────────────────────────────────────────────────

std::string Member::serialise() const {
    // Format: id|name|email|phone|type|current,...|history,...
    std::ostringstream oss;
    oss << id_ << DELIM << name_ << DELIM << email_ << DELIM
        << phone_ << DELIM << membershipType_ << DELIM;

    for (std::size_t i = 0; i < currentBorrows_.size(); ++i) {
        if (i > 0) oss << LIST_DELIM;
        oss << currentBorrows_[i];
    }
    oss << DELIM;
    for (std::size_t i = 0; i < borrowHistory_.size(); ++i) {
        if (i > 0) oss << LIST_DELIM;
        oss << borrowHistory_[i];
    }
    return oss.str();
}

Member Member::deserialise(const std::string& line) {
    std::istringstream iss(line);
    std::string token;
    std::vector<std::string> tokens;

    while (std::getline(iss, token, DELIM))
        tokens.push_back(token);

    if (tokens.size() < 7)
        throw std::runtime_error("Malformed member record: " + line);

    Member m;
    m.id_             = tokens[0];
    m.name_           = tokens[1];
    m.email_          = tokens[2];
    m.phone_          = tokens[3];
    m.membershipType_ = tokens[4];

    // Parse current borrows
    if (!tokens[5].empty()) {
        std::istringstream cur(tokens[5]);
        std::string bid;
        while (std::getline(cur, bid, LIST_DELIM))
            if (!bid.empty()) m.currentBorrows_.push_back(bid);
    }

    // Parse borrow history
    if (!tokens[6].empty()) {
        std::istringstream hist(tokens[6]);
        std::string bid;
        while (std::getline(hist, bid, LIST_DELIM))
            if (!bid.empty()) m.borrowHistory_.push_back(bid);
    }

    return m;
}
