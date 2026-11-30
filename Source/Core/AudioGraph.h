#pragma once

#include <string>
#include <vector>

namespace acna
{
enum class NodeId
{
    Abyss = 0,
    Fracture,
    Harvest,
    Shard,
    Phantom,
    Subcore,
    Filter,
    Distortion,
    Output,
    Mutant,
    Parasite,
    Void,
    Count
};

enum class ConnectionKind
{
    Audio,
    Fm,
    Control,
    Feedback,
    Spectral
};

struct Connection
{
    NodeId from = NodeId::Abyss;
    NodeId to = NodeId::Output;
    ConnectionKind kind = ConnectionKind::Audio;
    float gain = 1.0f;
    int delaySamples = 0;
};

const char* getNodeName (NodeId node) noexcept;
const char* getConnectionKindName (ConnectionKind kind) noexcept;

/**
    The audio routing graph.

    Rules enforced by addConnection/validate:
      * no duplicate edges;
      * a hard limit on edge count;
      * no zero-delay cycles;
      * explicit Feedback edges must carry a delay and bounded gain.

    Phase 0 renders a constrained, parameter-driven subset of this graph in
    the audio callback. The graph itself is the validated model that the
    matrix UI and the later free-routing phase will edit.
*/
class AudioGraph
{
public:
    static constexpr int kMaxConnections = 64;

    AudioGraph();

    void resetToDefault();

    /** Adds an edge if it keeps the graph valid. On failure returns false and
        optionally fills error with a human-readable reason. */
    bool addConnection (const Connection& connection, std::string* error = nullptr);
    bool removeConnection (NodeId from, NodeId to, ConnectionKind kind);
    void clear();

    bool validate (std::string* error = nullptr) const;
    std::vector<NodeId> getRenderOrder (std::string* error = nullptr) const;
    float getGain (NodeId from, NodeId to, ConnectionKind kind) const;

    const std::vector<Connection>& getConnections() const noexcept { return connections; }

private:
    bool hasConnection (NodeId from, NodeId to, ConnectionKind kind) const;
    bool wouldCreateCycle (const Connection& candidate) const;

    std::vector<Connection> connections;
};
} // namespace acna
