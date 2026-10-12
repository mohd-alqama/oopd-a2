// Name: MOHD ALQAMA | Roll No: MT26063

#include "bookmgmt/MT26063_Journal.h"

#include <ostream>
#include <stdexcept>
#include <utility>

namespace bookmgmt {

Journal::Journal(std::string id, std::string title, std::string issn,
                 int issuesPerYear, std::string publisher, int year,
                 Money unitPrice, int subscriptionYears)
    : Resource(std::move(id), std::move(title), std::move(publisher), year,
               unitPrice),
      issn_(std::move(issn)),
      issuesPerYear_(issuesPerYear),
      subscriptionYears_(subscriptionYears) {

    if (subscriptionYears_ < 1) {
        throw std::invalid_argument("subscription years must be >= 1");
    }
}

Money Journal::costFor(int copies) const {
    return costForUnitPrice(copies, unitPrice());
}

Money Journal::costForUnitPrice(int copies, Money price) const {
    requirePositive(copies);
    if (price.isNegative())
        throw std::invalid_argument("price must not be negative");
    const Money listedTotal = price * copies * subscriptionYears_;
    if (copies >= 10) {
        return Money::fromMinor((listedTotal.minorUnits() * 90) / 100,
                                listedTotal.currencyCode());
    }
    return listedTotal;
}

void Journal::printDetails(std::ostream& os) const {
    os << "  ISSN: " << issn_ << "\n"
       << "  issues per year: " << issuesPerYear_ << "\n"
       << "  subscription years: " << subscriptionYears_ << "\n";
}

}  // namespace bookmgmt
