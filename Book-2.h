#ifndef BOOK_H
#define BOOK_H

#include <string>
using namespace std;

// Book category enum
enum class Category {
    CLASSIC_FICTION,
    CONTEMPORARY_FICTION,
    NONFICTION
};

class Book {
private:
    string author;
    string title;
    int publicationYear;
    string isbn;
    double price;
    int quantity;
    Category category;
    double originalPrice;

public:
    Book();
    Book(string a, string t, int y, string i, double p, int q, Category c);

    string getAuthor() const;
    string getTitle() const;
    int getYear() const;
    string getISBN() const;
    double getPrice() const;
    double getOriginalPrice() const;
    int getQuantity() const;
    Category getCategory() const;
    string getCategoryString() const;

    void setPrice(double p);
    void setOriginalPrice(double p);
    void setQuantity(int q);

    void print() const;
};

#endif