#pragma once
// Money: fixed-point amount in minor units, with an explicit currency code.

#include <cstdint>
#include <iosfwd>
#include <stdexcept>
#include <string>
#include <utility>

namespace bookmgmt {

class Money {
public:
    Money() = default;

    static Money fromMinor(std::int64_t minor,
                           std::string currency = "INR") {
        return Money(minor, std::move(currency));
    }

    static Money of(std::int64_t major, int minor = 0,
                    std::string currency = "INR");

    std::int64_t minorUnits() const { return minor_; }
    const std::string& currencyCode() const { return currency_; }
    double toDouble() const { return static_cast<double>(minor_) / 100.0; }
    std::string toString() const;

    bool isZero() const { return minor_ == 0; }
    bool isNegative() const { return minor_ < 0; }

    Money& operator+=(const Money& other);
    Money& operator-=(const Money& other);
    Money& operator*=(std::int64_t factor) {
        minor_ *= factor;
        return *this;
    }

    friend Money operator+(Money lhs, const Money& rhs) {
        return lhs += rhs;
    }
    friend Money operator-(Money lhs, const Money& rhs) {
        return lhs -= rhs;
    }
    friend Money operator*(Money amount, std::int64_t factor) {
        return amount *= factor;
    }
    friend Money operator*(std::int64_t factor, Money amount) {
        return amount *= factor;
    }

    friend bool operator==(const Money& lhs, const Money& rhs);
    friend bool operator!=(const Money& lhs, const Money& rhs) {
        return !(lhs == rhs);
    }
    friend bool operator<(const Money& lhs, const Money& rhs);
    friend bool operator<=(const Money& lhs, const Money& rhs) {
        return !(rhs < lhs);
    }
    friend bool operator>(const Money& lhs, const Money& rhs) {
        return rhs < lhs;
    }
    friend bool operator>=(const Money& lhs, const Money& rhs) {
        return !(lhs < rhs);
    }

private:
    Money(std::int64_t minor, std::string currency)
        : minor_(minor), currency_(std::move(currency)) {
        if (currency_.empty())
            throw std::invalid_argument("currency code must not be empty");
    }

    void requireSameCurrency(const Money& other) const;

    std::int64_t minor_ = 0;
    std::string currency_ = "INR";
};

std::ostream& operator<<(std::ostream& os, const Money& money);

}  // namespace bookmgmt
