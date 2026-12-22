// Who the host listens to, kept apart from the game and from the network so hosttests/slots_test.cpp can check it.
// 1. A connection that is given a slot has HelloWaitMs to say hello (MHello); until it has, the host ignores everything
//    else it sends, and a slot nobody said hello in is given up again.
// 2. Over Steam, a message from someone who isn't (yet) in the lobby is held back for a few seconds, because the host's
//    view of the lobby can be a moment behind the guest's; it is passed on once the sender is a member and dropped after
//    HoldMs (or when too much is waiting, or too much from one sender).
#pragma once
#include <stdint.h>
#include <deque>
#include <string>

namespace slots {
const uint32_t HelloWaitMs = 10000;
const uint32_t HoldMs = 10000;   // as long as a connection has for its hello
const size_t HoldMaxMessages = 16, HoldMaxBytes = 256 * 1024, HoldPerSender = 4;

inline bool HelloOverdue(uint32_t now, uint32_t since) { return (uint32_t)(now - since) > HelloWaitMs; }
// a slot counts for the game (waiting for its acknowledgements, receiving broadcasts) only after its hello
inline bool InGame(bool saidHello) { return saidHello; }
inline bool MayHandle(bool saidHello, int type, int helloType) { return saidHello || type == helloType; }

class Held
{
public:
    // keeps a message of a non-member; false when it is dropped at once (full)
    bool Add(uint64_t from, const std::string& data, uint32_t now)
    {
        if (q.size() >= HoldMaxMessages || bytes + data.size() > HoldMaxBytes || CountFrom(from) >= HoldPerSender) return false;
        q.push_back({ from, data, now }); bytes += data.size();
        return true;
    }
    // the oldest held message whose sender is a member now; the ones held too long are dropped on the way
    template <typename IsMember> bool Take(uint32_t now, IsMember isMember, uint64_t& from, std::string& data)
    {
        for (auto it = q.begin(); it != q.end();)
        {
            if ((uint32_t)(now - it->since) > HoldMs) { bytes -= it->data.size(); it = q.erase(it); continue; }
            if (isMember(it->from)) { from = it->from; data = it->data; bytes -= it->data.size(); q.erase(it); return true; }
            ++it;
        }
        return false;
    }
    size_t Count() const { return q.size(); }
    size_t CountFrom(uint64_t from) const { size_t n = 0; for (const Item& i : q) if (i.from == from) n++; return n; }
    void Clear() { q.clear(); bytes = 0; }
private:
    struct Item { uint64_t from; std::string data; uint32_t since; };
    std::deque<Item> q;
    size_t bytes = 0;
};
}
