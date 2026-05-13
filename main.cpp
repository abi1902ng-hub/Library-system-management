/*
 ============================================================
   LIBRARY MANAGEMENT SYSTEM  —  C++17
   Features: Books · Members · Borrow / Return · Search
 ============================================================
*/

#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <ctime>
#include <limits>
#include <climits>

using namespace std;

// ─────────────────────────────────────────────────────────
//  ANSI COLOUR
// ─────────────────────────────────────────────────────────
namespace Color {
    const string RESET   = "\033[0m";
    const string BOLD    = "\033[1m";
    const string DIM     = "\033[2m";
    const string RED     = "\033[91m";
    const string GREEN   = "\033[92m";
    const string YELLOW  = "\033[93m";
    const string BLUE    = "\033[94m";
    const string MAGENTA = "\033[95m";
    const string CYAN    = "\033[96m";
    const string WHITE   = "\033[97m";
    const string BG_BLUE = "\033[44m";
    const string BG_CYAN = "\033[46m";
    const string BG_MAG  = "\033[45m";
    const string BG_GRN  = "\033[42m";
    const string BG_RED  = "\033[41m";
    const string BG_YEL  = "\033[43m";
}

// ─────────────────────────────────────────────────────────
//  DATE HELPERS
// ─────────────────────────────────────────────────────────
static string formatDate(time_t t) {
    tm* d = localtime(&t);
    ostringstream oss;
    oss << (1900 + d->tm_year) << "-"
        << setw(2) << setfill('0') << (1 + d->tm_mon)  << "-"
        << setw(2) << setfill('0') << d->tm_mday;
    return oss.str();
}
static string currentDate()            { return formatDate(time(nullptr)); }
static string calcDueDate(int days=14) { return formatDate(time(nullptr) + (time_t)days * 86400); }

// ─────────────────────────────────────────────────────────
//  INPUT VALIDATORS
// ─────────────────────────────────────────────────────────
namespace Validate {

    string trim(const string& s) {
        size_t a = s.find_first_not_of(" \t\r\n");
        size_t b = s.find_last_not_of(" \t\r\n");
        return (a == string::npos) ? "" : s.substr(a, b - a + 1);
    }

    // Name: letters, spaces, hyphens, apostrophes — 1..80 chars
    bool isValidName(const string& s) {
        if (s.empty() || s.size() > 80) return false;
        for (char c : s)
            if (!isalpha((unsigned char)c) && c != ' ' && c != '-' && c != '\'' && c != '.') return false;
        return true;
    }

    // Title: any printable, 1..120 chars
    bool isValidTitle(const string& s) {
        if (s.empty() || s.size() > 120) return false;
        for (char c : s) if (!isprint((unsigned char)c)) return false;
        return true;
    }

    // Genre: printable, 1..30 chars
    bool isValidGenre(const string& s) {
        return !s.empty() && s.size() <= 30;
    }

    // Email: must have '@' not at start/end, and a '.' after '@'
    bool isValidEmail(const string& s) {
        size_t at = s.find('@');
        if (at == string::npos || at == 0 || at == s.size()-1) return false;
        size_t dot = s.find('.', at + 2);
        return (dot != string::npos && dot < s.size()-1);
    }

    // Phone: 7-15 digits, optional leading '+'
    bool isValidPhone(const string& s) {
        if (s.empty()) return false;
        size_t start = (s[0] == '+') ? 1 : 0;
        size_t len = s.size() - start;
        if (len < 7 || len > 15) return false;
        for (size_t i = start; i < s.size(); i++)
            if (!isdigit((unsigned char)s[i])) return false;
        return true;
    }

    // ISBN: exactly 10 or 13 digits (hyphens stripped)
    bool isValidISBN(const string& s) {
        string digits;
        for (char c : s) if (isdigit((unsigned char)c)) digits += c;
        return digits.size() == 10 || digits.size() == 13;
    }
}

// ─────────────────────────────────────────────────────────
//  UI PRIMITIVES
// ─────────────────────────────────────────────────────────
static void hr(bool heavy = false) {
    string seg = heavy ? "=" : "-";
    cout << Color::CYAN;
    for (int i = 0; i < 90; i++) cout << seg;
    cout << Color::RESET << "\n";
}

static void printHeader(const string& title) {
    cout << "\n"; hr(true);
    int pad = max(0, 87 - (int)title.size());
    cout << Color::BG_BLUE << Color::WHITE << Color::BOLD
         << "   " << title << string(pad, ' ') << Color::RESET << "\n";
    hr(true);
}

static void ok(const string& msg) {
    cout << "\n" << Color::BG_GRN << Color::WHITE << Color::BOLD
         << "  OK  " << Color::RESET
         << Color::GREEN << "  " << msg << Color::RESET << "\n\n";
}
static void fail(const string& msg) {
    cout << "\n" << Color::BG_RED << Color::WHITE << Color::BOLD
         << " ERR  " << Color::RESET
         << Color::RED << "  " << msg << Color::RESET << "\n\n";
}
static void note(const string& msg) {
    cout << "\n" << Color::BG_YEL << Color::WHITE << Color::BOLD
         << " INF  " << Color::RESET
         << Color::YELLOW << "  " << msg << Color::RESET << "\n\n";
}

// ─────────────────────────────────────────────────────────
//  INPUT READERS
// ─────────────────────────────────────────────────────────
static string readLine(const string& prompt) {
    cout << Color::YELLOW << "  >> " << prompt << ": " << Color::WHITE;
    string s;
    getline(cin, s);
    cout << Color::RESET;
    return Validate::trim(s);
}

// Read string, keep prompting until validator passes
static string readStr(const string& prompt,
                      bool (*validator)(const string&),
                      const string& errMsg)
{
    while (true) {
        string s = readLine(prompt);
        if (validator(s)) return s;
        fail(errMsg);
    }
}

// Read integer in [lo, hi]
static int readInt(const string& prompt, int lo = INT_MIN, int hi = INT_MAX) {
    while (true) {
        string s = readLine(prompt);
        if (s.empty()) { fail("Input cannot be empty."); continue; }
        // check all chars are digits (allow leading '-')
        bool ok2 = true;
        size_t start = (s[0]=='-'||s[0]=='+') ? 1 : 0;
        if (start == s.size()) ok2 = false;
        for (size_t i = start; i < s.size() && ok2; i++)
            if (!isdigit((unsigned char)s[i])) ok2 = false;
        if (!ok2) { fail("Invalid input — please enter a whole number."); continue; }
        try {
            int v = stoi(s);
            if (lo != INT_MIN && v < lo) { fail("Value must be >= " + to_string(lo) + "."); continue; }
            if (hi != INT_MAX && v > hi) { fail("Value must be <= " + to_string(hi) + "."); continue; }
            return v;
        } catch (...) {
            fail("Number is out of range. Try again.");
        }
    }
}

static void pause() {
    cout << Color::DIM << Color::YELLOW
         << "\n  Press ENTER to return to the menu..."
         << Color::RESET;
    cin.get();
    cout << "\n";
}

// ─────────────────────────────────────────────────────────
//  CLASS: Book
// ─────────────────────────────────────────────────────────
class Book {
public:
    int    id;
    string title, author, genre, isbn;
    int    totalCopies, availCopies;

    Book() = default;
    Book(int id_, const string& t, const string& a,
         const string& g, const string& isn, int c)
        : id(id_), title(t), author(a), genre(g),
          isbn(isn), totalCopies(c), availCopies(c) {}

    bool isAvailable() const { return availCopies > 0; }

    void displayLine() const {
        auto trunc = [](const string& s, int w) {
            return s.size() > (size_t)w ? s.substr(0, w-2) + ".." : s;
        };
        string avStr = to_string(availCopies) + "/" + to_string(totalCopies);
        string avCol = isAvailable() ? Color::GREEN : Color::RED;
        string status = isAvailable()
            ? Color::GREEN + "  Available" + Color::RESET
            : Color::RED   + "  Fully Out" + Color::RESET;

        cout << Color::CYAN    << "  " << setw(4)  << right << id << Color::RESET
             << "  " << Color::YELLOW  << setw(32) << left << trunc(title,  32) << Color::RESET
             << "  " << Color::GREEN   << setw(22) << left << trunc(author, 22) << Color::RESET
             << "  " << Color::MAGENTA << setw(12) << left << trunc(genre,  12) << Color::RESET
             << "  " << avCol          << setw(5)  << right << avStr << Color::RESET
             << "  " << status << "\n";
    }
};

// ─────────────────────────────────────────────────────────
//  CLASS: Member
// ─────────────────────────────────────────────────────────
class Member {
public:
    int    id;
    string name, email, phone, joinDate;

    Member() = default;
    Member(int id_, const string& n, const string& e, const string& p)
        : id(id_), name(n), email(e), phone(p), joinDate(currentDate()) {}

    void displayLine() const {
        auto trunc = [](const string& s, int w) {
            return s.size() > (size_t)w ? s.substr(0, w-2) + ".." : s;
        };
        cout << Color::MAGENTA << "  " << setw(4)  << right << id << Color::RESET
             << "  " << Color::WHITE  << setw(24) << left << trunc(name,  24) << Color::RESET
             << "  " << Color::CYAN   << setw(28) << left << trunc(email, 28) << Color::RESET
             << "  " << Color::YELLOW << setw(16) << left << phone            << Color::RESET
             << "  " << Color::DIM    << joinDate << Color::RESET << "\n";
    }
};

// ─────────────────────────────────────────────────────────
//  CLASS: BorrowRecord
// ─────────────────────────────────────────────────────────
class BorrowRecord {
public:
    int    id, bookId, memberId;
    string issueDate, dueDate, returnDate;
    bool   returned;

    BorrowRecord() : returned(false) {}
    BorrowRecord(int id_, int bId, int mId)
        : id(id_), bookId(bId), memberId(mId),
          issueDate(currentDate()), dueDate(calcDueDate()),
          returned(false) {}

    bool isOverdue() const {
        return !returned && currentDate() > dueDate;
    }

    void displayLine(const string& bookTitle, const string& memberName) const {
        auto trunc = [](const string& s, int w) {
            return s.size() > (size_t)w ? s.substr(0, w-2) + ".." : s;
        };
        string status;
        if      (returned)    status = Color::GREEN  + " Returned" + Color::RESET;
        else if (isOverdue()) status = Color::RED    + " OVERDUE " + Color::RESET;
        else                  status = Color::YELLOW + " Active  " + Color::RESET;
        string ret = returned ? returnDate : "---";

        cout << Color::CYAN    << "  " << setw(5)  << right << id << Color::RESET
             << "  " << Color::YELLOW  << setw(28) << left << trunc(bookTitle,   28) << Color::RESET
             << "  " << Color::MAGENTA << setw(20) << left << trunc(memberName,  20) << Color::RESET
             << "  " << Color::WHITE   << setw(11) << left << issueDate              << Color::RESET
             << "  " << Color::CYAN    << setw(11) << left << dueDate                << Color::RESET
             << "  " << Color::GREEN   << setw(11) << left << ret                    << Color::RESET
             << status << "\n";
    }
};

// ─────────────────────────────────────────────────────────
//  CLASS: Library
// ─────────────────────────────────────────────────────────
class Library {
    vector<Book>         books;
    vector<Member>       members;
    vector<BorrowRecord> records;
    int nextBookId   = 1;
    int nextMemberId = 1;
    int nextRecordId = 1;

    Book*         findBook  (int id)       { for (auto& b:books)   if(b.id==id) return &b;   return nullptr; }
    const Book*   findBook  (int id) const { for (auto& b:books)   if(b.id==id) return &b;   return nullptr; }
    Member*       findMember(int id)       { for (auto& m:members) if(m.id==id) return &m;   return nullptr; }
    const Member* findMember(int id) const { for (auto& m:members) if(m.id==id) return &m;   return nullptr; }

    BorrowRecord* findActiveRecord(int bookId, int memberId) {
        for (auto& r:records)
            if (r.bookId==bookId && r.memberId==memberId && !r.returned) return &r;
        return nullptr;
    }

    void bookHeader() const {
        cout << Color::BG_CYAN << Color::WHITE << Color::BOLD
             << "   ID    TITLE                            AUTHOR                 GENRE         AVAIL  STATUS\n"
             << Color::RESET; hr();
    }
    void memberHeader() const {
        cout << Color::BG_MAG << Color::WHITE << Color::BOLD
             << "   ID    NAME                     EMAIL                        PHONE            JOINED\n"
             << Color::RESET; hr();
    }
    void recordHeader() const {
        cout << Color::BG_YEL << Color::WHITE << Color::BOLD
             << "   ID     BOOK                         MEMBER               ISSUED      DUE         RETURNED    STATUS\n"
             << Color::RESET; hr();
    }

public:
    // ══════════════════════════════════════════════════════
    //  1. ADD BOOK
    // ══════════════════════════════════════════════════════
    void addBook() {
        printHeader("ADD NEW BOOK");

        string title = readStr(
            "Title (max 120 chars, printable characters only)",
            Validate::isValidTitle,
            "Title cannot be empty and must be printable text (max 120 chars).");

        string author = readStr(
            "Author name (letters, spaces, hyphens, apostrophes)",
            Validate::isValidName,
            "Author must contain only letters, spaces, hyphens, or apostrophes (max 80 chars).");

        string genre = readStr(
            "Genre  (e.g. Fiction, Sci-Fi, History, Technology)",
            Validate::isValidGenre,
            "Genre cannot be empty (max 30 chars).");

        // ISBN — optional
        string isbn;
        while (true) {
            isbn = readLine("ISBN-10 or ISBN-13  (press ENTER to skip)");
            if (isbn.empty()) { isbn = "N/A"; break; }
            if (Validate::isValidISBN(isbn)) break;
            fail("ISBN must be exactly 10 or 13 digits (hyphens are ignored).");
        }

        int copies = readInt("Number of copies", 1, 9999);

        books.emplace_back(nextBookId, title, author, genre, isbn, copies);
        ok("Book \"" + title + "\" added  [Book ID = " + to_string(nextBookId) + "]");
        nextBookId++;
    }

    // ══════════════════════════════════════════════════════
    //  2. REGISTER MEMBER
    // ══════════════════════════════════════════════════════
    void addMember() {
        printHeader("REGISTER NEW MEMBER");

        string name = readStr(
            "Full name (letters, spaces, hyphens, apostrophes)",
            Validate::isValidName,
            "Name must contain only letters, spaces, hyphens, or apostrophes (max 80 chars).");

        string email;
        while (true) {
            email = readLine("Email address");
            if (Validate::isValidEmail(email)) break;
            fail("Invalid email — must contain '@' and a domain (e.g. user@example.com).");
        }
        string phone;
        while (true) {
            phone = readLine("Phone number (7-15 digits, optional leading +)");
            if (Validate::isValidPhone(phone)) break;
            fail("Phone must be 7-15 digits (digits only, optional leading +).");
        }

        members.emplace_back(nextMemberId, name, email, phone);
        ok("Member \"" + name + "\" registered  [Member ID = " + to_string(nextMemberId) + "]");
        nextMemberId++;
    }

    // ══════════════════════════════════════════════════════
    //  3. BORROW BOOK
    // ══════════════════════════════════════════════════════
    void borrowBook() {
        printHeader("BORROW A BOOK");

        if (books.empty())   { note("No books in the library yet. Add books first (option 1).");          return; }
        if (members.empty()) { note("No members registered yet. Register a member first (option 2).");    return; }

        // Show available books
        bool anyAvail = false;
        for (const auto& b : books) if (b.isAvailable()) { anyAvail = true; break; }
        if (!anyAvail) { note("All books are currently checked out. None available for borrowing."); return; }

        cout << Color::BOLD << Color::WHITE << "\n  Available books:\n" << Color::RESET;
        bookHeader();
        for (const auto& b : books) if (b.isAvailable()) b.displayLine();
        hr();

        int bookId = readInt("Enter Book ID to borrow", 1, INT_MAX);
        Book* book = findBook(bookId);
        if (!book) {
            fail("Book ID " + to_string(bookId) + " does not exist. Check the IDs in the table above.");
            return;
        }
        if (!book->isAvailable()) {
            fail("\"" + book->title + "\" has 0 copies available right now.");
            return;
        }

        // Show members
        cout << "\n" << Color::BOLD << Color::WHITE << "  Registered members:\n" << Color::RESET;
        memberHeader();
        for (const auto& m : members) m.displayLine();
        hr();

        int memberId = readInt("Enter Member ID", 1, INT_MAX);
        Member* member = findMember(memberId);
        if (!member) {
            fail("Member ID " + to_string(memberId) + " does not exist. Check the IDs in the table above.");
            return;
        }

        if (findActiveRecord(bookId, memberId)) {
            note("\"" + member->name + "\" already has an active borrow of \"" + book->title + "\".");
            return;
        }

        // Confirmed — create record
        book->availCopies--;
        records.emplace_back(nextRecordId, bookId, memberId);
        BorrowRecord& r = records.back();

        ok("Borrow recorded successfully!");
        cout << Color::GREEN  << "  Book       : " << Color::WHITE << book->title   << "\n";
        cout << Color::GREEN  << "  Member     : " << Color::WHITE << member->name  << "\n";
        cout << Color::GREEN  << "  Record ID  : " << Color::WHITE << Color::BOLD << r.id
             << Color::RESET  << Color::DIM << "  <- note this to return the book\n" << Color::RESET;
        cout << Color::GREEN  << "  Issued     : " << Color::WHITE << r.issueDate   << "\n";
        cout << Color::YELLOW << "  Due by     : " << Color::WHITE << r.dueDate     << "\n\n";
        nextRecordId++;
    }

    // ══════════════════════════════════════════════════════
    //  4. RETURN BOOK
    // ══════════════════════════════════════════════════════
    void returnBook() {
        printHeader("RETURN A BOOK");

        // Collect active records
        vector<BorrowRecord*> active;
        for (auto& r : records) if (!r.returned) active.push_back(&r);
        if (active.empty()) { note("There are no active borrows to return."); return; }

        cout << Color::BOLD << Color::WHITE << "  Active borrows:\n" << Color::RESET;
        recordHeader();
        for (auto* r : active) {
            const Book*   b = findBook(r->bookId);
            const Member* m = findMember(r->memberId);
            r->displayLine(b ? b->title : "?", m ? m->name : "?");
        }
        hr();

        int recId = readInt("Enter Record ID to return", 1, INT_MAX);

        // Locate the record
        BorrowRecord* rec = nullptr;
        for (auto& r : records) if (r.id == recId) { rec = &r; break; }

        if (!rec) {
            fail("Record ID " + to_string(recId) + " not found. Check the IDs in the table above.");
            return;
        }
        if (rec->returned) {
            note("Record " + to_string(recId) + " was already returned on " + rec->returnDate + ".");
            return;
        }
        // Make sure it's actually in the active list (redundant guard)
        bool inActive = false;
        for (auto* a : active) if (a->id == recId) { inActive = true; break; }
        if (!inActive) {
            fail("Record ID " + to_string(recId) + " is not an active borrow.");
            return;
        }

        const Book*   book   = findBook(rec->bookId);
        const Member* member = findMember(rec->memberId);

        cout << "\n" << Color::WHITE << "  Returning:\n";
        cout << Color::CYAN << "    Book   : " << Color::YELLOW << (book   ? book->title   : "?") << "\n";
        cout << Color::CYAN << "    Member : " << Color::YELLOW << (member ? member->name  : "?") << "\n\n" << Color::RESET;

        while (true) {
            string c = readLine("Confirm return? (yes / no)");
            string cl = c;
            transform(cl.begin(), cl.end(), cl.begin(), ::tolower);
            if (cl == "yes" || cl == "y") break;
            if (cl == "no"  || cl == "n") { note("Return cancelled."); return; }
            fail("Please type 'yes' or 'no'.");
        }

        bool wasLate = (currentDate() > rec->dueDate);
        rec->returned   = true;
        rec->returnDate = currentDate();
        Book* bk = findBook(rec->bookId);
        if (bk) bk->availCopies++;

        ok("\"" + (book ? book->title : "?") + "\" returned by "
           + (member ? member->name : "?") + "  [Record " + to_string(recId) + "]");
        if (wasLate)
            cout << Color::RED << Color::BOLD
                 << "  Note: This book was returned after the due date (" << rec->dueDate << ").\n"
                 << Color::RESET;
    }

    // ══════════════════════════════════════════════════════
    //  5. SEARCH
    // ══════════════════════════════════════════════════════
    void search() {
        printHeader("SEARCH BOOKS");
        if (books.empty()) { note("No books in the library yet."); return; }

        cout << Color::CYAN
             << "  Search by:  " << Color::WHITE
             << "[1] Title    [2] Author\n\n" << Color::RESET;
        int field = readInt("Choice (1 or 2)", 1, 2);

        string query = readLine("Search term");
        if (query.empty()) { fail("Search term cannot be empty."); return; }

        string lq = query;
        transform(lq.begin(), lq.end(), lq.begin(), ::tolower);

        vector<const Book*> hits;
        for (const auto& b : books) {
            string src = (field == 1) ? b.title : b.author;
            transform(src.begin(), src.end(), src.begin(), ::tolower);
            if (src.find(lq) != string::npos) hits.push_back(&b);
        }

        cout << "\n";
        if (hits.empty()) { fail("No books found matching \"" + query + "\"."); return; }

        cout << Color::BOLD << Color::CYAN << "  " << hits.size()
             << " result(s) for \"" << Color::YELLOW << query
             << Color::CYAN << "\":\n\n" << Color::RESET;
        bookHeader();
        for (const auto* b : hits) b->displayLine();
        hr();
    }

    // ══════════════════════════════════════════════════════
    //  6. LIST ALL BOOKS
    // ══════════════════════════════════════════════════════
    void listBooks() {
        printHeader("ALL BOOKS");
        if (books.empty()) { note("No books added yet. Use option 1 to add a book."); return; }
        bookHeader();
        for (const auto& b : books) b.displayLine();
        hr();
        cout << Color::CYAN << "  Total: " << books.size() << " title(s)\n\n" << Color::RESET;
    }

    // ══════════════════════════════════════════════════════
    //  7. LIST ALL MEMBERS
    // ══════════════════════════════════════════════════════
    void listMembers() {
        printHeader("ALL MEMBERS");
        if (members.empty()) { note("No members registered yet. Use option 2 to register."); return; }
        memberHeader();
        for (const auto& m : members) m.displayLine();
        hr();
        cout << Color::MAGENTA << "  Total: " << members.size() << " member(s)\n\n" << Color::RESET;
    }

    // ══════════════════════════════════════════════════════
    //  8 / 9. BORROW RECORDS
    // ══════════════════════════════════════════════════════
    void listRecords(bool activeOnly = false) {
        printHeader(activeOnly ? "ACTIVE BORROW RECORDS" : "ALL BORROW RECORDS");
        if (records.empty()) { note("No borrow records yet."); return; }

        recordHeader();
        int count = 0;
        for (const auto& r : records) {
            if (activeOnly && r.returned) continue;
            const Book*   b = findBook(r.bookId);
            const Member* m = findMember(r.memberId);
            r.displayLine(b ? b->title : "?", m ? m->name : "?");
            count++;
        }
        hr();
        if (count == 0)
            note("No records to display.");
        else
            cout << Color::YELLOW << "  " << count << " record(s) shown.\n\n" << Color::RESET;
    }

    // ══════════════════════════════════════════════════════
    //  DASHBOARD
    // ══════════════════════════════════════════════════════
    void dashboard() {
        int total = 0, avail = 0;
        for (const auto& b : books) { total += b.totalCopies; avail += b.availCopies; }
        int active = 0, overdue = 0;
        for (const auto& r : records)
            if (!r.returned) { active++; if (r.isOverdue()) overdue++; }

        hr(true);
        string header = "   LIBRARY MANAGEMENT SYSTEM     " + currentDate();
        int pad = max(0, 87 - (int)header.size());
        cout << Color::BG_BLUE << Color::WHITE << Color::BOLD
             << header << string(pad, ' ') << Color::RESET << "\n";
        hr(true);
        cout << "\n";
        cout << Color::CYAN    << Color::BOLD << "   Books    : " << Color::WHITE
             << books.size() << " title(s) | " << total << " total copies | " << avail << " available\n";
        cout << Color::MAGENTA << Color::BOLD << "   Members  : " << Color::WHITE << members.size() << "\n";
        cout << Color::YELLOW  << Color::BOLD << "   Borrows  : " << Color::WHITE << active << " active";
        if (overdue > 0)
            cout << "   " << Color::RED << Color::BOLD << overdue << " OVERDUE!";
        cout << Color::RESET << "\n\n";
    }

    // ══════════════════════════════════════════════════════
    //  MAIN MENU LOOP
    // ══════════════════════════════════════════════════════
    void run() {
        cout << "\033[2J\033[H";   // clear screen once at startup only
        cout << Color::BG_BLUE << Color::WHITE << Color::BOLD
             << "\n"
             << "  +================================================================+\n"
             << "  |            LIBRARY MANAGEMENT SYSTEM                           |\n"
             << "  +================================================================+\n"
             << Color::RESET << "\n";

        while (true) {
            dashboard();

            cout << Color::BOLD << Color::CYAN;
            cout << "  +------------------------------------------+\n";
            cout << "  |               MAIN MENU                  |\n";
            cout << "  +------------------------------------------+\n";
            cout << "  |  " << Color::GREEN  << " 1" << Color::CYAN << "  Add Book                            |\n";
            cout << "  |  " << Color::GREEN  << " 2" << Color::CYAN << "  Register Member                     |\n";
            cout << "  |  " << Color::YELLOW << " 3" << Color::CYAN << "  Borrow Book                         |\n";
            cout << "  |  " << Color::YELLOW << " 4" << Color::CYAN << "  Return Book                         |\n";
            cout << "  |  " << Color::BLUE   << " 5" << Color::CYAN << "  Search Books                        |\n";
            cout << "  |  " << Color::WHITE  << " 6" << Color::CYAN << "  List All Books                      |\n";
            cout << "  |  " << Color::WHITE  << " 7" << Color::CYAN << "  List All Members                    |\n";
            cout << "  |  " << Color::WHITE  << " 8" << Color::CYAN << "  All Borrow Records                  |\n";
            cout << "  |  " << Color::WHITE  << " 9" << Color::CYAN << "  Active Borrows Only                 |\n";
            cout << "  |  " << Color::RED    << " 0" << Color::CYAN << "  Exit                                |\n";
            cout << "  +------------------------------------------+\n"
                 << Color::RESET << "\n";

            int choice = readInt("Select option (0-9)", 0, 9);
            cout << "\n";

            switch (choice) {
                case 1: addBook();          break;
                case 2: addMember();        break;
                case 3: borrowBook();       break;
                case 4: returnBook();       break;
                case 5: search();           break;
                case 6: listBooks();        break;
                case 7: listMembers();      break;
                case 8: listRecords(false); break;
                case 9: listRecords(true);  break;
                case 0:
                    cout << Color::BG_BLUE << Color::WHITE << Color::BOLD
                         << "  Thank you!  "
                         << Color::RESET << "\n\n";
                    return;
            }
            pause();   // stays on screen — NO clear
        }
    }
};

// ─────────────────────────────────────────────────────────
//  ENTRY POINT
// ─────────────────────────────────────────────────────────
int main() {
    Library lib;
    lib.run();
    return 0;
}
