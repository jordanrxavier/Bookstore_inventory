#ifndef BOOKSTORE_TYPES_H
#define BOOKSTORE_TYPES_H

#include <string>
#include <stdexcept>
using namespace std;

// Holds one row from monthly-sales-history.csv
struct SalesRecord {
    string month;
    int year;
    string isbn;
    int totalUnitsSold;
    double totalRevenue;

    SalesRecord(string mo, int yr, string i, int units, double rev) {
        month = mo;
        year = yr;
        isbn = i;
        totalUnitsSold = units;
        totalRevenue = rev;
    }
};

// Thrown when a book ISBN is not found in the catalog
class BookNotFoundException : public exception {
private:
    string message;
public:
    BookNotFoundException(const string& isbn) {
        message = "Book not found: ISBN " + isbn;
    }
    const char* what() const noexcept override {
        return message.c_str();
    }
};

// Thrown when a book has insufficient stock for an operation
class InsufficientStockException : public exception {
private:
    string message;
public:
    InsufficientStockException(const string& title, int requested, int available) {
        message = "Insufficient stock for \"" + title + "\": requested "
                  + to_string(requested) + ", available " + to_string(available);
    }
    const char* what() const noexcept override {
        return message.c_str();
    }
};

#endif