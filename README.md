# Library Management System

A fully-featured, terminal-based Library Management System written in **C++17**.  
Manages books, members, borrow records, and returns — with coloured output, input validation, and a persistent in-memory data store for the session.

---

## Features

| Feature | Details |
|---|---|
| Add books | Title, author, genre, ISBN (optional), number of copies |
| Register members | Name, email, phone with format validation |
| Borrow a book | Assigns a unique Record ID; prevents duplicate borrows |
| Return a book | Looks up by Record ID; confirms book + member before committing |
| Search | Case-insensitive substring search by title or author |
| List books | All books with live availability counts |
| List members | All registered members |
| Borrow records | Full history or active-only view |
| Dashboard | Live stats (copies, availability, active borrows, overdue count) |
| Input validators | Rejects bad names, emails, phones, ISBNs, and out-of-range numbers |
| Coloured UI | ANSI colours throughout — green/yellow/red status indicators |

---

## Requirements

| Requirement | Version |
|---|---|
| C++ standard | C++17 or later |
| Compiler | `g++` 7+, `clang++` 5+, or MSVC 19.14+ |
| OS | Linux, macOS, or Windows Terminal (ANSI support required) |

---

## Build & Run

### Linux / macOS

```bash
g++ -std=c++17 -Wall -o library_mgmt library_management.cpp
./library_mgmt
```

### Windows (MSYS2 / MinGW)

```bash
g++ -std=c++17 -Wall -o library_mgmt.exe library_management.cpp
./library_mgmt.exe
```

### Windows (MSVC — Visual Studio Developer Prompt)

```bash
cl /std:c++17 /EHsc library_management.cpp /Fe:library_mgmt.exe
library_mgmt.exe
```

> **Note for Windows CMD:** ANSI colours require Windows 10 v1903+ with Virtual Terminal Processing enabled, or use Windows Terminal / PowerShell.

---

## Menu Options

```
  +------------------------------------------+
  |               MAIN MENU                  |
  +------------------------------------------+
  |   1  Add Book                            |
  |   2  Register Member                     |
  |   3  Borrow Book                         |
  |   4  Return Book                         |
  |   5  Search Books                        |
  |   6  List All Books                      |
  |   7  List All Members                    |
  |   8  All Borrow Records                  |
  |   9  Active Borrows Only                 |
  |   0  Exit                                |
  +------------------------------------------+
```

---

## Typical Workflow

1. **Add a book** (option 1) — note the **Book ID** shown in the confirmation.
2. **Register a member** (option 2) — note the **Member ID**.
3. **Borrow a book** (option 3) — enter Book ID and Member ID.  
   The system prints a **Record ID** — keep this to return the book.
4. **Return a book** (option 4) — enter the **Record ID**.  
   The system shows you exactly which book and member it belongs to, then asks for confirmation before committing.

---

## Input Validation Rules

| Field | Rule |
|---|---|
| Title | Printable characters only, 1–120 chars |
| Author / Name | Letters, spaces, hyphens, apostrophes, dots — 1–80 chars |
| Genre | Any printable text, 1–30 chars |
| ISBN | Exactly 10 or 13 digits (hyphens stripped before checking) |
| Email | Must contain `@`, non-empty local part, domain with `.` |
| Phone | 7–15 digits; optional leading `+` |
| Copies | Integer 1–9999 |
| IDs | Positive integers; validated against existing records |
| Return confirm | Must type `yes`/`y` or `no`/`n` — anything else re-prompts |

Every field re-prompts with a clear error message until valid input is given. No crashes from bad input.

---

## Class Design

### `Book`
```
id            int       — auto-assigned, starts at 1
title         string
author        string
genre         string
isbn          string
totalCopies   int
availCopies   int       — decremented on borrow, incremented on return
isAvailable() bool
```

### `Member`
```
id            int       — auto-assigned, starts at 1
name          string
email         string
phone         string
joinDate      string    — set to today on registration
```

### `BorrowRecord`
```
id            int       — auto-assigned, starts at 1
bookId        int       — foreign key → Book.id
memberId      int       — foreign key → Member.id
issueDate     string    — today
dueDate       string    — today + 14 days
returnDate    string    — set on return
returned      bool
isOverdue()   bool      — true if not returned and today > dueDate
```

### `Library`
Central controller. Owns all three vectors and all business logic:
- `findBook(id)` / `findMember(id)` — linear search by ID
- `findActiveRecord(bookId, memberId)` — prevents duplicate borrows
- All menu actions are methods of this class

---

## ID System

IDs are **auto-assigned sequentially** starting from 1 and **never reused** within a session.  
Every confirmation message prints the assigned ID so you always know what to use next.

| Entity | ID starts at |
|---|---|
| Book | 1 |
| Member | 1 |
| Borrow Record | 1 |

---

## Limitations (current version)

- **In-memory only** — all data is lost when the program exits. There is no file/database persistence.
- **Single-user** — no authentication or multi-user concurrency.
- **No edit/delete** — books and members cannot be updated or removed after creation.
- **Due date** — fixed at 14 days from issue date; not configurable at runtime.

---

## File Structure

```
library_management.cpp    — complete single-file implementation
README.md                 — this file
```

---

## License

This project is released for educational use. No external dependencies — just the C++17 standard library.
