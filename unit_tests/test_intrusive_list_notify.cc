/**
 * @file test_intrusive_list_notify.cc
 * @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
 */

#include "gtest/gtest.h"
#include "intrusive_list_notify.h"

#include <boost/intrusive/list.hpp>

#include <functional>
#include <vector>

namespace
{

struct node
{
    using hook_type = boost::intrusive::list_member_hook<
        boost::intrusive::link_mode<boost::intrusive::auto_unlink>>;

    explicit node(int node_id): id(node_id) {}

    int const   id;
    hook_type   hook;
};

using list_type = boost::intrusive::list<
    node,
    boost::intrusive::constant_time_size<false>,
    boost::intrusive::member_hook<node, node::hook_type, &node::hook>>;

class IntrusiveListNotifyTest: public ::testing::Test
{
protected:
    void SetUp() override
    {
        for (node* n : {&a, &b, &c, &d}) { list.push_back(*n); }
    }

    /// Notify, calling action for each node after recording it.
    std::vector<int> notify(std::function<bool(node&)> const& action)
    {
        std::vector<int> notified;
        intrusive_list_notify(list, [&](node& n) {
            notified.push_back(n.id);
            return action(n);
        });
        return notified;
    }

    std::vector<int> contents() const
    {
        std::vector<int> ids;
        for (node const& n : list) { ids.push_back(n.id); }
        return ids;
    }

    node a{1}, b{2}, c{3}, d{4}, e{5};
    list_type list;
};

using ids = std::vector<int>;

TEST_F(IntrusiveListNotifyTest, NotifiesInOrder)
{
    EXPECT_EQ(notify([](node&) { return true; }), (ids{1, 2, 3, 4}));
    EXPECT_EQ(contents(), (ids{1, 2, 3, 4}));
}

TEST_F(IntrusiveListNotifyTest, EmptyList)
{
    list.clear();
    EXPECT_EQ(notify([](node&) { return true; }), ids{});
}

TEST_F(IntrusiveListNotifyTest, StopsEarlyAndRestoresOrder)
{
    EXPECT_EQ(notify([](node& n) { return n.id != 2; }), (ids{1, 2}));
    EXPECT_EQ(contents(), (ids{1, 2, 3, 4}));
}

TEST_F(IntrusiveListNotifyTest, UnlinkSelf)
{
    EXPECT_EQ(notify([](node& n) { n.hook.unlink(); return true; }),
              (ids{1, 2, 3, 4}));
    EXPECT_EQ(contents(), ids{});
}

TEST_F(IntrusiveListNotifyTest, UnlinkNext)
{
    EXPECT_EQ(notify([this](node& n) {
                  if (n.id == 1) { b.hook.unlink(); }
                  return true;
              }),
              (ids{1, 3, 4}));
    EXPECT_EQ(contents(), (ids{1, 3, 4}));
}

TEST_F(IntrusiveListNotifyTest, UnlinkPreviousAndAllRemaining)
{
    EXPECT_EQ(notify([this](node& n) {
                  if (n.id == 2)
                  {
                      for (node* other : {&a, &c, &d}) { other->hook.unlink(); }
                  }
                  return true;
              }),
              (ids{1, 2}));
    EXPECT_EQ(contents(), (ids{2}));
}

TEST_F(IntrusiveListNotifyTest, LinkedDuringNotifyIsNotNotified)
{
    EXPECT_EQ(notify([this](node& n) {
                  if (n.id == 2) { list.push_back(e); }
                  return true;
              }),
              (ids{1, 2, 3, 4}));
    EXPECT_TRUE(e.hook.is_linked());
    EXPECT_EQ(contents().size(), 5u);
}

TEST_F(IntrusiveListNotifyTest, DestroyedDuringNotify)
{
    auto* temporary = new node(6);
    list.push_back(*temporary);
    EXPECT_EQ(notify([temporary](node& n) {
                  if (n.id == 3) { delete temporary; }
                  return true;
              }),
              (ids{1, 2, 3, 4}));
    EXPECT_EQ(contents(), (ids{1, 2, 3, 4}));
}

} // anonymous namespace
