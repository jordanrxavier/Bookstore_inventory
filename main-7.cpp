/*
Jordan Xavier
Reflection:
This project was a loong one. Getting the file loading to work with
three separate CSVs while keeping everything connected to the sales
data took a lot of trial and error. The STL algorithms were the part
I learned the most from. The hardest part was getting the map structure
right so that at() and contains() behaved the way I expected. I appreciate
that this was given as a final project instead of all in one big test 
I another projecy to add into my portfolio now! Thank you for that.
*/

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <map>
#include <vector>
#include <algorithm>
#include <numeric>
#include <iomanip>
#include <stdexcept>
#include "Book.h"
#include "BookstoreTypes.h"
using namespace std;

// loads all three book files into catalog and builds a separate isbn-only lookup map
void loadAllBooks(map<string, Book>& catalog, map<string, string>& isbnIndex) {

    // pair each filename with its category so we can loop over all three in one place
    vector<pair<string, Category>> files = {
        {"classic-books.txt",          Category::CLASSIC_FICTION},
        {"contemporary-books.txt",     Category::CONTEMPORARY_FICTION},
        {"nonfiction-bestsellers.txt", Category::NONFICTION}
    };

    // structured binding unpacks each pair cleanly instead of using .first/.second
    for (auto& [filename, cat] : files) {
        ifstream file(filename);
        if (!file.is_open()) {
            // throw so main's catch block handles it — keeps error handling in one place
            throw runtime_error("Could not open file: " + filename);
        }

        string line;
        getline(file, line); // skip the header row before the loop starts

        while (getline(file, line)) {
            stringstream ss(line);
            string isbn, title, author, year, price, qty;

            // read each comma-separated field as a string first,
            // so a bad value only skips that one row instead of crashing the whole load
            getline(ss, isbn,   ',');
            getline(ss, title,  ',');
            getline(ss, author, ',');
            getline(ss, year,   ',');
            getline(ss, price,  ',');
            getline(ss, qty,    ',');

            try {
                // stoi/stod throw invalid_argument if the field isn't a valid number
                int    y = stoi(year);
                double p = stod(price);
                int    q = stoi(qty);

                // composite key (isbn + title) avoids collisions between different editions
                // that share the same ISBN; numeric suffix handles any remaining duplicates
                string key = isbn + title;
                if (catalog.contains(key)) {
                    int suffix = 1;
                    while (catalog.contains(key + to_string(suffix))) {
                        suffix++;
                    }
                    key = key + to_string(suffix);
                }

                // try_emplace builds the Book directly in the map — no extra copy
                catalog.try_emplace(key, author, title, y, isbn, p, q, cat);

                // isbnIndex lets us look up a book by bare ISBN without scanning the whole catalog
                isbnIndex.try_emplace(isbn, key);
            }
            catch (const invalid_argument& e) {
                // bad numeric field — print a warning and move on to the next row
                cerr << "Skipping malformed row in " << filename << ": " << line << endl;
            }
        }
        file.close();
    }
    cout << "Books loaded. Total catalog entries: " << catalog.size() << endl;
}

// reads monthly-sales-history.txt and fills the sales vector with one record per row
void loadSalesData(vector<SalesRecord>& sales) {
    ifstream file("monthly-sales-history.txt");
    if (!file.is_open()) {
        throw runtime_error("Could not open file: monthly-sales-history.txt");
    }

    string line;
    getline(file, line); // skip header

    while (getline(file, line)) {
        stringstream ss(line);
        string month, year, isbn, units, revenue;

        getline(ss, month,   ',');
        getline(ss, year,    ',');
        getline(ss, isbn,    ',');
        getline(ss, units,   ',');
        getline(ss, revenue, ',');

        try {
            // emplace_back constructs the SalesRecord in-place — avoids a copy vs push_back
            sales.emplace_back(month, stoi(year), isbn, stoi(units), stod(revenue));
        }
        catch (const invalid_argument& e) {
            cerr << "Skipping malformed sales row: " << line << endl;
        }
    }
    file.close();
    cout << "Sales data loaded. Records: " << sales.size() << endl;
}

// menu 1 — prints total units, total value, and title count per category
void displayInventoryStats(const map<string, Book>& catalog) {

    // copy map values into a vector so we can pass iterators to STL algorithms
    vector<Book> books;
    for (const auto& [key, book] : catalog) {
        books.push_back(book);
    }

    // accumulate sums up all quantities by adding getQuantity() at each step
    int totalUnits = accumulate(books.begin(), books.end(), 0,
        [](int sum, const Book& b) {
            return sum + b.getQuantity();
        });

    // same idea — starting value is 0.0 (double) so the result stays a double
    double totalValue = accumulate(books.begin(), books.end(), 0.0,
        [](double sum, const Book& b) {
            return sum + (b.getPrice() * b.getQuantity());
        });

    // count_if counts how many books match each category — one call per category
    int classicCount = count_if(books.begin(), books.end(),
        [](const Book& b) { return b.getCategory() == Category::CLASSIC_FICTION; });

    int contemporaryCount = count_if(books.begin(), books.end(),
        [](const Book& b) { return b.getCategory() == Category::CONTEMPORARY_FICTION; });

    int nonfictionCount = count_if(books.begin(), books.end(),
        [](const Book& b) { return b.getCategory() == Category::NONFICTION; });

    cout << fixed << setprecision(2);
    cout << "\n=== Inventory Statistics ===" << endl;
    cout << "Total catalog entries: " << catalog.size() << endl;
    cout << "Total units in stock:  " << totalUnits << endl;
    cout << "Total inventory value: $" << totalValue << endl;
    cout << "\nBy category:" << endl;
    cout << "  Classic Fiction:        " << classicCount << " titles" << endl;
    cout << "  Contemporary Fiction:   " << contemporaryCount << " titles" << endl;
    cout << "  Nonfiction:             " << nonfictionCount << " titles" << endl;
}

// menu 2 — looks up a book by ISBN using two maps so we don't scan the whole catalog
void findByISBN(const map<string, Book>& catalog, const map<string, string>& isbnIndex) {
    string isbn;
    cout << "Enter ISBN: ";
    getline(cin, isbn);
    try {
        // isbnIndex gives us the composite catalog key, then we fetch the Book with at()
        // at() throws out_of_range if the key doesn't exist — caught below
        string key = isbnIndex.at(isbn);
        catalog.at(key).print();
    }
    catch (const out_of_range&) {
        cerr << "Book error: Book not found: ISBN " << isbn << endl;
    }
}

// menu 3 — collects all books by a given author using repeated find_if calls
void findByAuthor(const map<string, Book>& catalog) {
    string author;
    cout << "Enter author name: ";
    getline(cin, author);

    vector<Book> books;
    for (const auto& [key, book] : catalog) {
        books.push_back(book);
    }

    vector<Book> results;
    auto it = books.begin();

    // find_if finds one match at a time — we advance past it and search again
    // until we've gone through the whole vector
    while (it != books.end()) {
        it = find_if(it, books.end(),
            [&author](const Book& b) { return b.getAuthor() == author; });
        if (it != books.end()) {
            results.push_back(*it);
            ++it;
        }
    }

    if (results.empty()) {
        cout << "No books found for author: " << author << endl;
        return;
    }

    cout << "\nBooks by " << author << ": " << results.size() << " titles found" << endl;
    // cast to int to avoid a signed/unsigned comparison warning — size() returns size_t
    for (int i = 0; i < (int)results.size(); i++) {
        cout << i + 1 << ". \"" << results[i].getTitle() << "\" ("
             << results[i].getYear() << ") - $"
             << fixed << setprecision(2) << results[i].getPrice() << endl;
    }
}

// menu 4 — sorts the same vector twice: once ascending, once descending
void displaySortedByPrice(const map<string, Book>& catalog) {
    vector<Book> books;
    for (const auto& [key, book] : catalog) {
        books.push_back(book);
    }

    // comparator returns true when a should come before b — less than = ascending
    sort(books.begin(), books.end(),
        [](const Book& a, const Book& b) { return a.getPrice() < b.getPrice(); });

    cout << "\n=== Books Sorted by Price (Low to High) ===" << endl;
    for (const auto& b : books) {
        cout << fixed << setprecision(2)
             << "$" << b.getPrice() << "  "
             << b.getTitle() << " - " << b.getAuthor() << endl;
    }

    // flip to greater than for descending order
    sort(books.begin(), books.end(),
        [](const Book& a, const Book& b) { return a.getPrice() > b.getPrice(); });

    cout << "\n=== Books Sorted by Price (High to Low) ===" << endl;
    for (const auto& b : books) {
        cout << fixed << setprecision(2)
             << "$" << b.getPrice() << "  "
             << b.getTitle() << " - " << b.getAuthor() << endl;
    }
}

// menu 5 — alphabetical sort using string's < operator (lexicographic order)
void displaySortedByTitle(const map<string, Book>& catalog) {
    vector<Book> books;
    for (const auto& [key, book] : catalog) {
        books.push_back(book);
    }

    sort(books.begin(), books.end(),
        [](const Book& a, const Book& b) { return a.getTitle() < b.getTitle(); });

    cout << "\n=== Books Sorted Alphabetically by Title ===" << endl;
    for (const auto& b : books) {
        cout << b.getTitle() << " - " << b.getAuthor() << endl;
    }
}

// menu 6 — numeric sort on publication year (int comparison, same structure as price sort)
void displaySortedByYear(const map<string, Book>& catalog) {
    vector<Book> books;
    for (const auto& [key, book] : catalog) {
        books.push_back(book);
    }

    sort(books.begin(), books.end(),
        [](const Book& a, const Book& b) { return a.getYear() < b.getYear(); });

    cout << "\n=== Books Sorted by Publication Year ===" << endl;
    for (const auto& b : books) {
        cout << b.getYear() << "  " << b.getTitle() << " - " << b.getAuthor() << endl;
    }
}

// menu 7 — finds most/least expensive books and the all-time bestseller by units sold
void displaySalesAnalysis(const map<string, Book>& catalog,
                          const vector<SalesRecord>& sales) {
    if (catalog.empty()) {
        cout << "Catalog is empty. Please load data first." << endl;
        return;
    }

    vector<Book> books;
    for (const auto& [key, book] : catalog) {
        books.push_back(book);
    }

    // max_element / min_element scan once and return an iterator to the matching element
    // same comparator form as sort — return true if a < b for the field we care about
    auto maxIt = max_element(books.begin(), books.end(),
        [](const Book& a, const Book& b) { return a.getPrice() < b.getPrice(); });

    auto minIt = min_element(books.begin(), books.end(),
        [](const Book& a, const Book& b) { return a.getPrice() < b.getPrice(); });

    cout << "\n=== Sales Analysis ===" << endl;
    cout << fixed << setprecision(2);
    cout << "Most expensive: \""  << maxIt->getTitle() << "\" by "
         << maxIt->getAuthor() << " - $" << maxIt->getPrice() << endl;
    cout << "Least expensive: \"" << minIt->getTitle() << "\" by "
         << minIt->getAuthor() << " - $" << minIt->getPrice() << endl;

    if (!sales.empty()) {
        // sum all records into isbn → total units sold, then find the highest entry
        map<string, int> totalSales;
        for (const auto& record : sales) {
            totalSales[record.isbn] += record.totalUnitsSold;
        }

        // max_element on the map compares .second (the unit count) of each entry
        auto bestIt = max_element(totalSales.begin(), totalSales.end(),
            [](auto& a, auto& b) {
                return a.second < b.second;
            });

        // now scan the catalog to get the title/author for that ISBN
        cout << "\nBestselling book (all months):" << endl;
        for (const auto& [key, book] : catalog) {
            if (book.getISBN() == bestIt->first) {
                cout << "  \"" << book.getTitle() << "\" by " << book.getAuthor()
                     << " - " << bestIt->second << " total units sold" << endl;
                break;
            }
        }
    }
}

// menu 8 — lists every book with fewer than 10 copies using count_if and find_if
void showLowStockAlert(const map<string, Book>& catalog) {
    const int THRESHOLD = 10;

    vector<Book> books;
    for (const auto& [key, book] : catalog) {
        books.push_back(book);
    }

    // count_if gives us the total so we can print a summary line up front
    int lowCount = count_if(books.begin(), books.end(),
        [THRESHOLD](const Book& b) { return b.getQuantity() < THRESHOLD; });

    cout << "\nLow Stock Alert (< " << THRESHOLD << " copies): "
         << lowCount << " books found" << endl;

    // repeated find_if to list each low-stock book one at a time
    auto it = books.begin();
    while (it != books.end()) {
        it = find_if(it, books.end(),
            [THRESHOLD](const Book& b) { return b.getQuantity() < THRESHOLD; });
        if (it != books.end()) {
            cout << "  - \"" << it->getTitle() << "\" by "
                 << it->getAuthor() << " (" << it->getQuantity() << " copies)" << endl;
            ++it;
        }
    }
}

// menu 9 — applies 30% or 20% discounts based on May 2025 sales using transform
void applyDiscounts(map<string, Book>& catalog, const vector<SalesRecord>& sales) {
    if (sales.empty()) {
        cout << "Sales data not loaded. Please load data first." << endl;
        return;
    }

    // filter the sales vector down to May 2025 records only
    map<string, int> maySales;
    for (const auto& record : sales) {
        if (record.month == "May" && record.year == 2025) {
            maySales[record.isbn] = record.totalUnitsSold;
        }
    }

    vector<Book> books;
    for (auto& [key, book] : catalog) {
        books.push_back(book);
    }

    // transform applies the lambda to every Book and writes the result back in-place
    // the lambda takes b by value so we can modify it and return the new version
    transform(books.begin(), books.end(), books.begin(),
        [&](Book b) {
            if (maySales.contains(b.getISBN())) {
                int units = maySales.at(b.getISBN());
                if (units <= 2) {
                    b.setOriginalPrice(b.getPrice());
                    b.setPrice(b.getPrice() * 0.70); // CLEARANCE — 30% off
                }
                else if (units <= 5) {
                    b.setOriginalPrice(b.getPrice());
                    b.setPrice(b.getPrice() * 0.80); // SLOWMOVER — 20% off
                }
            }
            return b;
        });

    // write the discounted prices back to the catalog
    // match on ISBN + title because the catalog key is composite
    for (const auto& b : books) {
        for (auto& [key, catalogBook] : catalog) {
            if (catalogBook.getISBN() == b.getISBN() && catalogBook.getTitle() == b.getTitle()) {
                if (b.getPrice() != b.getOriginalPrice()) {
                    catalogBook.setOriginalPrice(b.getOriginalPrice());
                    catalogBook.setPrice(b.getPrice());
                }
                break;
            }
        }
    }

    // count_if tallies how many books fell into each discount tier
    int clearanceCount = count_if(books.begin(), books.end(),
        [&maySales](const Book& b) {
            return maySales.contains(b.getISBN())
                && maySales.at(b.getISBN()) <= 2
                && b.getPrice() != b.getOriginalPrice();
        });

    int slowmoverCount = count_if(books.begin(), books.end(),
        [&maySales](const Book& b) {
            return maySales.contains(b.getISBN())
                && maySales.at(b.getISBN()) >= 3
                && maySales.at(b.getISBN()) <= 5
                && b.getPrice() != b.getOriginalPrice();
        });

    cout << fixed << setprecision(2);
    cout << "\nDiscount Analysis (based on May 2025 sales):" << endl;
    cout << "CLEARANCE (30% off): " << clearanceCount << " books qualified" << endl;
    cout << "SLOWMOVER (20% off): " << slowmoverCount << " books qualified" << endl;

    for (const auto& [key, book] : catalog) {
        if (book.getPrice() != book.getOriginalPrice()) {
            int units = maySales.contains(book.getISBN()) ? maySales.at(book.getISBN()) : 0;
            string tier = (units <= 2) ? "CLEARANCE" : "SLOWMOVER";
            cout << "\n  \"" << book.getTitle() << "\" by " << book.getAuthor() << endl;
            cout << "  Original Price: $" << book.getOriginalPrice() << endl;
            cout << "  May Sales: " << units << " units" << endl;
            cout << "  Discount Tier: " << tier << endl;
            cout << "  New Price: $" << book.getPrice()
                 << " (" << (units <= 2 ? "30" : "20") << "% off)" << endl;
        }
    }
}

// menu 10 — subtracts total units sold from each book's stock quantity
void updateStockFromSales(map<string, Book>& catalog,
                          const vector<SalesRecord>& sales) {
    if (sales.empty()) {
        cout << "Sales data not loaded. Please load data first." << endl;
        return;
    }

    // one pass through sales to get the total sold per ISBN across all months
    map<string, int> totalSold;
    for (const auto& record : sales) {
        totalSold[record.isbn] += record.totalUnitsSold;
    }

    for (auto& [key, book] : catalog) {
        if (totalSold.contains(book.getISBN())) {
            int totalUnits = totalSold.at(book.getISBN());
            int newQty = book.getQuantity() - totalUnits;

            if (newQty < 0) {
                // data says more units were sold than we had — skip instead of going negative
                cerr << "Stock error: not enough stock for \"" << book.getTitle() << "\"" << endl;
                continue;
            }
            book.setQuantity(newQty);
        }
        // books with no sales records stay unchanged
    }
    cout << "Stock updated." << endl;
}

int main() {
    try {
        map<string, Book>   catalog;   // main book store: isbn+title → Book
        map<string, string> isbnIndex; // isbn → catalog key, for fast ISBN lookups
        vector<SalesRecord> sales;     // flat list of all monthly sales records
        int choice;

        do {
            cout << "\n=== Bookstore Analytics System ===" << endl;
            cout << "1.  Display Inventory Statistics" << endl;
            cout << "2.  Find Book by ISBN" << endl;
            cout << "3.  Find Books by Author" << endl;
            cout << "4.  Display Books Sorted by Price" << endl;
            cout << "5.  Display Books Sorted by Title" << endl;
            cout << "6.  Display Books Sorted by Year" << endl;
            cout << "7.  Display Sales Analysis" << endl;
            cout << "8.  Show Low Stock Alert" << endl;
            cout << "9.  Apply Sales-Based Discounts" << endl;
            cout << "10. Update Stock from Sales Data" << endl;
            cout << "11. Load Data Files" << endl;
            cout << "12. Exit" << endl;
            cout << "Enter choice: ";
            cin >> choice;
            // discard the leftover newline so getline() in menu functions works correctly
            cin.ignore();

            if      (choice == 1)  displayInventoryStats(catalog);
            else if (choice == 2)  findByISBN(catalog, isbnIndex);
            else if (choice == 3)  findByAuthor(catalog);
            else if (choice == 4)  displaySortedByPrice(catalog);
            else if (choice == 5)  displaySortedByTitle(catalog);
            else if (choice == 6)  displaySortedByYear(catalog);
            else if (choice == 7)  displaySalesAnalysis(catalog, sales);
            else if (choice == 8)  showLowStockAlert(catalog);
            else if (choice == 9)  applyDiscounts(catalog, sales);
            else if (choice == 10) updateStockFromSales(catalog, sales);
            else if (choice == 11) {
                loadAllBooks(catalog, isbnIndex);
                loadSalesData(sales);
            }
            else if (choice != 12) {
                cout << "Invalid choice." << endl;
            }

        } while (choice != 12);
    }
    // specific exceptions are caught first so they print the most useful message;
    // the generic exception catch at the bottom is just a safety net
    catch (const BookNotFoundException& e) {
        cerr << "Book error: " << e.what() << endl;
    }
    catch (const InsufficientStockException& e) {
        cerr << "Stock error: " << e.what() << endl;
    }
    catch (const out_of_range& e) {      // thrown by map::at() on a key miss
        cerr << "Range error: " << e.what() << endl;
    }
    catch (const invalid_argument& e) {  // thrown by stoi/stod on bad input
        cerr << "Invalid input: " << e.what() << endl;
    }
    catch (const runtime_error& e) {     // thrown when a file can't be opened
        cerr << "File error: " << e.what() << endl;
    }
    catch (const exception& e) {
        cerr << "General error: " << e.what() << endl;
    }

    return 0;
}
