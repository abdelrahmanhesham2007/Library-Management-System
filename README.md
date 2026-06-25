# 📚 Library Management System

A modern C++17 console application that manages books, members, borrowing/returns, and reservations for a public library. Built as a portfolio project demonstrating clean architecture, STL mastery, and solid OOP principles.

---

## ✨ Features

| Category | Highlights |
|---|---|
| **Books** | Add / remove / update / search by ID, title, author, genre |
| **Members** | Register / remove / update / search; membership types |
| **Borrowing** | Checkout & return with per-member borrow-limit enforcement |
| **Reservations** | Queue-based waiting list; auto-fulfils on book return |
| **Statistics** | Dashboard: collection size, active borrowers, most-borrowed title |
| **Persistence** | Auto-save on exit; auto-load on startup via flat text files |
| **Activity Log** | Stack-backed recent-events log (last 50 events) |

---

## 🛠 Tech Stack

- **C++17** — `std::optional`, structured bindings, `std::filesystem`
- **STL** — `unordered_map`, `vector`, `queue`, `stack`, `algorithm`
- **Smart pointers** — where ownership semantics apply
- **CMake 3.16+** — cross-platform build system

---

## 🏗 Project Structure

```
LibraryManagementSystem/
├── include/
│   ├── Book.h          # Book entity + serialisation
│   ├── Member.h        # Member entity + serialisation
│   └── Library.h       # Core facade (books, members, transactions)
├── src/
│   ├── Book.cpp
│   ├── Member.cpp
│   └── Library.cpp
├── data/
│   ├── books.txt       # Persisted book records
│   └── members.txt     # Persisted member records
├── main.cpp            # Interactive CLI
├── CMakeLists.txt
└── README.md
```

---

## 🚀 Getting Started

### Prerequisites

- CMake ≥ 3.16
- A C++17-capable compiler (GCC 8+, Clang 7+, MSVC 2019+)

### Build

```bash
git clone https://github.com/yourusername/LibraryManagementSystem.git
cd LibraryManagementSystem
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

### Run

```bash
./build/LibraryMS
```

The `data/` directory is created automatically in the working directory on first run.

---

## 📖 Usage

On first launch the application seeds five sample books and three sample members so you can explore every feature immediately.

```
============================================================
           🏛  LIBRARY MANAGEMENT SYSTEM
============================================================
  Library: City Central Library

  1. Book Management
  2. Member Management
  3. Borrowing System
  4. Reservation System
  5. Statistics Dashboard
  6. Recent Activity
  7. Save Data
  0. Exit
```

### Quick workflow

```
# Borrow a book
Menu → 3 (Borrowing)  → 1 (Borrow)
Member ID: M2001
Book ID  : B1001

# Reserve a fully-checked-out book
Menu → 4 (Reservation) → 1 (Reserve)
Member ID: M2002
Book ID  : B1001

# When M2001 returns B1001, M2002 is automatically assigned it
Menu → 3 → 2 (Return)
```

---

## 🎨 Design Highlights

- **Separation of concerns** — `Book` and `Member` are pure value types; `Library` owns all business logic.
- **Const-correctness** — all read-only accessors and parameters are `const`; `[[nodiscard]]` decorates every getter.
- **Exception safety** — constructors validate invariants; file I/O wrapped in `try/catch`; destructor swallows exceptions.
- **Serialisation** — pipe-delimited single-line format; easily parsed without external libraries.
- **RAII** — `Library` destructor auto-saves; `std::ifstream`/`ofstream` RAII handles close.

---

## 📄 Data Format

### books.txt

```
id|title|author|isbn|genre|totalCopies|availableCopies|totalBorrowCount|memberId1,memberId2,...
```

### members.txt

```
id|name|email|phone|membershipType|borrowedBook1,borrowedBook2|historyBook1,historyBook2,...
```

---

## 🤝 Contributing

Pull requests are welcome. Please open an issue first to discuss what you'd like to change.

---

## 📜 License

[MIT](LICENSE)
