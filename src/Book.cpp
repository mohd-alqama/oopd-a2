#include "bookmgmt/Book.h"

#include <ostream>
#include <stdexcept>

namespace bookmgmt {

std::string joinAuthors(const std::vector<std::string>& authors) {
    std::string out;
    for (std::size_t i = 0; i < authors.size(); ++i) {
        if (i > 0) out += (i + 1 == authors.size()) ? " and " : ", ";
        out += authors[i];
    }
    return out;
}

Book::Book(std::string id, std::string title, std::vector<std::string> authors,
           std::string isbn, std::string publisher, int year, Money unitPrice,
           int edition, Binding binding)
    : Resource(std::move(id), std::move(title), std::move(publisher), year, unitPrice),
      authors_(std::move(authors)),
      isbn_(std::move(isbn)),
      edition_(edition),
      binding_(binding) {
    if (edition_ < 1) throw std::invalid_argument("edition must be >= 1");
}

Money Book::costFor(int quantity) const {
    return costForUnitPrice(quantity, unitPrice());
}

Money Book::costForUnitPrice(int quantity, Money price) const {
    requirePositive(quantity);
    if (price.isNegative())
        throw std::invalid_argument("price must not be negative");
    const Money listedTotal = price * quantity;
    const std::int64_t bindingPercent =
        binding_ == Binding::Hardcover ? 120 : 100;
    const std::int64_t bulkPercent = quantity >= 10 ? 90 : 100;
    return Money::fromMinor(
        (listedTotal.minorUnits() * bindingPercent * bulkPercent) / 10000,
        listedTotal.currencyCode());
}

void Book::printDetails(std::ostream& os) const {
    os << "  authors: " << joinAuthors(authors_) << "\n"
       << "  isbn: " << isbn_ << "\n"
       << "  edition: " << edition_ << "\n"
       << "  binding: " << (binding_ == Binding::Hardcover ? "Hardcover" : "Paperback")
       << "\n";
}

}  // namespace bookmgmt
