#include "bookmgmt/Money.h"

#include <ostream>
#include <utility>

namespace bookmgmt {

Money Money::of(std::int64_t major, int minor, std::string currency) {
    if (minor < 0 || minor > 99)
        throw std::invalid_argument("minor part must be in 0..99");
    const std::int64_t sign = major < 0 ? -1 : 1;
    return Money(major * 100 + sign * minor, std::move(currency));
}

void Money::requireSameCurrency(const Money& other) const {
    if (currency_ != other.currency_)
        throw std::invalid_argument("currency mismatch: " + currency_ +
                                    " and " + other.currency_);
}

Money& Money::operator+=(const Money& other) {
    requireSameCurrency(other);
    minor_ += other.minor_;
    return *this;
}

Money& Money::operator-=(const Money& other) {
    requireSameCurrency(other);
    minor_ -= other.minor_;
    return *this;
}

bool operator==(const Money& lhs, const Money& rhs) {
    lhs.requireSameCurrency(rhs);
    return lhs.minor_ == rhs.minor_;
}

bool operator<(const Money& lhs, const Money& rhs) {
    lhs.requireSameCurrency(rhs);
    return lhs.minor_ < rhs.minor_;
}

std::string Money::toString() const {
    const std::int64_t absMinor = minor_ < 0 ? -minor_ : minor_;
    std::string result = std::to_string(absMinor / 100);
    const auto fraction = absMinor % 100;
    result += '.';
    if (fraction < 10) result += '0';
    result += std::to_string(fraction);
    return minor_ < 0 ? "-" + result : result;
}

std::ostream& operator<<(std::ostream& os, const Money& money) {
    return os << money.toString();
}

}  // namespace bookmgmt
