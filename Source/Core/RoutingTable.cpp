#include "RoutingTable.h"

namespace acna
{
void RoutingPublisher::publish (const AudioGraph& graph) noexcept
{
    sequence.fetch_add (1, std::memory_order_release); // odd: writing

    table.clear();
    for (const auto& c : graph.getConnections())
    {
        if (table.count >= RoutingTable::kMaxEdges)
            break;

        auto& edge = table.edges[table.count++];
        edge.from = (int) c.from;
        edge.to = (int) c.to;
        edge.kind = (int) c.kind;
        edge.gain = c.gain;
        edge.delaySamples = c.delaySamples;
    }

    sequence.fetch_add (1, std::memory_order_release); // even: readable
}

bool RoutingPublisher::read (RoutingTable& destination) const noexcept
{
    for (int attempt = 0; attempt < 4; ++attempt)
    {
        const auto before = sequence.load (std::memory_order_acquire);
        if ((before & 1u) != 0)
            continue;

        destination = table;

        const auto after = sequence.load (std::memory_order_acquire);
        if (before == after)
            return true;
    }

    return false;
}
} // namespace acna
