#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
using namespace std;

class Book {
public:
    string title;
    string author;
    int pages;
    string id;
    bool borrowed;

    void display() {
        cout << "\nTitle: " << title << endl;
        cout << "Author: " << author << endl;
        cout << "Pages: " << pages << endl;
        cout << "ID: " << id << endl;

        if (borrowed) {
            cout << "Status: Borrowed" << endl;
        }
        else {
            cout << "Status: Available" << endl;
        }
    }
};

vector<Book> loadBooks() {
    vector<Book> books;
    ifstream file("bookData.txt");
    string line;

    while (getline(file, line)) {
        stringstream ss(line);
        string title, author, pagesText, id, status;
        int pages;

        getline(ss, title, ',');
        getline(ss, author, ',');
        getline(ss, pagesText, ',');
        getline(ss, id, ',');
        getline(ss, status);

        stringstream pageStream(pagesText);

        if (!(pageStream >> pages)) {
            continue;
        }

        Book book;
        book.title = title;
        book.author = author;
        book.pages = pages;
        book.id = id;

        book.borrowed = (status == "Borrowed" ||
                         status == "Yes" ||
                         status == "1");

        books.push_back(book);
    }

    file.close();
    return books;
}

void saveBooks(vector<Book> books) {
    ofstream file("bookData.txt");

    for (int i = 0; i < books.size(); i++) {
        file << books[i].title << ","
             << books[i].author << ","
             << books[i].pages << ","
             << books[i].id << ",";

        if (books[i].borrowed) {
            file << "Borrowed";
        }
        else {
            file << "Available";
        }

        file << endl;
    }

    file.close();
}

void viewAllBooks(vector<Book> books) {
    for (int i = 0; i < books.size(); i++) {
        books[i].display();
    }
}
int findBook(vector<Book> books, string id) {
    for (int i = 0; i < books.size(); i++) {
        if (books[i].id == id) {
            return i;
        }
    }

    return -1;
}

int main() {
    vector<Book> books = loadBooks();

    if (books.empty()) {
        cout << "No books found. Check bookData.txt." << endl;
        return 1;
    }

    int choice;
    string id;

    while (true) {
        cout << "\n===== BOOK MANAGER =====" << endl;
        cout << "1. View all books" << endl;
        cout << "2. View an individual book" << endl;
        cout << "3. Borrow a book" << endl;
        cout << "4. Return a book" << endl;
        cout << "5. Exit" << endl;
        cout << "Enter your choice: ";
        cin >> choice;

        if (choice == 1) {
            viewAllBooks(books);
        }
        else if (choice == 2) {
            cout << "Enter book ID: ";
            cin >> id;

            int index = findBook(books, id);

            if (index != -1) {
                books[index].display();
            }
            else {
                cout << "Book not found." << endl;
            }
        }
        else if (choice == 3) {
            cout << "Enter book ID to borrow: ";
            cin >> id;

            int index = findBook(books, id);

            if (index == -1) {
                cout << "Book not found." << endl;
            }
            else if (books[index].borrowed) {
                cout << "This book is already borrowed." << endl;
            }
            else {
                books[index].borrowed = true;
                saveBooks(books);
                cout << "Book borrowed successfully." << endl;
            }
        }
        else if (choice == 4) {
            cout << "Enter book ID to return: ";
            cin >> id;

            int index = findBook(books, id);

            if (index == -1) {
                cout << "Book not found." << endl;
            }
            else if (!books[index].borrowed) {
                cout << "This book is already available." << endl;
            }
            else {
                books[index].borrowed = false;
                saveBooks(books);
                cout << "Book returned successfully." << endl;
            }
        }
        else if (choice == 5) {
            cout << "Goodbye!" << endl;
            break;
        }
        else {
            cout << "Invalid choice. Try again." << endl;
        }
    }

    return 0;
}