//
// Created by lazyhat on 27.12.2025.
//

export module HexGrid;
#include <stdexcept>
#include <vector>

template<typename T>
class HexGrid {
    std::vector<T> m_data;
    std::size_t m_width;
    std::size_t m_height;

public:
    HexGrid(const int width, const int height) : m_width(width), m_height(height) {
        m_data.resize(width * height);
    }

    // Итератор для изменения данных
    auto begin() { return m_data.begin(); }
    auto end() { return m_data.end(); }

    // Итератор для чтения (const)
    auto begin() const { return m_data.begin(); }
    auto end() const { return m_data.end(); }

    [[nodiscard]] std::size_t size() const { return m_data.size(); }
    [[nodiscard]] std::size_t width() const { return m_width; }
    [[nodiscard]] std::size_t height() const { return m_height; }

    // Также полезно иметь доступ к сырому индексу, если нужно
    [[nodiscard]] T& getByIndex(size_t index) { return m_data[index]; }

    [[nodiscard]] T& at(const int row, const int col) const {
        if (row < 0 || row >= m_height || col < 0 || col >= m_width || row * m_width + col < size) {
            throw std::out_of_range("Index out of bounds");
        }
        return m_data[row * m_width + col];
    }
};
