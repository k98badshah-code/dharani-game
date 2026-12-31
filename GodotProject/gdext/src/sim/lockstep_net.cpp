#include "sim/lockstep_net.hpp"

#include <cmath>
#include <cstring>

namespace dharani::sim {

namespace {

constexpr std::uint64_t kFnvOffsetBasis = 14695981039346656037ULL;
constexpr std::uint64_t kFnvPrime       = 1099511628211ULL;

void fnv1a_byte(std::uint64_t& hash, std::uint8_t byte) noexcept {
    hash ^= static_cast<std::uint64_t>(byte);
    hash *= kFnvPrime;
}

void fnv1a_u64(std::uint64_t& hash, std::uint64_t value) noexcept {
    for (int i = 0; i < 8; ++i) {
        fnv1a_byte(hash, static_cast<std::uint8_t>((value >> (i * 8)) & 0xFFULL));
    }
}

void fnv1a_u32(std::uint64_t& hash, std::uint32_t value) noexcept {
    for (int i = 0; i < 4; ++i) {
        fnv1a_byte(hash, static_cast<std::uint8_t>((value >> (i * 8)) & 0xFFU));
    }
}

void fnv1a_quantized(std::uint64_t& hash, double value) noexcept {
    // Quantize to 1e-4 precision before hashing to stay robust against minor FP representation drift.
    const auto q = static_cast<std::int64_t>(std::llround(value * 10000.0));
    fnv1a_u64(hash, static_cast<std::uint64_t>(q));
}

} // namespace

std::uint64_t compute_world_checksum(const WorldSim& sim) noexcept {
    std::uint64_t hash = kFnvOffsetBasis;

    fnv1a_u64(hash, sim.tick_count());
    fnv1a_byte(hash, static_cast<std::uint8_t>(sim.current_epoch()));

    const ResourcePool& r = sim.resources();
    fnv1a_quantized(hash, r.anna);
    fnv1a_quantized(hash, r.kashta);
    fnv1a_quantized(hash, r.loha);
    fnv1a_quantized(hash, r.mudra);
    fnv1a_quantized(hash, r.jala);

    const WeatherState& w = sim.weather();
    fnv1a_byte(hash, static_cast<std::uint8_t>(w.season));
    fnv1a_quantized(hash, w.monsoon_intensity);
    fnv1a_quantized(hash, w.drought_heat);

    fnv1a_u64(hash, static_cast<std::uint64_t>(sim.squads().size()));
    for (const SquadState& s : sim.squads()) {
        fnv1a_u32(hash, s.id);
        fnv1a_byte(hash, s.faction_id);
        fnv1a_byte(hash, static_cast<std::uint8_t>(s.unit_class));
        fnv1a_quantized(hash, s.hp);
        fnv1a_quantized(hash, s.morale);
        fnv1a_quantized(hash, s.pos_x);
        fnv1a_quantized(hash, s.pos_y);
        fnv1a_byte(hash, static_cast<std::uint8_t>(s.routing ? 1 : 0));
        fnv1a_byte(hash, static_cast<std::uint8_t>(s.alive ? 1 : 0));
    }

    return hash;
}

bool CommandRingBuffer::push(const CommandPacket& packet) noexcept {
    if (count_ >= kCapacity) {
        return false;
    }
    for (std::size_t attempt = 0; attempt < kCapacity; ++attempt) {
        const std::size_t idx = (write_idx_ + attempt) % kCapacity;
        if (!occupied_[idx]) {
            buffer_[idx] = packet;
            occupied_[idx] = true;
            write_idx_ = (idx + 1) % kCapacity;
            ++count_;
            return true;
        }
    }
    return false;
}

std::vector<CommandPacket> CommandRingBuffer::pop_for_tick(std::uint64_t tick) {
    std::vector<CommandPacket> out;
    for (std::size_t i = 0; i < kCapacity; ++i) {
        if (occupied_[i] && buffer_[i].tick == tick) {
            out.push_back(buffer_[i]);
            occupied_[i] = false;
            --count_;
        }
    }
    return out;
}

void CommandRingBuffer::clear() noexcept {
    occupied_.fill(false);
    write_idx_ = 0;
    count_ = 0;
}

} // namespace dharani::sim
