#pragma once
#include <cstddef>
#include <memory>
#include "selection.hpp"

class Criterion;

class SmartphoneTree final {
public:
    SmartphoneTree();
    SmartphoneTree(const SmartphoneTree&) = delete;
    SmartphoneTree& operator=(const SmartphoneTree&) = delete;
    SmartphoneTree(SmartphoneTree&& other) noexcept;
    SmartphoneTree& operator=(SmartphoneTree&& other) noexcept;
    ~SmartphoneTree();

    bool insert(const Smartphone& phone);
    Selection::Reference find(const Smartphone& key) const noexcept;
    bool remove(const Smartphone& key) noexcept;
    void clear() noexcept;
    std::size_t size() const noexcept;
    std::size_t height() const noexcept;
    bool empty() const noexcept;

    Selection select(const Criterion& criterion) const;
    Selection inorder() const;
    Selection reverse_inorder() const;

private:
    class Node;
    std::unique_ptr<Node> root_;
    std::size_t size_ = 0;

    static std::size_t node_height(const Node* node) noexcept;
    static void traverse(const Node* node, const Criterion* criterion,
                         Selection& result, bool reverse);
};
