#pragma once

#include "Book.h"
#include "Member.h"

#include <unordered_map>
#include <vector>
#include <queue>
#include <stack>
#include <memory>
#include <string>
#include <optional>
#include <functional>

/**
 * @brief Core library facade.
 *
 * Manages books and members, orchestrates the borrowing / reservation
 * workflow, provides search utilities, persists state to text files,
 * and exposes a statistics dashboard.
 */
class Library {
public:
    // ── Construction / Persistence ───────────────────────────────────────────
    explicit Library(std::string name,
                     std::string booksFile   = "data/books.txt",
                     std::string membersFile = "data/members.txt");
    ~Library();  ///< Auto-saves on destruction

    void loadData();
    void saveData() const;

    // ── Book Management ───────────────────────────────────────────────────────
    bool addBook(const Book& book);
    bool removeBook(const std::string& bookId);
    bool updateBook(const std::string& bookId,
                    const std::string& field,
                    const std::string& value);

    [[nodiscard]] std::optional<std::reference_wrapper<Book>>
        findBookById(const std::string& bookId);

    [[nodiscard]] std::vector<std::reference_wrapper<Book>>
        searchBookByTitle(const std::string& keyword) const;

    [[nodiscard]] std::vector<std::reference_wrapper<Book>>
        searchBookByAuthor(const std::string& keyword) const;

    [[nodiscard]] std::vector<std::reference_wrapper<Book>>
        searchBookByGenre(const std::string& genre) const;

    void displayAllBooks()      const;
    void displayAvailableBooks() const;

    // ── Member Management ─────────────────────────────────────────────────────
    bool addMember(const Member& member);
    bool removeMember(const std::string& memberId);
    bool updateMember(const std::string& memberId,
                      const std::string& field,
                      const std::string& value);

    [[nodiscard]] std::optional<std::reference_wrapper<Member>>
        findMemberById(const std::string& memberId);

    [[nodiscard]] std::vector<std::reference_wrapper<Member>>
        searchMemberByName(const std::string& keyword) const;

    void displayAllMembers() const;

    // ── Borrowing System ──────────────────────────────────────────────────────
    bool borrowBook(const std::string& memberId, const std::string& bookId);
    bool returnBook(const std::string& memberId, const std::string& bookId);

    // ── Reservation System ────────────────────────────────────────────────────
    bool reserveBook(const std::string& memberId, const std::string& bookId);
    bool cancelReservation(const std::string& memberId, const std::string& bookId);
    void displayReservations(const std::string& bookId) const;

    // ── Statistics Dashboard ──────────────────────────────────────────────────
    void displayStatistics() const;

    // ── Utility ───────────────────────────────────────────────────────────────
    [[nodiscard]] const std::string& getName() const { return name_; }
    void displayRecentActivity(int n = 10) const;

private:
    // ── Helpers ───────────────────────────────────────────────────────────────
    void processNextReservation(const std::string& bookId);
    void logActivity(const std::string& entry);
    [[nodiscard]] std::string generateBookId()   const;
    [[nodiscard]] std::string generateMemberId() const;

    // ── Data ──────────────────────────────────────────────────────────────────
    std::string name_;
    std::string booksFile_;
    std::string membersFile_;

    std::unordered_map<std::string, Book>   books_;    ///< bookId → Book
    std::unordered_map<std::string, Member> members_;  ///< memberId → Member

    /// bookId → queue of memberIds waiting for that book
    std::unordered_map<std::string, std::queue<std::string>> reservations_;

    /// Recent activity log (newest first, capped at MAX_LOG_SIZE)
    std::stack<std::string> activityLog_;
    static constexpr std::size_t MAX_LOG_SIZE = 50;
};
