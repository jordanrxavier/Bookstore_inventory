#include <iostream>
#include <string>
#include "Book.h"
using namespace std;

// default constructor
Book::Book() {
    author = "";
    title = "";
    publicationYear = 0;
    isbn = "";
    price = 0.0;
    originalPrice = 0.0;
    quantity = 0;
    category = Category::CLASSIC_FICTION;
}

// initializing constructor
Book::Book(string a, string t, int y, string i, double p, int q, Category c) {
    author = a;
    title = t;
    publicationYear = y;
    price = p;
    originalPrice = p;
    quantity = q;
    category = c;
    isbn = i;
}

// getters
string Book::getAuthor() const {
    return author;
}

string Book::getTitle() const {
    return title;
}

int Book::getYear() const {
    return publicationYear;
}

string Book::getISBN() const {
    return isbn;
}

double Book::getPrice() const {
    return price;
}

double Book::getOriginalPrice() const {
    return originalPrice;
}

int Book::getQuantity() const {
    return quantity;
}

Category Book::getCategory() const {
    return category;
}

// returns category as a string
string Book::getCategoryString() const {
    if (category == Category::CLASSIC_FICTION) return "Classic Fiction";
    if (category == Category::CONTEMPORARY_FICTION) return "Contemporary Fiction";
    return "Nonfiction";
}

// setters
void Book::setPrice(double p) {
    price = p;
}

void Book::setOriginalPrice(double p) {
    originalPrice = p;
}

void Book::setQuantity(int q) {
    quantity = q;
}

// prints book info
void Book::print() const {
    cout << "Title:    " << title << endl;
    cout << "Author:   " << author << endl;
    cout << "Year:     " << publicationYear << endl;
    cout << "ISBN:     " << isbn << endl;
    cout << "Price:    $" << price;
    if (price != originalPrice) {
        cout << " (was $" << originalPrice << ")";
    }
    cout << endl;
    cout << "Stock:    " << quantity << endl;
    cout << "Category: " << getCategoryString() << endl;
}