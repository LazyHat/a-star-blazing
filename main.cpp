#include <SFML/Graphics.hpp>
#include <vector>
#include <iostream>

// Размер одной грани куба (например, 16x16 тайлов)
const int N = 16;
const float TILE_SIZE = 30.f;

enum Face { FRONT = 0, BACK = 1, TOP = 2, BOTTOM = 3, LEFT = 4, RIGHT = 5 };

struct Player {
    int face = FRONT;
    int x = N / 2;
    int y = N / 2;
};

class CubeMap {
public:
    // Храним всё в одномерном массиве: 6 граней по N*N элементов
    std::vector<int> data;

    CubeMap() : data(6 * N * N, 0) {}

    // Утилита для получения индекса в одномерном массиве
    int getIndex(int face, int x, int y) const {
        return face * (N * N) + y * N + x;
    }

    // Логика перемещения с переходами между гранями
    void movePlayer(Player& p, int dx, int dy) {
        int nx = p.x + dx;
        int ny = p.y + dy;
        int nf = p.face;

        // --- Обработка выхода за границы грани ---

        // ВЫХОД ВВЕРХ (Y < 0)
        if (ny < 0) {
            if (nf == FRONT)  { nf = TOP;    nx = p.x;     ny = N - 1; }
            else if (nf == TOP)    { nf = BACK;   nx = N-1-p.x; ny = 0;     } // Разворот на полюсе
            else if (nf == BACK)   { nf = BOTTOM; nx = N-1-p.x; ny = 0;     } // Разворот
            else if (nf == BOTTOM) { nf = FRONT;  nx = p.x;     ny = N - 1; }
            else if (nf == LEFT)   { nf = TOP;    nx = 0;       ny = p.x;   } // Поворот на 90
            else if (nf == RIGHT)  { nf = TOP;    nx = N - 1;   ny = N-1-p.x;}
        }
        // ВЫХОД ВНИЗ (Y >= N)
        else if (ny >= N) {
            if (nf == FRONT)  { nf = BOTTOM; nx = p.x;     ny = 0;     }
            else if (nf == BOTTOM) { nf = BACK;   nx = N-1-p.x; ny = N - 1; }
            else if (nf == BACK)   { nf = TOP;    nx = N-1-p.x; ny = N - 1; }
            else if (nf == TOP)    { nf = FRONT;  nx = p.x;     ny = 0;     }
            else if (nf == LEFT)   { nf = BOTTOM; nx = 0;       ny = N-1-p.x;}
            else if (nf == RIGHT)  { nf = BOTTOM; nx = N - 1;   ny = p.x;   }
        }
        // ВЫХОД ВЛЕВО (X < 0)
        else if (nx < 0) {
            if (nf == FRONT)  { nf = LEFT;   nx = N - 1;   ny = p.y; }
            else if (nf == LEFT)   { nf = BACK;   nx = N - 1;   ny = p.y; }
            else if (nf == BACK)   { nf = RIGHT;  nx = N - 1;   ny = p.y; }
            else if (nf == RIGHT)  { nf = FRONT;  nx = N - 1;   ny = p.y; }
            else if (nf == TOP)    { nf = LEFT;   nx = p.y;     ny = 0;   }
            else if (nf == BOTTOM) { nf = LEFT;   nx = N-1-p.y; ny = N - 1; }
        }
        // ВЫХОД ВПРАВО (X >= N)
        else if (nx >= N) {
            if (nf == FRONT)  { nf = RIGHT;  nx = 0;       ny = p.y; }
            else if (nf == RIGHT)  { nf = BACK;   nx = 0;       ny = p.y; }
            else if (nf == BACK)   { nf = LEFT;   nx = 0;       ny = p.y; }
            else if (nf == LEFT)   { nf = FRONT;  nx = 0;       ny = p.y; }
            else if (nf == TOP)    { nf = RIGHT;  nx = N-1-p.y; ny = 0;   }
            else if (nf == BOTTOM) { nf = RIGHT;  nx = p.y;     ny = N - 1; }
        } else {
            // Если не вышли за границы
            p.x = nx;
            p.y = ny;
            return;
        }

        // Обновляем позицию игрока после перехода
        p.face = nf;
        p.x = nx;
        p.y = ny;
    }
};

int main() {
    sf::RenderWindow window(sf::VideoMode({1280, 720}), "Cube Map 2D Walk");
    CubeMap world;
    Player player;

    window.setFramerateLimit(60);

    sf::View camera(sf::FloatRect({0, 0}, {1280, 720}));
    float zoomLevel = 1.0f;

    // Смещения для отрисовки "креста" развертки
    sf::Vector2f offsets[6] = {
        {1, 1}, // FRONT
        {3, 1}, // BACK
        {1, 0}, // TOP
        {1, 2}, // BOTTOM
        {0, 1}, // LEFT
        {2, 1}  // RIGHT
    };

    while (window.isOpen()) {
        while (auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window.close();

            if (event->is<sf::Event::KeyPressed>()) {
                const auto& key = event->getIf<sf::Event::KeyPressed>()->code;
                if (key == sf::Keyboard::Key::W) world.movePlayer(player, 0, -1);
                if (key == sf::Keyboard::Key::S) world.movePlayer(player, 0, 1);
                if (key == sf::Keyboard::Key::A) world.movePlayer(player, -1, 0);
                if (key == sf::Keyboard::Key::D) world.movePlayer(player, 1, 0);
            }

            if (event->is<sf::Event::MouseWheelScrolled>()) {
                const auto& scroll = event->getIf<sf::Event::MouseWheelScrolled>();
                if (scroll->delta > 0) zoomLevel *= 0.9f; // Приблизить
                else zoomLevel *= 1.1f;                  // Отдалить
            }
        }

        window.clear(sf::Color(30, 30, 30));

        // Отрисовка сетки
        sf::RectangleShape tile(sf::Vector2f(TILE_SIZE - 2, TILE_SIZE - 2));

        for (int f = 0; f < 6; ++f) {
            for (int y = 0; y < N; ++y) {
                for (int x = 0; x < N; ++x) {
                    // Позиция грани + позиция тайла
                    float px = (offsets[f].x * N * TILE_SIZE) + (x * TILE_SIZE) + 50;
                    float py = (offsets[f].y * N * TILE_SIZE) + (y * TILE_SIZE) + 50;

                    tile.setPosition({px, py});

                    // Красим игрока в красный, остальное в зависимости от грани
                    if (player.face == f && player.x == x && player.y == y) {
                        tile.setFillColor(sf::Color::Red);
                    } else {
                        // Разные цвета для разных граней, чтобы видеть переходы
                        tile.setFillColor(sf::Color(50 + f * 30, 100, 150));
                    }

                    window.draw(tile);
                }
            }
        }

        window.display();
    }

    return 0;
}