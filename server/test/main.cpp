#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <cstring>
#include <iostream>

#include "../server.hpp"

#ifdef LIVE_UNITTESTS
TEST(EchoServerConnection, JustListeningViaServer) {
    char message[MESSAGE_MAX_SIZE] = {0};
    std::string message_to_send;
    connection_view_t conn_view;
    bool is_non_blocking = false;

    server_t server(is_non_blocking);
    EXPECT_EQ(server.is_healthy(), true);

    while (true) {
        EXPECT_GE(server.receive(message, conn_view), 0);  // requirement for "SendZero" test
        message_to_send = message;

        int bytes = server.send(message_to_send);
        EXPECT_GE(bytes, 0);
        EXPECT_LT(bytes, MESSAGE_MAX_SIZE);

        if (message_to_send == "exit") {
            break;
        }
        std::memset(message, 0, bytes);
    }
}
#endif

using ::testing::_;
using ::testing::AtLeast;
using ::testing::Return;

struct mock_network_api : public base_api, traits::non_copyable {
    MOCK_METHOD(int, send, (std::string&), (override));
    MOCK_METHOD(int, send_by_view, ((std::string_view), (const connection_view_t*)), (override));
    MOCK_METHOD(int, recv, ((char*), (connection_view_t&)), (override));
    MOCK_METHOD(bool, is_healthy, (), (override));
    MOCK_METHOD(bool, is_non_blocking, (), (const, override));
};

TEST(MockServer, SendAndReceiveOnce) {
    char message[MESSAGE_MAX_SIZE] = {0};
    std::string message_to_send;

    std::unique_ptr<mock_network_api> sapi = std::make_unique<mock_network_api>();
    mock_network_api& sapi_ref = *sapi;
    connection_view_t view;

    EXPECT_CALL(sapi_ref, is_healthy()).WillOnce(Return(true));
    EXPECT_CALL(sapi_ref, recv(message, _)).WillOnce(Return(42));
    EXPECT_CALL(sapi_ref, send(message_to_send)).WillOnce(Return(42));

    server_t server(std::move(sapi));

    EXPECT_EQ(server.receive(message, view), 42);
    message_to_send = message;
    EXPECT_EQ(server.send(message_to_send), 42);
}

TEST(MockServer, SendAndReceiveTwice) {
    char message[MESSAGE_MAX_SIZE] = {0};
    std::string message_to_send;

    std::unique_ptr<mock_network_api> sapi = std::make_unique<mock_network_api>();
    mock_network_api& sapi_ref = *sapi;
    connection_view_t view;

    EXPECT_CALL(sapi_ref, is_healthy()).Times(1).WillOnce(Return(true));
    EXPECT_CALL(sapi_ref, recv(message, _)).Times(2).WillRepeatedly(Return(84));
    EXPECT_CALL(sapi_ref, send(message_to_send)).Times(2).WillRepeatedly(Return(84));

    server_t server(std::move(sapi));

    for (int i = 0; i < 2; i++) {
        EXPECT_EQ(server.receive(message, view), 84);
        message_to_send = message;
        EXPECT_EQ(server.send(message_to_send), 84);
    }
}

TEST(MockServer, SendAndReceiveNTimes) {
    char message[MESSAGE_MAX_SIZE] = {0};
    std::string message_to_send;

    int n = 1'000;

    std::unique_ptr<mock_network_api> sapi = std::make_unique<mock_network_api>();
    mock_network_api& sapi_ref = *sapi;
    connection_view_t view;

    EXPECT_CALL(sapi_ref, is_healthy()).Times(n + 1).WillRepeatedly(Return(true));
    EXPECT_CALL(sapi_ref, recv(message, _)).Times(n).WillRepeatedly(Return(24));
    EXPECT_CALL(sapi_ref, send(message_to_send)).Times(n).WillRepeatedly(Return(24));

    server_t server(std::move(sapi));

    for (int i = 0; i < n; i++) {
        EXPECT_EQ(server.receive(message, view), 24);
        message_to_send = message;
        EXPECT_EQ(server.send(message_to_send), 24);
        EXPECT_EQ(server.is_healthy(), true);
    }
}

TEST(MockServer, CheckServerAfterWork) {
    char message[MESSAGE_MAX_SIZE] = {0};
    std::string message_to_send;

    int n = 4;

    std::unique_ptr<mock_network_api> sapi = std::make_unique<mock_network_api>();
    mock_network_api& sapi_ref = *sapi;
    connection_view_t view;

    EXPECT_CALL(sapi_ref, is_healthy()).Times(2).WillRepeatedly(Return(true));
    EXPECT_CALL(sapi_ref, recv(message, _)).Times(n).WillRepeatedly(Return(16));
    EXPECT_CALL(sapi_ref, send(message_to_send)).Times(n).WillRepeatedly(Return(16));

    server_t server(std::move(sapi));

    for (int i = 0; i < n; i++) {
        EXPECT_EQ(server.receive(message, view), 16);
        message_to_send = message;
        EXPECT_EQ(server.send(message_to_send), 16);
    }
    EXPECT_EQ(server.is_healthy(), true);

    server.~server_t();
    EXPECT_EQ(server.is_healthy(), false);
}

TEST(MockServer, SendAndReceiveByAPI) {
    char message[MESSAGE_MAX_SIZE] = {0};
    std::string message_to_send;
    connection_view_t view;

    int i, n = 4;

    mock_network_api sapi = {};
    EXPECT_CALL(sapi, is_healthy()).Times(2).WillRepeatedly(Return(true));
    EXPECT_CALL(sapi, recv(message, _)).Times(n).WillRepeatedly(Return(8));
    EXPECT_CALL(sapi, send(message_to_send)).Times(n).WillRepeatedly(Return(8));

    EXPECT_EQ(sapi.is_healthy(), true);
    for (i = 0; i < n; i++) {
        EXPECT_EQ(sapi.recv(message, view), 8);
        message_to_send = message;
        EXPECT_EQ(sapi.send(message_to_send), 8);
        EXPECT_EQ(std::string(message), message_to_send);
    }
    EXPECT_EQ(i, n);
    EXPECT_EQ(sapi.is_healthy(), true);
}
