#pragma once

#include <string>
#include <vector>
#include <unordered_map>

/**
 * @brief Represents a library member.
 *
 * Tracks borrowed books, borrow history, and membership metadata.
 * A member may borrow at most MAX_BORROW_LIMIT books simultaneously.
 */
class Member {
public:
    static constexpr int MAX_BORROW_LIMIT = 5;

    // ── Construction ────────────────────────────────────────────────────────
    Member() = default;
    Member(std::string id, std::string name, std::string email,
           std::string phone, std::string membershipType);

    // ── Getters ──────────────────────────────────────────────────────────────
    [[nodiscard]] const std::string& getId()             const { return id_; }
    [[nodiscard]] const std::string& getName()           const { return name_; }
    [[nodiscard]] const std::string& getEmail()          const { return email_; }
    [[nodiscard]] const std::string& getPhone()          const { return phone_; }
    [[nodiscard]] const std::string& getMembershipType() const { return membershipType_; }
    [[nodiscard]] const std::vector<std::string>& getCurrentBorrows() const { return currentBorrows_; }
    [[nodiscard]] const std::vector<std::string>& getBorrowHistory()  const { return borrowHistory_; }
    [[nodiscard]] int  getTotalBorrowCount() const { return static_cast<int>(borrowHistory_.size()); }

    // ── Setters ──────────────────────────────────────────────────────────────
    void setName(const std::string& name)           { name_           = name; }
    void setEmail(const std::string& email)         { email_          = email; }
    void setPhone(const std::string& phone)         { phone_          = phone; }
    void setMembershipType(const std::string& type) { membershipType_ = type; }

    // ── Borrowing ─────────────────────────────────────────────────────────────
    [[nodiscard]] bool canBorrow() const { return static_cast<int>(currentBorrows_.size()) < MAX_BORROW_LIMIT; }
    [[nodiscard]] bool hasBorrowed(const std::string& bookId) const;
    bool addBorrow(const std::string& bookId);
    bool returnBook(const std::string& bookId);

    // ── Display ──────────────────────────────────────────────────────────────
    void display()        const;
    void displayDetailed() const;

    // ── Serialisation ────────────────────────────────────────────────────────
    [[nodiscard]] std::string serialise()     const;
    static Member              deserialise(const std::string& line);

private:
    std::string id_;
    std::string name_;
    std::string email_;
    std::string phone_;
    std::string membershipType_; // "Standard" | "Premium" | "Student"

    std::vector<std::string> currentBorrows_; ///< Book IDs currently borrowed
    std::vector<std::string> borrowHistory_;  ///< All book IDs ever borrowed

    static constexpr char DELIM      = '|';
    static constexpr char LIST_DELIM = ',';
};
