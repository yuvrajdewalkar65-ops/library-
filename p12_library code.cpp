// Practical 12 | Mini Project: Library Management System (console application)
// Student: Sangram Kachare | URN: E25B000232 | B.Tech CSE, Division E
// Uses: OOP (encapsulation, inheritance, polymorphism), STL (map, vector), exceptions, CSV file I/O.

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

// ======= Exceptions =======
class LibraryError : public runtime_error {
public:
    explicit LibraryError(const string& m) : runtime_error(m) {}
};

class BookNotFound : public LibraryError {
public:
    explicit BookNotFound(int id)
        : LibraryError("Book ID " + to_string(id) + " not found") {}
};

class MemberNotFound : public LibraryError {
public:
    explicit MemberNotFound(int id)
        : LibraryError("Member ID " + to_string(id) + " not found") {}
};

class BookUnavailable : public LibraryError {
public:
    explicit BookUnavailable(const string& t)
        : LibraryError("'" + t + "' is already issued") {}
};

class LimitReached : public LibraryError {
public:
    LimitReached(const string& who, int limit)
        : LibraryError(who + " has reached the limit of " + to_string(limit) + " books") {}
};

class NotIssued : public LibraryError {
public:
    explicit NotIssued(const string& t)
        : LibraryError("'" + t + "' is not currently issued") {}
};

// ======= Book =======
class Book {
    int id_;
    string title_, author_;
    int issuedTo_; // 0 = available, otherwise member ID

public:
    Book(int id, string title, string author, int issuedTo = 0)
        : id_(id), title_(std::move(title)), author_(std::move(author)), issuedTo_(issuedTo) {}

    int id() const { return id_; }
    const string& title() const { return title_; }
    const string& author() const { return author_; }
    int issuedTo() const { return issuedTo_; }
    bool available() const { return issuedTo_ == 0; }

    void issue(int memberId) { issuedTo_ = memberId; }
    void giveBack() { issuedTo_ = 0; }

    string toCSV() const {
        return to_string(id_) + "," + title_ + "," + author_ + "," + to_string(issuedTo_);
    }
};

// ======= Member hierarchy (inheritance + polymorphism) =======
class Member {
    int id_;
    string name_;

public:
    Member(int id, string name) : id_(id), name_(std::move(name)) {}
    virtual ~Member() = default;

    int id() const { return id_; }
    const string& name() const { return name_; }

    virtual int maxBooks() const = 0;
    virtual int loanDays() const = 0;
    virtual string type() const = 0;
};

class StudentMember : public Member {
public:
    using Member::Member;
    int maxBooks() const override { return 2; }
    int loanDays() const override { return 14; }
    string type() const override { return "student"; }
};

class FacultyMember : public Member {
public:
    using Member::Member;
    int maxBooks() const override { return 5; }
    int loanDays() const override { return 30; }
    string type() const override { return "faculty"; }
};

// ======= Library (STL containers + file I/O) =======
class Library {
    map<int, Book> books_; // ordered by book ID
    map<int, unique_ptr<Member>> members_;
    string bookFile_, memberFile_;

    static string lower(string s) {
        transform(s.begin(), s.end(), s.begin(),
                  [](unsigned char c) { return static_cast<char>(tolower(c)); });
        return s;
    }

    int borrowedBy(int memberId) const {
        return static_cast<int>(count_if(books_.begin(), books_.end(),
            [&](const auto& kv) { return kv.second.issuedTo() == memberId; }));
    }

    const Member& member(int id) const {
        auto it = members_.find(id);
        if (it == members_.end()) throw MemberNotFound(id);
        return *it->second;
    }

    Book& book(int id) {
        auto it = books_.find(id);
        if (it == books_.end()) throw BookNotFound(id);
        return it->second;
    }

public:
    Library(string bookFile, string memberFile)
        : bookFile_(std::move(bookFile)), memberFile_(std::move(memberFile)) {}

    // load data from CSV; bad lines are reported and skipped
    void load() {
        ifstream bf(bookFile_);
        if (!bf) {
            cout << "[Info] " << bookFile_ << " not found. Starting with an empty catalogue.\n";
        } else {
            string line;
            int n = 0;
            getline(bf, line); // skip header
            while (getline(bf, line)) {
                ++n;
                if (line.empty()) continue;
                try {
                    stringstream ss(line);
                    string id, t, a, who;
                    if (!getline(ss, id, ',') || !getline(ss, t, ',') ||
                        !getline(ss, a, ',') || !getline(ss, who)) {
                        throw invalid_argument("expected 4 fields");
                    }
                    int bid = stoi(id);
                    books_.emplace(bid, Book(bid, t, a, stoi(who)));
                } catch (const exception& e) {
                    cout << "[Warning] " << bookFile_ << " line " << n + 1
                         << " skipped: " << e.what() << "\n";
                }
            }
        }

        ifstream mf(memberFile_);
        if (!mf) {
            cout << "[Info] " << memberFile_ << " not found. No members loaded.\n";
        } else {
            string line;
            int n = 0;
            getline(mf, line); // skip header
            while (getline(mf, line)) {
                ++n;
                if (line.empty()) continue;
                try {
                    stringstream ss(line);
                    string id, name, type;
                    if (!getline(ss, id, ',') || !getline(ss, name, ',') || !getline(ss, type)) {
                        throw invalid_argument("expected 3 fields");
                    }
                    int mid = stoi(id);
                    if (type == "student")
                        members_[mid] = make_unique<StudentMember>(mid, name);
                    else if (type == "faculty")
                        members_[mid] = make_unique<FacultyMember>(mid, name);
                    else
                        throw invalid_argument("unknown member type '" + type + "'");
                } catch (const exception& e) {
                    cout << "[Warning] " << memberFile_ << " line " << n + 1
                         << " skipped: " << e.what() << "\n";
                }
            }
        }

        cout << "Loaded " << books_.size() << " books and " << members_.size() << " members.\n";
    }

    void save() const {
        ofstream bf(bookFile_);
        if (!bf) throw LibraryError("Cannot write to " + bookFile_);
        bf << "id,title,author,issued_to\n";
        for (const auto& kv : books_) bf << kv.second.toCSV() << "\n";
        if (!bf) throw LibraryError("Error while writing " + bookFile_);
        cout << "Saved " << books_.size() << " books to " << bookFile_ << "\n";
    }

    // operations
    int addBook(string title, string author) {
        replace(title.begin(), title.end(), ',', ';'); // commas would break the CSV format
        replace(author.begin(), author.end(), ',', ';');
        int id = books_.empty() ? 101 : books_.rbegin()->first + 1;
        books_.emplace(id, Book(id, title, author));
        return id;
    }

    vector<const Book*> search(const string& keyword) const {
        vector<const Book*> found;
        string k = lower(keyword);
        for (const auto& kv : books_) {
            if (lower(kv.second.title()).find(k) != string::npos ||
                lower(kv.second.author()).find(k) != string::npos) {
                found.push_back(&kv.second);
            }
        }
        return found;
    }

    void issueBook(int bookId, int memberId) {
        Book& b = book(bookId);
        const Member& m = member(memberId);
        if (!b.available()) throw BookUnavailable(b.title());
        if (borrowedBy(memberId) >= m.maxBooks()) throw LimitReached(m.name(), m.maxBooks());
        b.issue(memberId);
        cout << "Issued '" << b.title() << "' to " << m.name() << " (" << m.type()
             << "). Due in " << m.loanDays() << " days.\n";
    }

    void returnBook(int bookId) {
        Book& b = book(bookId);
        if (b.available()) throw NotIssued(b.title());
        cout << "'" << b.title() << "' returned by " << member(b.issuedTo()).name() << ".\n";
        b.giveBack();
    }

    void printBook(const Book& b) const {
        cout << "  " << left << setw(5) << b.id()
             << setw(32) << b.title().substr(0, 30)
             << setw(24) << b.author().substr(0, 22)
             << (b.available() ? string("Available") : "Issued to #" + to_string(b.issuedTo()))
             << "\n";
    }

    void listBooks() const {
        cout << "  " << left << setw(5) << "ID" << setw(32) << "Title"
             << setw(24) << "Author" << "Status\n";
        cout << "  " << string(72, '-') << "\n";
        for (const auto& kv : books_) printBook(kv.second);
    }

    void listMembers() const {
        for (const auto& kv : members_) {
            const Member& m = *kv.second;
            cout << "  #" << m.id() << " " << left << setw(20) << m.name()
                 << setw(9) << m.type() << " limit " << m.maxBooks()
                 << ", holds " << borrowedBy(m.id()) << "\n";
        }
    }
};

// ======= Console helpers =======
int readInt(const string& prompt) {
    while (true) {
        cout << prompt;
        string line;
        if (!getline(cin, line)) throw runtime_error("input closed");
        try {
            size_t pos = 0;
            int v = stoi(line, &pos);
            if (pos == line.size()) return v;
        } catch (const exception&) {}
        cout << "Invalid number, please try again.\n";
    }
}

string readText(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) throw runtime_error("input closed");
    return s;
}

int main() {
    cout << "===== Library Management System =====\n";
    Library lib("books.csv", "members.csv");
    lib.load();

    try {
        while (true) {
            cout << "\n1 Add book  2 Search  3 List books  4 Issue  5 Return  6 Members  0 Save & Exit\n";
            int choice = readInt("Choice: ");
            try {
                switch (choice) {
                    case 1: {
                        string t = readText("Title: ");
                        string a = readText("Author: ");
                        if (t.empty() || a.empty())
                            throw LibraryError("Title and author cannot be empty");
                        cout << "Added with ID " << lib.addBook(t, a) << "\n";
                        break;
                    }
                    case 2: {
                        auto found = lib.search(readText("Search keyword: "));
                        cout << found.size() << " match(es)\n";
                        for (const Book* b : found) lib.printBook(*b);
                        break;
                    }
                    case 3:
                        lib.listBooks();
                        break;
                    case 4: {
                        int b = readInt("Book ID: ");
                        int m = readInt("Member ID: ");
                        lib.issueBook(b, m);
                        break;
                    }
                    case 5:
                        lib.returnBook(readInt("Book ID: "));
                        break;
                    case 6:
                        lib.listMembers();
                        break;
                    case 0:
                        lib.save();
                        cout << "Goodbye!\n";
                        return 0;
                    default:
                        cout << "Unknown option.\n";
                }
            } catch (const LibraryError& e) {
                // application errors: show message, keep running
                cout << "[Error] " << e.what() << "\n";
            }
        }
    } catch (const exception& e) {
        // input closed or file error: save what we have
        cout << "\n[Fatal] " << e.what() << "\n";
        try { lib.save(); } catch (const exception&) {}
        return 1;
    }
}
