#pragma once

#include <string>
#include <vector>
#include <chrono>
#include <ctime>

/**
 * @brief Represents a single book in the library system.
 *
 * Stores all metadata for a book including availability tracking,
 * borrow history, and reservation queue size.
 */
class Book {
public:
    // ── Construction ────────────────────────────────────────────────────────
    Book() = default;
    Book(std::string id, std::string title, std::string author,
         std::string isbn, std::string genre, int totalCopies);

    // ── Getters ──────────────────────────────────────────────────────────────
    [[nodiscard]] const std::string& getId()           const { return id_; }
    [[nodiscard]] const std::string& getTitle()        const { return title_; }
    [[nodiscard]] const std::string& getAuthor()       const { return author_; }
    [[nodiscard]] const std::string& getIsbn()         const { return isbn_; }
    [[nodiscard]] const std::string& getGenre()        const { return genre_; }
    [[nodiscard]] int getTotalCopies()                 const { return totalCopies_; }
    [[nodiscard]] int getAvailableCopies()             const { return availableCopies_; }
    [[nodiscard]] int getTotalBorrowCount()            const { return totalBorrowCount_; }
    [[nodiscard]] const std::vector<std::string>& getBorrowHistory() const { return borrowHistory_; }

    // ── Setters ──────────────────────────────────────────────────────────────
    void setTitle(const std::string& title)   { title_  = title; }
    void setAuthor(const std::string& author) { author_ = author; }
    void setIsbn(const std::string& isbn)     { isbn_   = isbn; }
    void setGenre(const std::string& genre)   { genre_  = genre; }
    void setTotalCopies(int copies);

    // ── Availability ─────────────────────────────────────────────────────────
    [[nodiscard]] bool isAvailable()   const { return availableCopies_ > 0; }
    bool checkOut(const std::string& memberId);   ///< Decrements available copies
    bool checkIn(const std::string& memberId);    ///< Increments available copies

    // ── Display ──────────────────────────────────────────────────────────────
    void display()        const;
    void displayDetailed() const;

    // ── Serialisation ────────────────────────────────────────────────────────
    [[nodiscard]] std::string serialise()     const;
    static Book              deserialise(const std::string& line);

private:
    std::string id_;
    std::string title_;
    std::string author_;
    std::string isbn_;
    std::string genre_;
    int totalCopies_     = 0;
    int availableCopies_ = 0;
    int totalBorrowCount_ = 0;

    std::vector<std::string> borrowHistory_; ///< member IDs that have borrowed

    static constexpr char DELIM = '|';
};
