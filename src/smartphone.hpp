#pragma once
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string>

class Smartphone final {
public:
    // Цена во всех методах задаётся в копейках.
    explicit Smartphone(std::int64_t price);
    Smartphone(std::string model, std::string os, std::int64_t price, double rating);
    Smartphone(const Smartphone& other);
    Smartphone(Smartphone&& other) noexcept;
    Smartphone& operator=(const Smartphone& other) = default;
    Smartphone& operator=(Smartphone&& other) noexcept = default;
    ~Smartphone();

    const std::string& model() const noexcept;
    const std::string& os() const noexcept;
    std::int64_t price() const noexcept;
    double rating() const noexcept;
    static std::size_t alive_count() noexcept;

    bool operator<(const Smartphone& other) const noexcept;
    bool operator==(const Smartphone& other) const noexcept;

private:
    std::string model_, os_;
    std::int64_t price_;
    double rating_;
    inline static std::size_t alive_ = 0;
};

std::ostream& operator<<(std::ostream& os, const Smartphone& phone);
