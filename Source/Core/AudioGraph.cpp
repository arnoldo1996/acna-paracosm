#include "AudioGraph.h"

#include <algorithm>

namespace acna
{
namespace
{
constexpr int nodeCount = (int) NodeId::Count;

int nodeIndex (NodeId n) noexcept { return (int) n; }

bool isKnownNode (NodeId n) noexcept
{
    return n != NodeId::Count;
}

struct CycleWalker
{
    const std::vector<Connection>& edges;
    int* colour; // 0 = unvisited, 1 = on stack, 2 = done
    bool cycle = false;

    void visit (NodeId n)
    {
        const int idx = nodeIndex (n);
        if (colour[idx] == 1)
        {
            cycle = true;
            return;
        }
        if (colour[idx] == 2)
            return;

        colour[idx] = 1;

        for (const auto& e : edges)
        {
            if (e.kind == ConnectionKind::Feedback)
                continue;
            if (e.from == n)
                visit (e.to);
        }

        colour[idx] = 2;
    }
};

bool hasCycle (const std::vector<Connection>& edges)
{
    int colour[nodeCount] {};
    CycleWalker walker { edges, colour, false };

    for (int i = 0; i < nodeCount; ++i)
        if (colour[i] == 0)
            walker.visit ((NodeId) i);

    return walker.cycle;
}

void collectOrder (NodeId node, const std::vector<Connection>& edges, bool* visited, std::vector<NodeId>& order)
{
    const int idx = nodeIndex (node);
    if (visited[idx])
        return;

    visited[idx] = true;

    for (const auto& e : edges)
    {
        if (e.kind == ConnectionKind::Feedback)
            continue;
        if (e.from == node)
            collectOrder (e.to, edges, visited, order);
    }

    order.push_back (node);
}
} // namespace

const char* getNodeName (NodeId node) noexcept
{
    switch (node)
    {
        case NodeId::Abyss: return "ABYSS";
        case NodeId::Fracture: return "FRACTURE";
        case NodeId::Harvest: return "HARVEST";
        case NodeId::Shard: return "SHARD";
        case NodeId::Phantom: return "PHANTOM";
        case NodeId::Subcore: return "SUBCORE";
        case NodeId::Filter: return "FILTER";
        case NodeId::Distortion: return "DISTORT";
        case NodeId::Mutant: return "MUTANT";
        case NodeId::Parasite: return "PARASITE";
        case NodeId::Void: return "VOID";
        case NodeId::Output: return "OUTPUT";
        default: return "?";
    }
}

const char* getConnectionKindName (ConnectionKind kind) noexcept
{
    switch (kind)
    {
        case ConnectionKind::Audio: return "Audio";
        case ConnectionKind::Fm: return "FM";
        case ConnectionKind::Control: return "Control";
        case ConnectionKind::Feedback: return "Feedback";
        case ConnectionKind::Spectral: return "Spectral";
    }
    return "Audio";
}

AudioGraph::AudioGraph()
{
    resetToDefault();
}

void AudioGraph::resetToDefault()
{
    connections.clear();

    const Connection defaults[] = {
        { NodeId::Abyss, NodeId::Output, ConnectionKind::Audio, 1.0f, 0 },
        { NodeId::Fracture, NodeId::Output, ConnectionKind::Audio, 1.0f, 0 },
        { NodeId::Mutant, NodeId::Output, ConnectionKind::Audio, 1.0f, 0 },
        { NodeId::Parasite, NodeId::Output, ConnectionKind::Audio, 1.0f, 0 },
        { NodeId::Void, NodeId::Output, ConnectionKind::Audio, 1.0f, 0 },
        { NodeId::Subcore, NodeId::Output, ConnectionKind::Audio, 1.0f, 0 },
    };

    for (const auto& c : defaults)
        addConnection (c, nullptr);
}

void AudioGraph::clear()
{
    connections.clear();
}

bool AudioGraph::hasConnection (NodeId from, NodeId to, ConnectionKind kind) const
{
    return std::any_of (connections.begin(), connections.end(), [&] (const Connection& c) {
        return c.from == from && c.to == to && c.kind == kind;
    });
}

bool AudioGraph::wouldCreateCycle (const Connection& candidate) const
{
    if (candidate.kind == ConnectionKind::Feedback)
        return false; // explicit, delayed feedback is allowed

    std::vector<Connection> test = connections;
    test.push_back (candidate);
    return hasCycle (test);
}

bool AudioGraph::addConnection (const Connection& connection, std::string* error)
{
    if (! isKnownNode (connection.from) || ! isKnownNode (connection.to))
    {
        if (error) *error = "Invalid node.";
        return false;
    }

    if (connection.from == connection.to)
    {
        if (error) *error = "A node cannot connect to itself.";
        return false;
    }

    if ((int) connections.size() >= kMaxConnections)
    {
        if (error) *error = "Connection limit reached.";
        return false;
    }

    if (hasConnection (connection.from, connection.to, connection.kind))
    {
        if (error) *error = "That connection already exists.";
        return false;
    }

    if (connection.gain < 0.0f || connection.gain > 1.0f)
    {
        if (error) *error = "Connection gain must be between 0 and 1.";
        return false;
    }

    if (connection.kind == ConnectionKind::Feedback)
    {
        if (connection.delaySamples <= 0)
        {
            if (error) *error = "Feedback connections require a delay.";
            return false;
        }
        if (connection.gain > 0.95f)
        {
            if (error) *error = "Feedback gain must stay at or below 0.95.";
            return false;
        }
    }

    if (wouldCreateCycle (connection))
    {
        if (error) *error = "That connection would create an audio-rate cycle.";
        return false;
    }

    connections.push_back (connection);
    return true;
}

bool AudioGraph::removeConnection (NodeId from, NodeId to, ConnectionKind kind)
{
    const auto before = connections.size();
    connections.erase (std::remove_if (connections.begin(), connections.end(), [&] (const Connection& c) {
                           return c.from == from && c.to == to && c.kind == kind;
                       }),
                       connections.end());
    return connections.size() != before;
}

bool AudioGraph::validate (std::string* error) const
{
    if ((int) connections.size() > kMaxConnections)
    {
        if (error) *error = "Too many connections.";
        return false;
    }

    for (const auto& c : connections)
    {
        if (! isKnownNode (c.from) || ! isKnownNode (c.to) || c.from == c.to)
        {
            if (error) *error = "Invalid connection endpoint.";
            return false;
        }
        if (c.kind == ConnectionKind::Feedback && c.delaySamples <= 0)
        {
            if (error) *error = "Feedback connection without delay.";
            return false;
        }
        if (c.kind == ConnectionKind::Feedback && c.gain > 0.95f)
        {
            if (error) *error = "Feedback gain exceeds the safety limit.";
            return false;
        }
    }

    if (hasCycle (connections))
    {
        if (error) *error = "Audio-rate cycle detected.";
        return false;
    }

    return true;
}

std::vector<NodeId> AudioGraph::getRenderOrder (std::string* error) const
{
    if (! validate (error))
        return {};

    bool visited[nodeCount] {};
    std::vector<NodeId> order;
    order.reserve (nodeCount);

    for (int i = 0; i < nodeCount; ++i)
        if (isKnownNode ((NodeId) i))
            collectOrder ((NodeId) i, connections, visited, order);

    return order;
}

float AudioGraph::getGain (NodeId from, NodeId to, ConnectionKind kind) const
{
    for (const auto& c : connections)
        if (c.from == from && c.to == to && c.kind == kind)
            return c.gain;
    return 0.0f;
}
} // namespace acna
