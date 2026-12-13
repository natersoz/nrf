/**
 * @file test_observer.cc
 * Test for classes Observer and Observable.
 */

#include "gtest/gtest.h"
#include "observer.h"
#include "observable.h"

#include <cstddef>
#include <cassert>
#include <iostream>
#include <iterator>
#include <vector>

static constexpr bool const debug_print = false;

static observable<int> test_observable;

/**
 * @class test_observer
 * A simple observer which gets notifications of integers.
 */
class test_observer: public observer<int>
{
public:
    using observer<int>::observer;

    virtual ~test_observer() {};
    test_observer() = delete;

    explicit test_observer(int id): id_(id) {};

    virtual void notify(int const &notification) override;

    int get_id() const { return this->id_; }

private:
        int id_;
};

std::ostream& operator << (std::ostream &os, test_observer const &observer)
{
     std::cout << "test_observer[" << observer.get_id() << "]";
     return os;
};

void test_observer::notify(int const &notification)
{
    if (debug_print)
    {
        std::cout << *this << " received: " << notification << std::endl;
    }

    // When the value of the notification matches our id, detach from the
    // observable. This tests that the remove operation from the observer_list
    // works properly.
    if (notification == this->id_)
    {
        test_observable.detach(*this);
        if (debug_print)
        {
            std::cout << "observer " << this->id_ << " is attached: "
                      << this->is_attached() << std::endl;
        }
    }
};

static test_observer test_observer_1(1);
static test_observer test_observer_2(2);
static test_observer test_observer_3(3);
static test_observer test_observer_4(4);

TEST(Observer, AttachNotifyDetach)
{
    ASSERT_EQ(test_observable.get_observer_count(), 0u);
    ASSERT_FALSE(test_observer_1.is_attached());
    ASSERT_FALSE(test_observer_2.is_attached());
    ASSERT_FALSE(test_observer_3.is_attached());
    ASSERT_FALSE(test_observer_4.is_attached());

    test_observable.attach(test_observer_1);
    ASSERT_EQ(test_observable.get_observer_count(), 1u);
    ASSERT_TRUE(test_observer_1.is_attached());

    test_observable.attach(test_observer_2);
    ASSERT_EQ(test_observable.get_observer_count(), 2u);
    ASSERT_TRUE(test_observer_2.is_attached());

    test_observable.attach(test_observer_3);
    ASSERT_EQ(test_observable.get_observer_count(), 3u);
    ASSERT_TRUE(test_observer_3.is_attached());

    test_observable.attach(test_observer_4);
    ASSERT_EQ(test_observable.get_observer_count(), 4u);
    ASSERT_TRUE(test_observer_4.is_attached());

    test_observable.notify_all(1);
    ASSERT_EQ(test_observable.get_observer_count(), 3u);
    ASSERT_FALSE(test_observer_1.is_attached());

    test_observable.notify_all(1);
    ASSERT_EQ(test_observable.get_observer_count(), 3u);

    test_observable.notify_all(2);
    ASSERT_EQ(test_observable.get_observer_count(), 2u);
    ASSERT_FALSE(test_observer_2.is_attached());

    test_observable.notify_all(2);
    ASSERT_EQ(test_observable.get_observer_count(), 2u);

    test_observable.notify_all(3);
    ASSERT_EQ(test_observable.get_observer_count(), 1u);
    ASSERT_FALSE(test_observer_3.is_attached());

    test_observable.notify_all(4);
    ASSERT_EQ(test_observable.get_observer_count() , 0u);
    ASSERT_FALSE(test_observer_4.is_attached());
}

// ---------------------------------------------------------------------------
// ble::gap::event_observable
// ---------------------------------------------------------------------------

#include "ble/gap_event_observable.h"
#include "ble/profile_connectable.h"

namespace
{

/// A GAP observer which counts connect events and can detach itself
/// from within the notification.
class counting_gap_observer: public ble::gap::event_observer
{
public:
    explicit counting_gap_observer(ble::gap::event_observable& observable)
        : observable_(observable) {}

    void connect(uint16_t                   connection_handle,
                 ble::gap::address const&   peer_address,
                 uint8_t                    peer_address_id) override
    {
        (void)connection_handle;
        (void)peer_address;
        (void)peer_address_id;

        ++this->connect_count;
        if (this->detach_on_connect)
        {
            this->observable_.detach(*this);
        }
    }

    unsigned int connect_count     = 0u;
    bool         detach_on_connect = false;

private:
    ble::gap::event_observable& observable_;
};

/// Notify every observer attached to @p observable of a connect event.
void notify_connect(ble::gap::event_observable& observable)
{
    uint8_t const           peer_octets[6u] = {1u, 2u, 3u, 4u, 5u, 6u};
    ble::gap::address const peer_address(peer_octets, 0u);
    observable.for_each([&peer_address](ble::gap::event_observer& observer) {
        observer.connect(1u, peer_address, 0u);
    });
}

} // anonymous namespace

TEST(GapEventObservable, AttachTwiceNotifiesOnce)
{
    ble::gap::event_observable observable;
    counting_gap_observer      observer(observable);

    EXPECT_TRUE(observable.attach(observer));
    EXPECT_FALSE(observable.attach(observer));
    EXPECT_FALSE(observable.attach_first(observer));

    notify_connect(observable);
    EXPECT_EQ(observer.connect_count, 1u);

    EXPECT_TRUE(observable.detach(observer));
    EXPECT_FALSE(observable.detach(observer));

    notify_connect(observable);
    EXPECT_EQ(observer.connect_count, 1u);
}

TEST(GapEventObservable, DetachDuringNotification)
{
    ble::gap::event_observable observable;
    counting_gap_observer      observer_1(observable);
    counting_gap_observer      observer_2(observable);
    counting_gap_observer      observer_3(observable);

    observable.attach(observer_1);
    observable.attach(observer_2);
    observable.attach(observer_3);

    // The middle observer removes itself during notification; the observers
    // after it must still be notified.
    observer_2.detach_on_connect = true;
    notify_connect(observable);
    EXPECT_EQ(observer_1.connect_count, 1u);
    EXPECT_EQ(observer_2.connect_count, 1u);
    EXPECT_EQ(observer_3.connect_count, 1u);

    notify_connect(observable);
    EXPECT_EQ(observer_1.connect_count, 2u);
    EXPECT_EQ(observer_2.connect_count, 1u);
    EXPECT_EQ(observer_3.connect_count, 2u);
}

TEST(GapEventObservable, AttachFirstOrdering)
{
    ble::gap::event_observable observable;
    counting_gap_observer      observer_1(observable);
    counting_gap_observer      observer_2(observable);

    observable.attach(observer_1);
    observable.attach_first(observer_2);

    std::vector<ble::gap::event_observer*> order;
    observable.for_each([&order](ble::gap::event_observer& observer) {
        order.push_back(&observer);
    });

    ASSERT_EQ(order.size(), 2u);
    EXPECT_EQ(order[0], &observer_2);
    EXPECT_EQ(order[1], &observer_1);
}

// ---------------------------------------------------------------------------
// ble::profile::connectable::container
// Minimal stubs are needed to construct a ble::profile::connectable.
// ---------------------------------------------------------------------------

namespace
{

struct stub_stack: public ble::stack
{
    std::errc init(unsigned int, unsigned int) override { return std::errc(); }
    std::errc set_mtu_max_size(ble::att::length_t) override { return std::errc(); }
    std::errc enable()  override { return std::errc(); }
    std::errc disable() override { return std::errc(); }
    bool is_enabled() const override { return false; }
    version get_version() const override { return version{}; }
};

struct stub_gap_operations: public ble::gap::operations
{
    using status = ble::gap::operations::status;

    status connect(ble::gap::address const&,
                   ble::gap::connection_parameters const&) override
    { return status::success; }

    status connect_cancel() override { return status::success; }

    status disconnect(uint16_t, ble::hci::error_code) override
    { return status::success; }

    status connection_parameter_update_request(
        uint16_t, ble::gap::connection_parameters const&) override
    { return status::success; }

    status link_layer_length_update_request(
        uint16_t, uint16_t, uint16_t, uint16_t, uint16_t) override
    { return status::success; }

    status phy_update_request(uint16_t,
                              ble::gap::phy_layer_parameters,
                              ble::gap::phy_layer_parameters) override
    { return status::success; }

    status connection_secure(uint16_t) override { return status::success; }
    status pairing_request(uint16_t, bool,
                           ble::gap::security::pairing_request const&) override
    { return status::success; }

    status pairing_response(uint16_t, bool,
                            ble::gap::security::pairing_response const&) override
    { return status::success; }

    status security_authentication_key_response(uint16_t, uint8_t,
                                                uint8_t const*) override
    { return status::success; }

    status pairing_dhkey_response(uint16_t,
                                  ble::gap::security::dhkey const&) override
    { return status::success; }
};

struct stub_gatts_operations: public ble::gatts::operations
{
    std::errc notify(uint16_t, uint16_t, ble::att::length_t,
                              ble::att::length_t, void const*) override
    { return std::errc(0); }

    std::errc indicate(uint16_t, uint16_t, ble::att::length_t,
                                ble::att::length_t, void const*) override
    { return std::errc(0); }

    std::errc read_authorize_reply(uint16_t, uint16_t, ble::att::error_code,
                                   bool, ble::att::length_t,
                                   ble::att::length_t, void const*) override
    { return std::errc(); }

    std::errc write_authorize_reply(uint16_t, uint16_t, ble::att::error_code,
                                    bool, ble::att::length_t,
                                    ble::att::length_t, void const*) override
    { return std::errc(); }

    std::errc exchange_mtu_reply(uint16_t, ble::att::length_t) override
    { return std::errc(); }

    std::errc service_add(ble::gatt::service&) override { return std::errc(); }
};

/// A GATT server-only connectable built from stubs.
struct stub_connectable
{
    stub_stack                  stack;
    stub_gap_operations         gap_operations;
    ble::gap::connection        gap_connection{gap_operations};
    ble::gatts::event_observer  gatts_observer;
    stub_gatts_operations       gatts_operations;
    ble::profile::connectable   connectable{stack,
                                            gap_connection,
                                            gatts_observer,
                                            gatts_operations};
};

std::size_t count(ble::profile::connectable::container const& container)
{
    return static_cast<std::size_t>(
        std::distance(container.begin(), container.end()));
}

} // anonymous namespace

TEST(ConnectableContainer, AttachTwiceAddsOnce)
{
    ble::profile::connectable::container container;
    stub_connectable                     stub;

    EXPECT_FALSE(stub.connectable.is_linked());
    EXPECT_TRUE(container.attach(stub.connectable));
    EXPECT_TRUE(stub.connectable.is_linked());
    EXPECT_EQ(count(container), 1u);

    // Registering a second time must be rejected and leave the list intact.
    EXPECT_FALSE(container.attach(stub.connectable));
    EXPECT_EQ(count(container), 1u);
    EXPECT_EQ(&container.front(), &stub.connectable);

    EXPECT_TRUE(container.detach(stub.connectable));
    EXPECT_FALSE(stub.connectable.is_linked());
    EXPECT_EQ(count(container), 0u);
    EXPECT_TRUE(container.empty());

    EXPECT_FALSE(container.detach(stub.connectable));
}

TEST(ConnectableContainer, MultipleConnectables)
{
    ble::profile::connectable::container container;
    stub_connectable                     stub_1;
    stub_connectable                     stub_2;

    EXPECT_TRUE(container.attach(stub_1.connectable));
    EXPECT_TRUE(container.attach(stub_2.connectable));
    EXPECT_FALSE(container.attach(stub_1.connectable));
    EXPECT_EQ(count(container), 2u);

    EXPECT_TRUE(container.detach(stub_1.connectable));
    EXPECT_EQ(count(container), 1u);
    EXPECT_EQ(&container.front(), &stub_2.connectable);
}
