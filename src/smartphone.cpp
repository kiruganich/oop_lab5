#include "smartphone.hpp"
#include <cmath>
#include <iomanip>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <utility>

Smartphone::Smartphone(std::int64_t price) : Smartphone({}, {}, price, 0.0) {}

Smartphone::Smartphone(std::string model, std::string os, std::int64_t price, double rating)
    : model_(std::move(model)), os_(std::move(os)), price_(price), rating_(rating) {
    if (price < 0) throw std::invalid_argument("Price must be nonnegative");
    if (!std::isfinite(rating) || rating < 0.0 || rating > 5.0)
        throw std::invalid_argument("Rating must be finite and in [0, 5]");
    ++alive_;
}

Smartphone::Smartphone(const Smartphone& other)
    : model_(other.model_), os_(other.os_), price_(other.price_), rating_(other.rating_) {
    ++alive_;
}

Smartphone::Smartphone(Smartphone&& other) noexcept
    : model_(std::move(other.model_)), os_(std::move(other.os_)),
      price_(other.price_), rating_(other.rating_) {
    ++alive_;
}

Smartphone::~Smartphone() { --alive_; }

const std::string& Smartphone::model() const noexcept { return model_; }
const std::string& Smartphone::os() const noexcept { return os_; }
std::int64_t Smartphone::price() const noexcept { return price_; }
double Smartphone::rating() const noexcept { return rating_; }
std::size_t Smartphone::alive_count() noexcept { return alive_; }

bool Smartphone::operator<(const Smartphone& other) const noexcept { return price_ < other.price_; }
bool Smartphone::operator==(const Smartphone& other) const noexcept { return price_ == other.price_; }

std::ostream& operator<<(std::ostream& os, const Smartphone& phone) {
    std::ostringstream line;
    const auto cents = phone.price() % 100;
    line << phone.model() << ' ' << phone.os() << ' ' << phone.price() / 100 << '.';
    if (cents < 10) line << '0';
    line << cents << ' ' << std::setprecision(6) << phone.rating();
    return os << line.str();
}
