#include "Book.h"

#include <iostream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <algorithm>

// ── Construction ─────────────────────────────────────────────────────────────

Book::Book(std::string id, std::string title, std::string author,
           std::string isbn, std::string genre, int totalCopies)
    : id_(std::move(id))
    , title_(std::move(title))
    , author_(std::move(author))
    , isbn_(std::move(isbn))
    , genre_(std::move(genre))
    , totalCopies_(totalCopies)
    , availableCopies_(totalCopies)
{
    if (totalCopies < 0)
        throw std::invalid_argument("Total copies cannot be negative.");
}

// ── Setters ───────────────────────────────────────────────────────────────────

void Book::setTotalCopies(int copies) {
    if (copies < 0)
        throw std::invalid_argument("Total copies cannot be negative.");
    int diff = copies - totalCopies_;
    totalCopies_      = copies;
    availableCopies_ += diff;
    if (availableCopies_ < 0) availableCopies_ = 0;
}

// ── Availability ─────────────────────────────────────────────────────────────

bool Book::checkOut(const std::string& memberId) {
    if (availableCopies_ <= 0) return false;
    --availableCopies_;
    ++totalBorrowCount_;
    borrowHistory_.push_back(memberId);
    return true;
}

bool Book::checkIn(const std::string& /*memberId*/) {
    if (availableCopies_ >= totalCopies_) return false;
    ++availableCopies_;
    return true;
}

// ── Display ───────────────────────────────────────────────────────────────────

void Book::display() const {
    std::cout << std::left
              << std::setw(10) << id_
              << std::setw(35) << title_.substr(0, 33)
              << std::setw(25) << author_.substr(0, 23)
              << std::setw(15) << genre_.substr(0, 13)
              << availableCopies_ << "/" << totalCopies_
              << "\n";
}

void Book::displayDetailed() const {
    const std::string sep(60, '-');
    std::cout << sep << "\n"
              << "  Book ID      : " << id_              << "\n"
              << "  Title        : " << title_           << "\n"
              << "  Author       : " << author_          << "\n"
              << "  ISBN         : " << isbn_            << "\n"
              << "  Genre        : " << genre_           << "\n"
              << "  Copies       : " << availableCopies_
                                     << " available / "
                                     << totalCopies_ << " total\n"
              << "  Times Borrowed: " << totalBorrowCount_ << "\n"
              << "  Status       : "
                << (isAvailable() ? "\033[32mAvailable\033[0m"
                                  : "\033[31mAll Checked Out\033[0m") << "\n"
              << sep << "\n";
}

// ── Serialisation ─────────────────────────────────────────────────────────────

std::string Book::serialise() const {
    // Format: id|title|author|isbn|genre|totalCopies|availableCopies|totalBorrowCount|history,...
    std::ostringstream oss;
    oss << id_              << DELIM
        << title_           << DELIM
        << author_          << DELIM
        << isbn_            << DELIM
        << genre_           << DELIM
        << totalCopies_     << DELIM
        << availableCopies_ << DELIM
        << totalBorrowCount_ << DELIM;

    for (std::size_t i = 0; i < borrowHistory_.size(); ++i) {
        if (i > 0) oss << ',';
        oss << borrowHistory_[i];
    }
    return oss.str();
}

Book Book::deserialise(const std::string& line) {
    std::istringstream iss(line);
    std::string token;
    std::vector<std::string> tokens;

    while (std::getline(iss, token, DELIM))
        tokens.push_back(token);

    if (tokens.size() < 9)
        throw std::runtime_error("Malformed book record: " + line);

    Book b;
    b.id_               = tokens[0];
    b.title_            = tokens[1];
    b.author_           = tokens[2];
    b.isbn_             = tokens[3];
    b.genre_            = tokens[4];
    b.totalCopies_      = std::stoi(tokens[5]);
    b.availableCopies_  = std::stoi(tokens[6]);
    b.totalBorrowCount_ = std::stoi(tokens[7]);

    // Parse comma-separated history
    if (!tokens[8].empty()) {
        std::istringstream hist(tokens[8]);
        std::string mid;
        while (std::getline(hist, mid, ','))
            if (!mid.empty()) b.borrowHistory_.push_back(mid);
    }
    return b;
}
