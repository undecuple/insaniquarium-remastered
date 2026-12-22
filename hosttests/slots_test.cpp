// Host tests for mods/coop/slots.h: the hello rule and the hold-back of messages from people not in the lobby (yet).
#include "check.h"
#include "../mods/coop/slots.h"

int main()
{
    using namespace slots;
    // hello first
    CHECK(MayHandle(true, 5, 1)); CHECK(MayHandle(false, 1, 1));
    CHECK(!MayHandle(false, 5, 1)); CHECK(!MayHandle(false, 0, 1));
    CHECK(InGame(true)); CHECK(!InGame(false));   // a silent slot is not waited for and gets no broadcasts
    // the wait for a hello, also across the tick counter wrapping round
    CHECK(!HelloOverdue(1000, 1000)); CHECK(!HelloOverdue(1000 + HelloWaitMs, 1000)); CHECK(HelloOverdue(1000 + HelloWaitMs + 1, 1000));
    CHECK(!HelloOverdue(5, 0xfffffff0u)); CHECK(HelloOverdue(HelloWaitMs + 100, 0xfffffff0u));

    // held messages
    Held h; uint64_t from = 0; std::string data;
    auto nobody = [](uint64_t) { return false; };
    auto only7 = [](uint64_t id) { return id == 7; };
    CHECK(h.Add(7, "a", 100)); CHECK(h.Add(8, "b", 100)); CHECK(h.Add(7, "c", 120));
    CHECK(!h.Take(200, nobody, from, data)); CHECK(h.Count() == 3);                 // nobody is a member: all stay
    CHECK(h.Take(200, only7, from, data) && from == 7 && data == "a");              // oldest of the member's first
    CHECK(h.Take(200, only7, from, data) && from == 7 && data == "c");
    CHECK(!h.Take(200, only7, from, data)); CHECK(h.Count() == 1);                  // 8 still waits
    CHECK(!h.Take(100 + HoldMs, nobody, from, data) && h.Count() == 1);   // 8 is still held at exactly HoldMs
    CHECK(!h.Take(100 + HoldMs + 1, only7, from, data)); CHECK(h.Count() == 0);     // held too long: dropped
    // limits
    Held f; bool all = true;
    for (size_t i = 0; i < HoldMaxMessages; i++) all = all && f.Add(i, "x", 0);
    CHECK(all); CHECK(!f.Add(99, "x", 0)); CHECK(f.Count() == HoldMaxMessages);
    Held q; bool five = true;                       // one sender cannot use up the room of the others
    for (int i = 0; i < 4; i++) five = five && q.Add(9, "m", 0);
    CHECK(five); CHECK(!q.Add(9, "m", 0)); CHECK(q.CountFrom(9) == 4); CHECK(q.Add(10, "m", 0));
    CHECK(!q.Take(HoldMs, nobody, from, data) && q.Count() == 5); CHECK(!q.Take(HoldMs + 1, nobody, from, data) && q.Count() == 0);   // dropped only after HoldMs
    Held g; CHECK(!g.Add(1, std::string(HoldMaxBytes + 1, 'x'), 0)); CHECK(g.Add(1, std::string(HoldMaxBytes, 'x'), 0)); CHECK(!g.Add(1, "y", 0));
    f.Clear(); CHECK(f.Count() == 0);
    return Done("slots");
}
