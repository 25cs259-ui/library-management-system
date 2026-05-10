#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <vector>
#include <algorithm>
#include <limits>
#include <ctime>
#include <climits>
#include <stdexcept>

using namespace std;

namespace Config {
    const string DATA_DIR       = "lib_data/";
    const string BOOKS_FILE     = DATA_DIR + "books.csv";
    const string MEMBERS_FILE   = DATA_DIR + "members.csv";
    const string BORROW_FILE    = DATA_DIR + "borrows.csv";
    const int    LENDING_DAYS   = 14;     
    const double FINE_PER_DAY   = 2.0;   
}
string todayStr() {
    time_t now = time(nullptr);
    char buf[11];
    strftime(buf, sizeof(buf), "%Y-%m-%d", localtime(&now));
    return string(buf);
}
time_t strToTime(const string& s) {
    struct tm t = {};
    sscanf(s.c_str(), "%d-%d-%d", &t.tm_year, &t.tm_mon, &t.tm_mday);
    t.tm_year -= 1900;
    t.tm_mon  -= 1;
    return mktime(&t);
}

int daysBetween(const string& from, const string& to) {
    double diff = difftime(strToTime(to), strToTime(from));
    return static_cast<int>(diff / 86400.0);
}
bool containsCI(const string& haystack, const string& needle) {
    string h = haystack, n = needle;
    transform(h.begin(), h.end(), h.begin(), ::tolower);
    transform(n.begin(), n.end(), n.begin(), ::tolower);
    return h.find(n) != string::npos;
}
vector<string> splitPipe(const string& line) {
    vector<string> fields;
    stringstream ss(line);
    string token;
    while (getline(ss, token, '|'))
        fields.push_back(token);
    return fields;
}

void printLine(char c = '-', int w = 62) { cout << string(w, c) << "\n"; }

void printHeader(const string& title) {
    printLine('=');
    int pad = max(0, (62 - (int)title.size()) / 2);
    cout << string(pad, ' ') << title << "\n";
    printLine('=');
}

int readInt(const string& prompt, int lo = INT_MIN, int hi = INT_MAX) {
    int v;
    while (true) {
        cout << prompt;
        cin >> v;
        if (!cin.fail() && v >= lo && v <= hi) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return v;
        }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "  [!] Enter a number";
        if (lo != INT_MIN) cout << " (" << lo << " – " << hi << ")";
        cout << ".\n";
    }
}
class Book {
private:
    int    bookId;
    string title;
    string author;
    string publisher;
    int    year;
    int    totalCopies;
    int    availableCopies;

public:
    Book() : bookId(0), year(0), totalCopies(0), availableCopies(0) {}

    Book(int id, const string& t, const string& a,
         const string& pub, int yr, int copies)
        : bookId(id), title(t), author(a), publisher(pub),
          year(yr), totalCopies(copies), availableCopies(copies) {}

    int    getId()        const { return bookId;         }
    string getTitle()     const { return title;          }
    string getAuthor()    const { return author;         }
    int    getAvailable() const { return availableCopies;}
    int    getTotal()     const { return totalCopies;    }

    bool issueOne() {
        if (availableCopies <= 0) return false;
        --availableCopies;
        return true;
    }

    bool returnOne() {
        if (availableCopies >= totalCopies) return false;
        ++availableCopies;
        return true;
    }

    bool matchesTitle (const string& q) const { return containsCI(title,  q); }
    bool matchesAuthor(const string& q) const { return containsCI(author, q); }

    void printSummary() const {
        cout << "  " << left
             << setw(5)  << bookId
             << setw(30) << title.substr(0, 29)
             << setw(20) << author.substr(0, 19)
             << "Avail: " << availableCopies << "/" << totalCopies << "\n";
    }

    void printDetailed() const {
        printLine();
        cout << "  Book ID    : " << bookId       << "\n"
             << "  Title      : " << title        << "\n"
             << "  Author     : " << author       << "\n"
             << "  Publisher  : " << publisher    << "\n"
             << "  Year       : " << year         << "\n"
             << "  Copies     : " << availableCopies
             << " available / " << totalCopies << " total\n";
        printLine();
    }
    string serialize() const {
        return to_string(bookId)   + "|" + title       + "|" +
               author             + "|" + publisher   + "|" +
               to_string(year)    + "|" +
               to_string(totalCopies) + "|" +
               to_string(availableCopies);
    }

    static Book deserialize(const string& line) {
        auto f = splitPipe(line);
        if (f.size() < 7) throw runtime_error("Corrupt book record.");
        Book b;
        b.bookId         = stoi(f[0]);
        b.title          = f[1];
        b.author         = f[2];
        b.publisher      = f[3];
        b.year           = stoi(f[4]);
        b.totalCopies    = stoi(f[5]);
        b.availableCopies= stoi(f[6]);
        return b;
    }
};

class Member {
private:
    int    memberId;
    string name;
    string email;
    string phone;
    string joinDate;
    int    booksBorrowed;     
    static const int MAX_BORROW = 3;

public:
    Member() : memberId(0), booksBorrowed(0) {}

    Member(int id, const string& n, const string& em,
           const string& ph)
        : memberId(id), name(n), email(em), phone(ph),
          joinDate(todayStr()), booksBorrowed(0) {}

    int    getId()            const { return memberId;      }
    string getName()          const { return name;          }
    int    getBorrowedCount() const { return booksBorrowed; }

    bool canBorrow()  const { return booksBorrowed < MAX_BORROW; }

    void incrementBorrow() { ++booksBorrowed; }
    void decrementBorrow() { if (booksBorrowed > 0) --booksBorrowed; }
    void printSummary() const {
        cout << "  " << left
             << setw(6)  << memberId
             << setw(25) << name.substr(0, 24)
             << setw(25) << email.substr(0, 24)
             << "Books: " << booksBorrowed << "/" << MAX_BORROW << "\n";
    }

    void printDetailed() const {
        printLine();
        cout << "  Member ID  : " << memberId     << "\n"
             << "  Name       : " << name         << "\n"
             << "  Email      : " << email        << "\n"
             << "  Phone      : " << phone        << "\n"
             << "  Joined     : " << joinDate     << "\n"
             << "  Borrowed   : " << booksBorrowed
             << " / " << MAX_BORROW << " books\n";
        printLine();
    }
    string serialize() const {
        return to_string(memberId) + "|" + name    + "|" +
               email              + "|" + phone   + "|" +
               joinDate           + "|" + to_string(booksBorrowed);
    }

    static Member deserialize(const string& line) {
        auto f = splitPipe(line);
        if (f.size() < 6) throw runtime_error("Corrupt member record.");
        Member m;
        m.memberId      = stoi(f[0]);
        m.name          = f[1];
        m.email         = f[2];
        m.phone         = f[3];
        m.joinDate      = f[4];
        m.booksBorrowed = stoi(f[5]);
        return m;
    }
};

class BorrowRecord {
public:
    int    recordId;
    int    memberId;
    int    bookId;
    string issueDate;
    string dueDate;
    string returnDate;    
    double fine;

    BorrowRecord() : recordId(0), memberId(0), bookId(0), fine(0.0) {}

    BorrowRecord(int rid, int mid, int bid)
        : recordId(rid), memberId(mid), bookId(bid),
          issueDate(todayStr()), fine(0.0) {
        time_t t = time(nullptr) + (long long)Config::LENDING_DAYS * 86400;
        char buf[11];
        strftime(buf, sizeof(buf), "%Y-%m-%d", localtime(&t));
        dueDate = string(buf);
    }

    bool isReturned() const { return !returnDate.empty(); }

    double computeFine() const {
        string checkDate = isReturned() ? returnDate : todayStr();
        int overdue = daysBetween(dueDate, checkDate);
        return (overdue > 0) ? overdue * Config::FINE_PER_DAY : 0.0;
    }

    void markReturned() {
        returnDate = todayStr();
        fine       = computeFine();
    }

    void print() const {
        string status = isReturned() ? "Returned (" + returnDate + ")" : "Active";
        cout << "  " << left
             << setw(5)  << recordId
             << setw(8)  << memberId
             << setw(8)  << bookId
             << setw(13) << issueDate
             << setw(13) << dueDate
             << setw(20) << status;
        if (fine > 0)
            cout << "Fine: Rs." << fixed << setprecision(2) << fine;
        cout << "\n";
    }

    string serialize() const {
        return to_string(recordId)  + "|" +
               to_string(memberId)  + "|" +
               to_string(bookId)    + "|" +
               issueDate            + "|" +
               dueDate              + "|" +
               returnDate           + "|" +
               to_string(fine);
    }

    static BorrowRecord deserialize(const string& line) {
        auto f = splitPipe(line);
        if (f.size() < 7) throw runtime_error("Corrupt borrow record.");
        BorrowRecord r;
        r.recordId   = stoi(f[0]);
        r.memberId   = stoi(f[1]);
        r.bookId     = stoi(f[2]);
        r.issueDate  = f[3];
        r.dueDate    = f[4];
        r.returnDate = f[5];
        r.fine       = stod(f[6]);
        return r;
    }
};

class Library {
private:
    vector<Book>         books;
    vector<Member>       members;
    vector<BorrowRecord> records;

    int nextBookId   = 1001;
    int nextMemberId = 2001;
    int nextRecordId = 3001;
    Book* findBook(int id) {
        for (auto& b : books)
            if (b.getId() == id) return &b;
        return nullptr;
    }

    Member* findMember(int id) {
        for (auto& m : members)
            if (m.getId() == id) return &m;
        return nullptr;
    }
    template<typename T>
    void saveAll(const string& file, const vector<T>& vec) {
        ofstream out(file);
        if (!out) throw runtime_error("Cannot write to: " + file);
        for (const auto& item : vec)
            out << item.serialize() << "\n";
    }

    template<typename T>
    vector<T> loadAll(const string& file) {
        vector<T> vec;
        ifstream in(file);
        string line;
        while (getline(in, line))
            if (!line.empty())
                vec.push_back(T::deserialize(line));
        return vec;
    }

    void refreshIds() {
        for (const auto& b : books)
            nextBookId   = max(nextBookId,   b.getId() + 1);
        for (const auto& m : members)
            nextMemberId = max(nextMemberId, m.getId() + 1);
        for (const auto& r : records)
            nextRecordId = max(nextRecordId, r.recordId + 1);
    }

    void saveBooks()   { saveAll(Config::BOOKS_FILE,   books);   }
    void saveMembers() { saveAll(Config::MEMBERS_FILE, members); }
    void saveRecords() { saveAll(Config::BORROW_FILE,  records); }

    void addBook() {
        printHeader("ADD NEW BOOK");
        string title, author, publisher;
        int year, copies;

        cin.ignore();
        cout << "  Title       : "; getline(cin, title);
        cout << "  Author      : "; getline(cin, author);
        cout << "  Publisher   : "; getline(cin, publisher);
        year   = readInt("  Year        : ", 1000, 2100);
        copies = readInt("  No. Copies  : ", 1, 100);

        books.emplace_back(nextBookId++, title, author, publisher, year, copies);
        saveBooks();
        cout << "\n  [✔] Book added with ID: " << (nextBookId - 1) << "\n";
    }

    void listAllBooks() {
        printHeader("ALL BOOKS");
        if (books.empty()) { cout << "  No books in the library yet.\n"; return; }
        cout << "  " << left
             << setw(5) << "ID" << setw(30) << "Title"
             << setw(20) << "Author" << "Availability\n";
        printLine();
        for (const auto& b : books) b.printSummary();
        printLine();
    }

    void searchBooks() {
        printHeader("SEARCH BOOKS");
        cout << "  [1] Search by Title\n"
             << "  [2] Search by Author\n"
             << "  Choice: ";
        int ch = readInt("", 1, 2);

        string query;
        cin.ignore();
        cout << "  Enter keyword: "; getline(cin, query);

        vector<Book*> results;
        for (auto& b : books)
            if ((ch == 1 && b.matchesTitle(query)) ||
                (ch == 2 && b.matchesAuthor(query)))
                results.push_back(&b);

        if (results.empty()) {
            cout << "  No books found matching \"" << query << "\".\n";
            return;
        }
        cout << "\n  Found " << results.size() << " result(s):\n";
        printLine();
        for (const auto* b : results) b->printDetailed();
    }
    void addMember() {
        printHeader("REGISTER NEW MEMBER");
        string name, email, phone;
        cin.ignore();
        cout << "  Full Name   : "; getline(cin, name);
        cout << "  Email       : "; getline(cin, email);
        cout << "  Phone       : "; getline(cin, phone);

        members.emplace_back(nextMemberId++, name, email, phone);
        saveMembers();
        cout << "\n  [✔] Member registered with ID: " << (nextMemberId - 1) << "\n";
    }

    void listAllMembers() {
        printHeader("ALL MEMBERS");
        if (members.empty()) { cout << "  No members registered yet.\n"; return; }
        cout << "  " << left
             << setw(6) << "ID" << setw(25) << "Name"
             << setw(25) << "Email" << "Borrowed\n";
        printLine();
        for (const auto& m : members) m.printSummary();
        printLine();
    }

    void issueBook() {
        printHeader("ISSUE BOOK");
        int mid = readInt("  Member ID : ");
        int bid = readInt("  Book ID   : ");

        Member* mem = findMember(mid);
        Book*   bk  = findBook(bid);

        if (!mem) { cout << "  [!] Member not found.\n"; return; }
        if (!bk)  { cout << "  [!] Book not found.\n";   return; }
        if (!mem->canBorrow()) {
            cout << "  [!] Member has reached the borrow limit (3 books).\n"; return;
        }
        if (!bk->issueOne()) {
            cout << "  [!] No copies available right now.\n"; return;
        }

        records.emplace_back(nextRecordId++, mid, bid);
        mem->incrementBorrow();

        saveBooks(); saveMembers(); saveRecords();

        BorrowRecord& r = records.back();
        cout << "\n  [✔] Book issued successfully!\n"
             << "  Record ID  : " << r.recordId   << "\n"
             << "  Issue Date : " << r.issueDate  << "\n"
             << "  Due Date   : " << r.dueDate    << "\n"
             << "  Please return by due date to avoid fine of Rs."
             << Config::FINE_PER_DAY << "/day.\n";
    }

    void returnBook() {
        printHeader("RETURN BOOK");
        int rid = readInt("  Borrow Record ID : ");

        BorrowRecord* rec = nullptr;
        for (auto& r : records)
            if (r.recordId == rid && !r.isReturned()) { rec = &r; break; }

        if (!rec) {
            cout << "  [!] Active borrow record not found.\n"; return;
        }

        rec->markReturned();

        Book*   bk  = findBook(rec->bookId);
        Member* mem = findMember(rec->memberId);
        if (bk)  bk->returnOne();
        if (mem) mem->decrementBorrow();

        saveBooks(); saveMembers(); saveRecords();

        cout << "\n  [✔] Book returned successfully!\n"
             << "  Return Date : " << rec->returnDate << "\n";
        if (rec->fine > 0)
            cout << "  Late Fine   : Rs." << fixed << setprecision(2)
                 << rec->fine << "  (please pay at the counter)\n";
        else
            cout << "  No fine. Thank you for returning on time!\n";
    }

    void viewBorrowRecords() {
        printHeader("BORROW RECORDS");
        int choice = readInt(
            "  [1] All records\n  [2] By Member ID\n  [3] Active only\n  Choice: ",
            1, 3);

        vector<BorrowRecord*> toShow;

        if (choice == 1) {
            for (auto& r : records) toShow.push_back(&r);
        } else if (choice == 2) {
            int mid = readInt("  Member ID: ");
            for (auto& r : records)
                if (r.memberId == mid) toShow.push_back(&r);
        } else {
            for (auto& r : records)
                if (!r.isReturned()) toShow.push_back(&r);
        }

        if (toShow.empty()) { cout << "  No records found.\n"; return; }

        cout << "\n  " << left
             << setw(5) << "RID" << setw(8) << "MID"
             << setw(8) << "BID" << setw(13) << "Issue"
             << setw(13) << "Due" << setw(20) << "Status" << "Fine\n";
        printLine();
        for (const auto* r : toShow) r->print();
        printLine();
    }

    void bookMenu() {
        int ch;
        do {
            cout << "\n  ── Book Management ──────────────\n"
                 << "  [1] Add Book\n"
                 << "  [2] List All Books\n"
                 << "  [3] Search by Title / Author\n"
                 << "  [0] Back\n";
            ch = readInt("  Choice: ", 0, 3);
            switch (ch) {
                case 1: addBook();      break;
                case 2: listAllBooks(); break;
                case 3: searchBooks();  break;
            }
        } while (ch != 0);
    }

    void memberMenu() {
        int ch;
        do {
            cout << "\n  ── Member Management ────────────\n"
                 << "  [1] Register Member\n"
                 << "  [2] List All Members\n"
                 << "  [0] Back\n";
            ch = readInt("  Choice: ", 0, 2);
            switch (ch) {
                case 1: addMember();     break;
                case 2: listAllMembers();break;
            }
        } while (ch != 0);
    }

public:
    Library() {
#ifdef _WIN32
        system("mkdir lib_data 2>nul");
#else
        system("mkdir -p lib_data");
#endif
        try { books   = loadAll<Book>        (Config::BOOKS_FILE);   } catch (...) {}
        try { members = loadAll<Member>      (Config::MEMBERS_FILE); } catch (...) {}
        try { records = loadAll<BorrowRecord>(Config::BORROW_FILE);  } catch (...) {}
        refreshIds();
    }

    void run() {
        int choice;
        do {
            printHeader("LIBRARY MANAGEMENT SYSTEM");
            cout << "  [1] Book Management\n"
                 << "  [2] Member Management\n"
                 << "  [3] Issue Book\n"
                 << "  [4] Return Book\n"
                 << "  [5] View Borrow Records\n"
                 << "  [0] Exit\n";
            printLine();
            choice = readInt("  Your choice: ", 0, 5);

            switch (choice) {
                case 1: bookMenu();         break;
                case 2: memberMenu();       break;
                case 3: issueBook();        break;
                case 4: returnBook();       break;
                case 5: viewBorrowRecords();break;
                case 0:
                    printLine('=');
                    cout << "  Thank you for using the Library System. Goodbye!\n";
                    printLine('=');
                    break;
            }

            if (choice != 0) {
                cout << "\n  Press ENTER to continue...";
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                if (cin.peek() != '\n') cin.ignore();
            }

        } while (choice != 0);
    }
};

int main() {
    try {
        Library lib;
        lib.run();
    } catch (const exception& e) {
        cerr << "\n  [FATAL] " << e.what() << "\n";
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}