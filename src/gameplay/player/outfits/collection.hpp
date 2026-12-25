#pragma once

#include "outfit.hpp"

#include <vise_game.hpp>

#include <optional>

namespace veyron {

struct OutfitNatives {
    std::uint64_t load = 0;
    std::uint64_t item = 0;

    bool resolve(vise::Host host) noexcept;
};

struct Look {
    Pieces body;
    Pieces clothes;
    Pieces unplaced;
};

class Collection {
public:
    explicit Collection(vise::game::NativeInvoker invoker) noexcept;
    ~Collection();
    Collection(const Collection&) = delete;
    Collection& operator=(const Collection&) = delete;

    std::uint32_t id() const noexcept { return handle; }
    std::uint32_t keep() noexcept;

    bool copy(vise::NativeHandle ped) noexcept;
    bool insert(Piece piece) noexcept;
    void strip(std::span<const std::uint32_t> tags) noexcept;
    std::optional<Pieces> pieces(const OutfitNatives& natives) const noexcept;

    static bool live(std::uint32_t id) noexcept { return (id & 0xFFFF) != 0xFFFF; }
    static void release(vise::game::NativeInvoker game, std::uint32_t& id) noexcept;

private:
    vise::game::NativeInvoker game;
    std::uint32_t handle;
};

std::optional<Look> read_look(vise::game::NativeInvoker game, const OutfitNatives& natives,
                              vise::NativeHandle ped) noexcept;
bool pack(Collection& target, const OutfitNatives& natives, const Pieces& body, const Pieces& clothes,
          Pieces& refused) noexcept;

}
