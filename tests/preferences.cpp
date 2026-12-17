// SPDX-License-Identifier: Apache-2.0
#include "preferences.h"
#include <cstdlib>
#include <iostream>
#include <limits>

namespace {
using Session = swipelab::SessionPreferences;
using Field = Session::Field;
int checks = 0;
void check(bool ok, const char* name) {
    if (!ok) {
        std::cerr << "FAIL: " << name << '\n';
        std::exit(1);
    }
    ++checks;
}
}

int main() {
    // Example host. The UI displays the original ranked list and can
    // highlight the alternative by source index. Only explicit taps teach.
    Session session;
    const kb_candidate words[] = {{"plane", 0.06f}, {"plan", 0.f}, {"plain", 0.07f}};
    const Session::Id ids[] = {42, 7, 83};
    kb_result ranked[3]{};
    const int count = kb_rerank(words, 3, nullptr, ranked, 3);
    check(count == 3 && ranked[0].source_index == 1, "host baseline");
    const Session::List list{ids, ranked, count};
    const auto twice = [&](Session::List input) {
        session.recordPick(input, 0);
        session.recordPick(input, 0);
    };
    twice(list);
    check(session.alternative(list) == -1, "default off");
    session.beginField(true, Field::Ordinary);
    session.recordPick(list, 0);
    check(session.alternative(list) == -1 && session.alternative(list) == -1,
          "display cannot teach");
    session.recordPick(list, 0);
    check(session.alternative(list) == 0 && ranked[0].source_index == 1,
          "second tap suggests without rewriting the ranking");
    Session independent;
    independent.beginField(true, Field::Ordinary);
    check(independent.alternative(list) == -1, "host isolation");
    const Session::Id reordered[] = {7, 42};
    kb_result pair[] = {{0, -0.06f, 0.06f}, {1, 0.f, 0.f}};
    const Session::List current{reordered, pair, 2};
    check(session.alternative(current) == 1, "IDs survive reordering");
    pair[0].adjusted_cost = -0.11f;
    check(session.alternative(current) == -1, "strong evidence wins");
    pair[0].adjusted_cost = -0.06f;
    const Session::Id changes[][2] = {{7,83}, {83,42}, {0,42}, {7,0}, {7,7}};
    for (auto& change : changes)
        check(session.alternative({change, pair, 2}) == -1, "missing, unrelated or invalid ID");
    session.recordPick(list, -1);
    session.recordPick(list, 3);
    check(session.alternative(list) == 0, "invalid picks ignored");
    session.recordPick(list, 2);
    session.recordPick(list, 0);
    check(session.alternative(list) == -1, "changed mind restarts confirmation");
    session.recordPick(list, 0);
    session.recordPick(list, 1);
    check(session.alternative(list) == -1, "choosing leader removes override");
    for (auto field : {Field::Sensitive, Field::Unknown, Field::Ordinary}) {
        twice(list);
        check(session.alternative(list) == 0, "ordinary opt-in");
        session.beginField(field != Field::Ordinary, field);
        twice(list);
        check(session.alternative(list) == -1, "private, unknown or opt-out");
        session.beginField(true, Field::Ordinary);
        check(session.alternative(list) == -1, "field isolation");
    }
    twice(list);
    for (Session::Id id = 100; id < 132; ++id) {
        const Session::Id fresh[] = {42, id, 83};
        twice({fresh, ranked, 3});
    }
    check(session.alternative(list) == -1, "bounded eviction");
    twice(list);
    const Session::List malformed[] = {{nullptr,pair,2}, {ids,nullptr,2}, {ids,pair,65},
                                       {ids,pair,0}, {ids,pair,-1}};
    for (auto bad : malformed) {
        twice(bad);
        check(session.alternative(bad) == -1, "invalid list rejected");
    }
    const kb_result invalid[] = {{0,0,0}, {-1,0,0}, {2,0,0}, {1,-1,0},
                                 {1,std::numeric_limits<float>::quiet_NaN(),0}};
    for (auto bad : invalid) {
        pair[1] = bad;
        twice(current);
        check(session.alternative(current) == -1, "invalid ranking rejected");
    }
    check(session.alternative(list) == 0, "bad lists cannot alter preferences");
    session.reset();
    twice(list);
    check(session.alternative(list) == -1, "reset also disables learning");
    std::cout << checks << " session preference checks passed.\n";
}
