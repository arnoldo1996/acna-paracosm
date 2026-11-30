#pragma once

#include "Core/AudioGraph.h"

#include <atomic>
#include <cstring>

namespace acna
{
struct RouteEdge
{
    int from = 0;
    int to = 0;
    int kind = 0; // ConnectionKind
    float gain = 1.0f;
    int delaySamples = 0;
};

struct RoutingTable
{
    static constexpr int kMaxEdges = AudioGraph::kMaxConnections;
    int count = 0;
    RouteEdge edges[kMaxEdges] {};

    void clear() noexcept { count = 0; }
};

/**
    Publishes the message-thread AudioGraph to the audio thread without locks.
    A seqlock lets the audio thread copy a consistent table; if a write is in
    progress it retries briefly and otherwise keeps its previous table.
*/
class RoutingPublisher
{
public:
    void publish (const AudioGraph& graph) noexcept;
    bool read (RoutingTable& destination) const noexcept;

private:
    RoutingTable table;
    mutable std::atomic<unsigned int> sequence { 0 };
};
} // namespace acna
