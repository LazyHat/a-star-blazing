#include <SFML/Graphics.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <optional>
#include <unordered_map>
#include <vector>

enum class Face { Top = 0, Bottom, Front, Back, Left, Right };

struct Axial {
    int q{};
    int r{};
};

struct TileCoord {
    Face face{};
    int q{};
    int r{};
};

namespace {
constexpr std::array<Axial, 6> kDirections{
    Axial{1, 0},   // east
    Axial{1, -1},  // north-east
    Axial{0, -1},  // north-west
    Axial{-1, 0},  // west
    Axial{-1, 1},  // south-west
    Axial{0, 1}    // south-east
};

int faceIndex(Face f) { return static_cast<int>(f); }

int64_t packKey(int q, int r) {
    return (static_cast<int64_t>(q) << 32) ^ static_cast<uint32_t>(r);
}

sf::Color faceColor(Face f) {
    switch (f) {
        case Face::Front:
            return {200, 220, 255};
        case Face::Back:
            return {220, 200, 255};
        case Face::Left:
            return {200, 255, 220};
        case Face::Right:
            return {255, 220, 200};
        case Face::Top:
            return {255, 245, 200};
        case Face::Bottom:
            return {200, 255, 255};
    }
    return sf::Color::White;
}
}  // namespace

class CubeHexMap {
public:
    explicit CubeHexMap(int faceSize)
        : size_(faceSize) {
        offsets_[faceIndex(Face::Front)] = {size_, size_};
        offsets_[faceIndex(Face::Right)] = {2 * size_, size_};
        offsets_[faceIndex(Face::Back)] = {3 * size_, size_};
        offsets_[faceIndex(Face::Left)] = {0, size_};
        offsets_[faceIndex(Face::Top)] = {size_, 0};
        offsets_[faceIndex(Face::Bottom)] = {size_, 2 * size_};

        for (Face f : {Face::Top, Face::Bottom, Face::Front, Face::Back, Face::Left, Face::Right}) {
            for (int q = 0; q < size_; ++q) {
                for (int r = 0; r < size_; ++r) {
                    TileCoord tile{f, q, r};
                    tiles_.push_back(tile);
                    Axial g = global(tile);
                    lookup_[packKey(g.q, g.r)] = tile;
                }
            }
        }
    }

    [[nodiscard]] const std::vector<TileCoord>& tiles() const { return tiles_; }

    [[nodiscard]] Axial global(const TileCoord& t) const {
        Axial off = offsets_[faceIndex(t.face)];
        return {off.q + t.q, off.r + t.r};
    }

    [[nodiscard]] std::optional<TileCoord> neighbor(const TileCoord& from, int dir) const {
        Axial g = global(from);
        Axial delta = kDirections[dir];
        int nextQ = wrapQ(g.q + delta.q);
        int nextR = g.r + delta.r;

        if (auto it = lookup_.find(packKey(nextQ, nextR)); it != lookup_.end()) {
            return it->second;
        }

        return seamNeighbor(from, dir);
    }

    [[nodiscard]] int width() const { return 4 * size_; }

    [[nodiscard]] int faceSize() const { return size_; }

private:
    int wrapQ(int q) const {
        int w = width();
        int mod = q % w;
        if (mod < 0) mod += w;
        return mod;
    }

    std::optional<TileCoord> seamNeighbor(const TileCoord& from, int dir) const {
        const int last = size_ - 1;
        switch (from.face) {
            case Face::Right:
                if ((dir == 1 || dir == 2) && from.r == 0) {
                    return TileCoord{Face::Top, last, from.q};
                }
                if ((dir == 4 || dir == 5) && from.r == last) {
                    return TileCoord{Face::Bottom, last, from.q};
                }
                if (dir == 0 && from.q == last) {
                    return TileCoord{Face::Back, 0, from.r};
                }
                break;
            case Face::Left:
                if ((dir == 1 || dir == 2) && from.r == 0) {
                    return TileCoord{Face::Top, 0, from.q};
                }
                if ((dir == 4 || dir == 5) && from.r == last) {
                    return TileCoord{Face::Bottom, 0, from.q};
                }
                if (dir == 3 && from.q == 0) {
                    return TileCoord{Face::Back, last, from.r};
                }
                break;
            case Face::Back:
                if ((dir == 1 || dir == 2) && from.r == 0) {
                    return TileCoord{Face::Top, last - from.q, 0};
                }
                if ((dir == 4 || dir == 5) && from.r == last) {
                    return TileCoord{Face::Bottom, last - from.q, last};
                }
                if (dir == 0 && from.q == last) {
                    return TileCoord{Face::Left, 0, from.r};
                }
                if (dir == 3 && from.q == 0) {
                    return TileCoord{Face::Right, last, from.r};
                }
                break;
            case Face::Top:
                if ((dir == 1 || dir == 2) && from.r == 0) {
                    return TileCoord{Face::Back, last - from.q, 0};
                }
                if (dir == 0 && from.q == last) {
                    return TileCoord{Face::Right, from.r, 0};
                }
                if (dir == 3 && from.q == 0) {
                    return TileCoord{Face::Left, from.r, 0};
                }
                break;
            case Face::Bottom:
                if ((dir == 4 || dir == 5) && from.r == last) {
                    return TileCoord{Face::Back, last - from.q, last};
                }
                if (dir == 0 && from.q == last) {
                    return TileCoord{Face::Right, from.r, last};
                }
                if (dir == 3 && from.q == 0) {
                    return TileCoord{Face::Left, from.r, last};
                }
                break;
            case Face::Front:
                // All edges of the front are already connected through the lookup.
                break;
        }
        return std::nullopt;
    }

    int size_{};
    std::array<Axial, 6> offsets_{};
    std::unordered_map<int64_t, TileCoord> lookup_;
    std::vector<TileCoord> tiles_;
};

sf::Vector2f axialToPixel(const Axial& a, float hexRadius) {
    const float x = hexRadius * std::sqrt(3.f) * (static_cast<float>(a.q) + static_cast<float>(a.r) * 0.5f);
    const float y = hexRadius * 1.5f * static_cast<float>(a.r);
    return {x, y};
}

sf::Vector2f faceLocalPixel(const TileCoord& t, float hexRadius) {
    Axial a{t.q, t.r};
    return axialToPixel(a, hexRadius);
}

sf::Vector3f cubeFaceToDirection(const TileCoord& t, float hexRadius, int faceSize) {
    const float maxX = std::sqrt(3.f) * hexRadius * (static_cast<float>(faceSize - 1) * 1.5f);
    const float maxY = 1.5f * hexRadius * static_cast<float>(faceSize - 1);
    sf::Vector2f p = faceLocalPixel(t, hexRadius);
    // Center on face and normalize to [-1, 1]
    sf::Vector2f centered{p.x - maxX * 0.5f, p.y - maxY * 0.5f};
    sf::Vector2f uv{
        std::clamp(centered.x / (maxX * 0.5f), -1.f, 1.f),
        std::clamp(centered.y / (maxY * 0.5f), -1.f, 1.f)};

    sf::Vector3f dir;
    switch (t.face) {
        case Face::Front:
            dir = {uv.x, uv.y, 1.f};
            break;
        case Face::Back:
            dir = {-uv.x, uv.y, -1.f};
            break;
        case Face::Left:
            dir = {-1.f, uv.y, uv.x};
            break;
        case Face::Right:
            dir = {1.f, uv.y, -uv.x};
            break;
        case Face::Top:
            dir = {uv.x, 1.f, -uv.y};
            break;
        case Face::Bottom:
            dir = {uv.x, -1.f, uv.y};
            break;
    }
    const float len = std::sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
    return {dir.x / len, dir.y / len, dir.z / len};
}

sf::Vector2f projectToSphere(const TileCoord& t, float hexRadius, int faceSize, float sphereRadius) {
    sf::Vector3f dir = cubeFaceToDirection(t, hexRadius, faceSize);
    const float lon = std::atan2(dir.x, dir.z);   // [-pi, pi]
    const float lat = std::asin(dir.y);           // [-pi/2, pi/2]
    return {lon * sphereRadius, -lat * sphereRadius};
}

sf::Vector3f rotateY(const sf::Vector3f& v, float radians) {
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    return {c * v.x + s * v.z, v.y, -s * v.x + c * v.z};
}

sf::Vector3f rotateX(const sf::Vector3f& v, float radians) {
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    return {v.x, c * v.y - s * v.z, s * v.y + c * v.z};
}

struct Camera {
    float yaw{0.f};
    float pitch{0.f};
    float fov{60.f * std::numbers::pi_v<float> / 180.f};
};

int main() {
    constexpr int faceSize = 12;
    constexpr float hexRadius = 22.f;

    CubeHexMap map(faceSize);
    TileCoord cursor{Face::Front, faceSize / 2, faceSize / 2};
    const float sphereRadius = hexRadius * static_cast<float>(faceSize);
    Camera camera;

    sf::RenderWindow window(sf::VideoMode({1280u, 720u}), "Hex sphere projection", sf::Style::Close);
    window.setFramerateLimit(60);

    sf::CircleShape hex(hexRadius, 6);
    hex.setOrigin({hexRadius, hexRadius});
    hex.setRotation(sf::degrees(30.f));  // pointy-top orientation

    sf::CircleShape cursorShape(hex);
    cursorShape.setFillColor(sf::Color::Transparent);
    cursorShape.setOutlineColor(sf::Color::Black);
    cursorShape.setOutlineThickness(2.5f);

    sf::Vector2f camOffset{window.getSize().x * 0.5f, window.getSize().y * 0.5f};

    sf::Clock clock;
    while (window.isOpen()) {
        const float dt = clock.restart().asSeconds();
        while (auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
        }

        // Camera rotation around sphere
        const float rotSpeed = 1.4f;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) camera.yaw -= rotSpeed * dt;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) camera.yaw += rotSpeed * dt;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) camera.pitch = std::clamp(camera.pitch + rotSpeed * dt, -1.2f, 1.2f);
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) camera.pitch = std::clamp(camera.pitch - rotSpeed * dt, -1.2f, 1.2f);

        // Cursor movement on key press (hex grid directions)
        auto tryMove = [&](int dir) {
            if (auto next = map.neighbor(cursor, dir)) {
                cursor = *next;
            }
        };
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) tryMove(0);  // east
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) tryMove(1);  // north-east
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Q)) tryMove(2);  // north-west
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) tryMove(3);  // west
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Z)) tryMove(4);  // south-west
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) tryMove(5);  // south-east

        window.clear(sf::Color(25, 30, 38));

        const auto winSize = window.getSize();
        const float focal = 0.5f * static_cast<float>(winSize.y) / std::tan(camera.fov * 0.5f);
        const float nearZ = 0.1f;

        struct Projected {
            sf::Vector2f screen;
            float depth;
            float scale;
            TileCoord tile;
        };
        std::vector<Projected> projected;
        projected.reserve(map.tiles().size());

        for (const TileCoord& tile : map.tiles()) {
            sf::Vector3f dir = cubeFaceToDirection(tile, hexRadius, map.faceSize());
            sf::Vector3f pos3D{dir.x * sphereRadius, dir.y * sphereRadius, dir.z * sphereRadius};
            pos3D = rotateY(pos3D, camera.yaw);
            pos3D = rotateX(pos3D, camera.pitch);

            if (pos3D.z <= nearZ) continue;  // behind camera or too close

            float scale = focal / pos3D.z;
            float sx = pos3D.x * scale + camOffset.x;
            float sy = -pos3D.y * scale + camOffset.y;
            projected.push_back(Projected{{sx, sy}, pos3D.z, scale, tile});
        }

        std::sort(projected.begin(), projected.end(), [](const Projected& a, const Projected& b) {
            return a.depth > b.depth;  // far-to-near painter's order
        });

        for (const Projected& p : projected) {
            float radiusOnScreen = hexRadius * p.scale;
            if (radiusOnScreen < 1.f) continue;  // too small to see

            hex.setScale({p.scale, p.scale});
            hex.setPosition(p.screen);
            hex.setFillColor(faceColor(p.tile.face));
            hex.setOutlineThickness(std::max(0.5f, 1.f * p.scale));
            hex.setOutlineColor(sf::Color(40, 40, 40));
            window.draw(hex);

            if (p.tile.face == cursor.face && p.tile.q == cursor.q && p.tile.r == cursor.r) {
                cursorShape.setScale({p.scale, p.scale});
                cursorShape.setPosition(p.screen);
                window.draw(cursorShape);
            }
        }

        window.display();
    }

    return 0;
}
