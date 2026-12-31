#pragma once

#include "sim/world_sim.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace dharani::sim {

enum class CommandType : std::uint8_t {
    NoOp          = 0,
    MoveSquad     = 1,
    AttackSquad   = 2,
    RallyHorn     = 3,
    AdvanceEpoch  = 4,
    SetDharmaTilt = 5
};

struct CommandPacket {
    std::uint64_t tick       = 0;
    std::uint8_t  player_id  = 0;
    CommandType   type       = CommandType::NoOp;
    std::uint32_t entity_id  = 0;
    std::int32_t  arg_x      = 0; // Quantized fixed-point world coordinate / value
    std::int32_t  arg_y      = 0;

    [[nodiscard]] bool operator==(const CommandPacket& other) const noexcept {
        return tick == other.tick &&
               player_id == other.player_id &&
               type == other.type &&
               entity_id == other.entity_id &&
               arg_x == other.arg_x &&
               arg_y == other.arg_y;
    }
};

// Computes a deterministic FNV-1a 64-bit checksum of WorldSim state (tick, resources, epoch, weather, squads).
[[nodiscard]] std::uint64_t compute_world_checksum(const WorldSim& sim) noexcept;

// Fixed-tick deterministic command ring buffer for lockstep ENetMultiplayerPeer transport.
class CommandRingBuffer {
public:
    static constexpr std::size_t kCapacity = 256;

    CommandRingBuffer() = default;

    bool push(const CommandPacket& packet) noexcept;
    [[nodiscard]] std::vector<CommandPacket> pop_for_tick(std::uint64_t tick);
    [[nodiscard]] std::size_t size() const noexcept { return count_; }
    [[nodiscard]] bool empty() const noexcept { return count_ == 0; }
    [[nodiscard]] bool full() const noexcept { return count_ == kCapacity; }
    void clear() noexcept;

private:
    std::array<CommandPacket, kCapacity> buffer_{};
    std::array<bool, kCapacity>          occupied_{};
    std::size_t                          write_idx_ = 0;
    std::size_t                          count_     = 0;
};

} // namespace dharani::sim
