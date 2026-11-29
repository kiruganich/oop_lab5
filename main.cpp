#include <exception>
#include <iostream>
#include "criterion.hpp"
#include "smartphone_tree.hpp"

int main() {
    try {
        {
            SmartphoneTree phones;
            phones.insert(Smartphone("Pixel_8a", "Android", 4999000, 4.7));
            phones.insert(Smartphone("Galaxy_A55", "Android", 3999000, 4.5));
            phones.insert(Smartphone("iPhone_15", "iOS", 7999000, 4.8));
            phones.insert(Smartphone("Redmi_Note_13", "Android", 2499000, 4.2));
            phones.insert(Smartphone("Nothing_Phone_2a", "Android", 4499000, 4.6));
            phones.insert(Smartphone("Moto_G84", "Android", 2999000, 4.3));

            std::cout << "Variant 13: smartphones\nModel OS price(rubles) rating\n"
                      << "Inorder traversal:\n" << phones.inorder()
                      << "Reverse traversal:\n" << phones.reverse_inorder();

            const MinimumRating criterion(4.5);
            const auto selected = phones.select(criterion);
            std::cout << "Rating >= 4.5:\n" << selected;

            const bool removed = phones.remove(Smartphone(4999000));
            std::cout << "Remove price 49990.00: " << removed
                      << "\nPrevious selection after removal:\n" << selected
                      << "Tree size: " << phones.size() << ", height: " << phones.height()
                      << ", alive records: " << Smartphone::alive_count() << '\n';
        }
        std::cout << "Alive records after tree destruction: " << Smartphone::alive_count() << '\n';
        return Smartphone::alive_count() == 0 ? 0 : 1;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
