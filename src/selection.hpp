#pragma once
#include <cstddef>
#include <iosfwd>
#include <memory>
#include "smartphone.hpp"

class Selection final {
public:
    using Reference = std::weak_ptr<const Smartphone>;

    Selection() = default;
    Selection(const Selection& other);
    Selection(Selection&& other) noexcept;
    Selection& operator=(const Selection& other);
    Selection& operator=(Selection&& other) noexcept;
    ~Selection() = default;

    void push_back(const Reference& phone);
    Reference at(std::size_t index) const;
    std::size_t size() const noexcept;
    std::size_t capacity() const noexcept;
    bool empty() const noexcept;
    void swap(Selection& other) noexcept;

private:
    std::unique_ptr<Reference[]> data_;
    std::size_t size_ = 0, capacity_ = 0;
    void grow();
};

std::ostream& operator<<(std::ostream& os, const Selection& selection);
