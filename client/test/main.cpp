#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <iostream>
#include <random>

#include "../client.hpp"

#ifdef LIVE_UNITTESTS
TEST(ClientConnectionSendShortMessage, SendZero) {
    char recv_message[MESSAGE_MAX_SIZE] = {0};
    std::string zero_message = {};
    socklen_t peer_addr_len = 0;
    int n = 0;

    socket_t csock(socket_t::type_e::CLIENT_SOCKET);
    EXPECT_EQ(csock.is_initialized(), true);

    peer_addr_len = sizeof(csock.get_peer_addr());
    EXPECT_GT(peer_addr_len, 0);

    if ((n = sendto(csock.get_socket_fd(), zero_message.c_str(), zero_message.size() * sizeof(recv_message[0]), 0,
                    (struct sockaddr*)&csock.get_peer_addr(), peer_addr_len)) < 0) {
        std::cerr << __PRETTY_FUNCTION__ << ": failed to sendto; n = " << n << std::endl;
    }
    EXPECT_EQ(n, 0);

    if ((n = recvfrom(csock.get_socket_fd(), recv_message, MESSAGE_MAX_SIZE - 1, 0,
                      (struct sockaddr*)&csock.get_peer_addr(), &peer_addr_len)) < 0) {
        std::cerr << __PRETTY_FUNCTION__ << ": failed to recvfrom; n = " << n << std::endl;
    }
    EXPECT_EQ(n, 0);
    recv_message[n] = 0;

    EXPECT_EQ(std::string(recv_message), zero_message);
}

TEST(ClientConnectionSendShortMessage, SendOneKB) {
    char recv_message[MESSAGE_MAX_SIZE] = {0};
    const std::string alphabet = "abcdefghigklmnopqrstuvwxyz0123456789";
    const size_t alphabet_len = alphabet.size();

    socklen_t peer_addr_len = 0;
    int n = 0, i = 0, max_messages = 1024;

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> distrib(0, max_messages * 4);

    socket_t csock(socket_t::type_e::CLIENT_SOCKET);
    EXPECT_EQ(csock.is_initialized(), true);

    peer_addr_len = sizeof(csock.get_peer_addr());
    EXPECT_GT(peer_addr_len, 0);

    std::string messages_to_send[max_messages] = {};
    for (i = 0; i < max_messages; i++) {
        messages_to_send[i] = alphabet[distrib(gen) % alphabet_len];
    }
    for (i = 0; i < max_messages; i++) {
        if ((n = sendto(csock.get_socket_fd(), messages_to_send[i].c_str(),
                        messages_to_send[i].size() * sizeof(recv_message[0]), 0,
                        (struct sockaddr*)&csock.get_peer_addr(), peer_addr_len)) < 0) {
            std::cerr << __PRETTY_FUNCTION__ << ": failed to sendto; n = " << n << std::endl;
        }
        EXPECT_GT(n, 0);

        if ((n = recvfrom(csock.get_socket_fd(), recv_message, MESSAGE_MAX_SIZE - 1, 0,
                          (struct sockaddr*)&csock.get_peer_addr(), &peer_addr_len)) < 0) {
            std::cerr << __PRETTY_FUNCTION__ << ": failed to recvfrom; n = " << n << std::endl;
        }
        EXPECT_GT(n, 0);
        recv_message[n] = 0;

        EXPECT_EQ(std::string(recv_message), messages_to_send[i]);
    }
    EXPECT_EQ(i, max_messages);
}

TEST(ClientConnectionSendShortMessage, SendTwoKB) {
    char recv_message[MESSAGE_MAX_SIZE] = {0};
    const std::string alphabet = "abcdefghigklmnopqrstuvwxyz0123456789";
    const size_t alphabet_len = alphabet.size();

    socklen_t peer_addr_len = 0;
    int n = 0, i = 0, max_messages = 1024;

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> distrib(0, max_messages * 4);

    socket_t csock(socket_t::type_e::CLIENT_SOCKET);
    EXPECT_EQ(csock.is_initialized(), true);

    peer_addr_len = sizeof(csock.get_peer_addr());
    EXPECT_GT(peer_addr_len, 0);

    std::string messages_to_send[max_messages] = {};
    for (i = 0; i < max_messages; i++) {
        messages_to_send[i] = alphabet[distrib(gen) % alphabet_len];
        messages_to_send[i] += alphabet[distrib(gen) % alphabet_len];
    }

    for (i = 0; i < max_messages; i++) {
        if ((n = sendto(csock.get_socket_fd(), messages_to_send[i].c_str(),
                        messages_to_send[i].size() * sizeof(recv_message[0]), 0,
                        (struct sockaddr*)&csock.get_peer_addr(), peer_addr_len)) < 0) {
            std::cerr << __PRETTY_FUNCTION__ << ": failed to sendto; n = " << n << std::endl;
        }
        EXPECT_GT(n, 0);

        if ((n = recvfrom(csock.get_socket_fd(), recv_message, MESSAGE_MAX_SIZE - 1, 0,
                          (struct sockaddr*)&csock.get_peer_addr(), &peer_addr_len)) < 0) {
            std::cerr << __PRETTY_FUNCTION__ << ": failed to recvfrom; n = " << n << std::endl;
        }
        EXPECT_GT(n, 0);

        recv_message[n] = 0;

        EXPECT_EQ(std::string(recv_message), messages_to_send[i]);
    }
    EXPECT_EQ(i, max_messages);
}

TEST(ClientConnectionSendShortMessage, SendThreeKB) {
    char recv_message[MESSAGE_MAX_SIZE] = {0};
    const std::string alphabet = "abcdefghigklmnopqrstuvwxyz0123456789";
    const size_t alphabet_len = alphabet.size();

    socklen_t peer_addr_len = 0;
    int n = 0, i = 0, max_messages = 1024;

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> distrib(0, max_messages * 4);

    socket_t csock(socket_t::type_e::CLIENT_SOCKET);
    EXPECT_EQ(csock.is_initialized(), true);

    peer_addr_len = sizeof(csock.get_peer_addr());
    EXPECT_GT(peer_addr_len, 0);

    std::string messages_to_send[max_messages] = {};
    for (i = 0; i < max_messages; i++) {
        messages_to_send[i] = alphabet[distrib(gen) % alphabet_len];
        messages_to_send[i] += alphabet[distrib(gen) % alphabet_len];
        messages_to_send[i] += alphabet[distrib(gen) % alphabet_len];
    }

    for (i = 0; i < max_messages; i++) {
        if ((n = sendto(csock.get_socket_fd(), messages_to_send[i].c_str(),
                        messages_to_send[i].size() * sizeof(recv_message[0]), 0,
                        (struct sockaddr*)&csock.get_peer_addr(), peer_addr_len)) < 0) {
            std::cerr << __PRETTY_FUNCTION__ << ": failed to sendto; n = " << n << std::endl;
        }
        EXPECT_GT(n, 0);

        if ((n = recvfrom(csock.get_socket_fd(), recv_message, MESSAGE_MAX_SIZE - 1, 0,
                          (struct sockaddr*)&csock.get_peer_addr(), &peer_addr_len)) < 0) {
            std::cerr << __PRETTY_FUNCTION__ << ": failed to recvfrom; n = " << n << std::endl;
        }
        EXPECT_GT(n, 0);

        recv_message[n] = 0;

        EXPECT_EQ(std::string(recv_message), messages_to_send[i]);
    }
    EXPECT_EQ(i, max_messages);
}

TEST(ClientConnectionSendTooBigMessage, SendMessageMessageSizeMultiply2) {
    char recv_message[MESSAGE_MAX_SIZE] = {0};
    char too_big_message[MESSAGE_MAX_SIZE * 2] = {};
    memset(too_big_message, 'A', sizeof(too_big_message));
    too_big_message[MESSAGE_MAX_SIZE * 2 - 1] = '\0';
    std::string result_message = too_big_message;

    socklen_t peer_addr_len = 0;
    int n = 0;

    socket_t csock(socket_t::type_e::CLIENT_SOCKET);
    EXPECT_EQ(csock.is_initialized(), true);

    peer_addr_len = sizeof(csock.get_peer_addr());
    EXPECT_GT(peer_addr_len, 0);

    if ((n = sendto(csock.get_socket_fd(), result_message.c_str(), result_message.size() * sizeof(recv_message[0]), 0,
                    (struct sockaddr*)&csock.get_peer_addr(), peer_addr_len)) < 0) {
        std::cerr << __PRETTY_FUNCTION__ << ": failed to sendto; n = " << n << std::endl;
    }
    EXPECT_EQ(n, result_message.size());

    if ((n = recvfrom(csock.get_socket_fd(), recv_message, MESSAGE_MAX_SIZE - 1, 0,
                      (struct sockaddr*)&csock.get_peer_addr(), &peer_addr_len)) < 0) {
        std::cerr << __PRETTY_FUNCTION__ << ": failed to recvfrom; n = " << n << std::endl;
    }
    EXPECT_EQ(n, MESSAGE_MAX_SIZE - 1);
    recv_message[n] = 0;

    EXPECT_EQ(result_message.substr(0, n), std::string(recv_message));
}

TEST(ClientConnectionSendShortMessageViaNAPI, SendOneKB) {
    char recv_message[MESSAGE_MAX_SIZE] = {0};
    const std::string alphabet = "abcdefghigklmnopqrstuvwxyz0123456789";
    const size_t alphabet_len = alphabet.size();

    int i = 0, max_messages = 1024;

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> distrib(0, max_messages * 4);
    connection_view_t conn_view;

    network_api capi(socket_t::type_e::CLIENT_SOCKET);
    EXPECT_EQ(capi.is_healthy(), true);

    std::string messages_to_send[max_messages] = {};
    for (i = 0; i < max_messages; i++) {
        messages_to_send[i] = alphabet[distrib(gen) % alphabet_len];
        messages_to_send[i] += alphabet[distrib(gen) % alphabet_len];
        messages_to_send[i] += alphabet[distrib(gen) % alphabet_len];
    }
    EXPECT_EQ(i, max_messages);

    for (i = 0; i < max_messages; i++) {
        EXPECT_GT(capi.send(messages_to_send[i]), 0);
        EXPECT_GT(capi.recv(recv_message, conn_view), 0);
        EXPECT_EQ(std::string(recv_message), messages_to_send[i]);
    }
    EXPECT_EQ(i, max_messages);
}

// MUST BE LAST
TEST(Finish, LastTest) {
    char recv_message[MESSAGE_MAX_SIZE] = {0};
    std::string message = "exit";

    socklen_t peer_addr_len = 0;
    int n = 0;

    socket_t csock(socket_t::type_e::CLIENT_SOCKET);
    EXPECT_EQ(csock.is_initialized(), true);

    peer_addr_len = sizeof(csock.get_peer_addr());
    EXPECT_GT(peer_addr_len, 0);

    if ((n = sendto(csock.get_socket_fd(), message.c_str(), message.size() * sizeof(recv_message[0]), 0,
                    (struct sockaddr*)&csock.get_peer_addr(), peer_addr_len)) < 0) {
        std::cerr << __PRETTY_FUNCTION__ << ": failed to sendto; n = " << n << std::endl;
    }
    EXPECT_EQ(n, message.size());

    if ((n = recvfrom(csock.get_socket_fd(), recv_message, MESSAGE_MAX_SIZE - 1, 0,
                      (struct sockaddr*)&csock.get_peer_addr(), &peer_addr_len)) < 0) {
        std::cerr << __PRETTY_FUNCTION__ << ": failed to recvfrom; n = " << n << std::endl;
    }
    EXPECT_GT(n, 0);

    recv_message[n] = 0;

    EXPECT_EQ(message, std::string(recv_message));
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

TEST(MockClientNetAPI, SendAndReceiveOnce) {
    char recv_message[MESSAGE_MAX_SIZE] = {0};
    std::string message_to_send = "";
    connection_view_t view;

    mock_network_api capi = {};
    EXPECT_CALL(capi, is_healthy()).Times(1).WillOnce(Return(true));
    EXPECT_CALL(capi, recv(recv_message, _)).Times(1).WillOnce(Return(42));
    EXPECT_CALL(capi, send(message_to_send)).Times(1).WillOnce(Return(42));

    EXPECT_EQ(capi.is_healthy(), true);
    EXPECT_EQ(capi.send(message_to_send), 42);
    EXPECT_EQ(capi.recv(recv_message, view), 42);
    EXPECT_EQ(std::string(recv_message), message_to_send);
}

TEST(MockClientNetAPI, SendAndReceiveTwice) {
    int n = 2;
    char recv_message[MESSAGE_MAX_SIZE] = {0};
    std::string messages_to_send[n] = {};
    connection_view_t view;

    mock_network_api capi = {};
    EXPECT_CALL(capi, is_healthy()).Times(1).WillOnce(Return(true));
    EXPECT_CALL(capi, recv(recv_message, _)).Times(n).WillRepeatedly(Return(84));
    EXPECT_CALL(capi, send(_)).Times(n).WillRepeatedly(Return(84));

    EXPECT_EQ(capi.is_healthy(), true);

    for (int i = 0; i < n; i++) {
        EXPECT_EQ(capi.send(messages_to_send[i]), 84);
        EXPECT_EQ(capi.recv(recv_message, view), 84);
        EXPECT_EQ(std::string(recv_message), messages_to_send[i]);
    }
}

TEST(MockClientNetAPI, SendAndReceiveNTimes) {
    int n = 1'000;
    char recv_message[MESSAGE_MAX_SIZE] = {0};
    std::string messages_to_send[n] = {};
    connection_view_t view;

    mock_network_api capi = {};
    EXPECT_CALL(capi, is_healthy()).Times(n).WillRepeatedly(Return(true));
    EXPECT_CALL(capi, recv(recv_message, _)).Times(n).WillRepeatedly(Return(21));
    EXPECT_CALL(capi, send(_)).Times(n).WillRepeatedly(Return(21));

    for (int i = 0; i < n; i++) {
        EXPECT_EQ(capi.is_healthy(), true);
        EXPECT_EQ(capi.send(messages_to_send[i]), 21);
        EXPECT_EQ(capi.recv(recv_message, view), 21);
        EXPECT_EQ(std::string(recv_message), messages_to_send[i]);
    }
}

TEST(MockClientNetAPI, CheckApiAfterWork) {
    int n = 4;
    char recv_message[MESSAGE_MAX_SIZE] = {0};
    std::string messages_to_send[n] = {};
    connection_view_t view;

    mock_network_api capi = {};
    EXPECT_CALL(capi, is_healthy()).Times(2).WillRepeatedly(Return(true));
    EXPECT_CALL(capi, recv(recv_message, _)).Times(n).WillRepeatedly(Return(16));
    EXPECT_CALL(capi, send(_)).Times(n).WillRepeatedly(Return(16));

    EXPECT_EQ(capi.is_healthy(), true);
    for (int i = 0; i < n; i++) {
        EXPECT_EQ(capi.send(messages_to_send[i]), 16);
        EXPECT_EQ(capi.recv(recv_message, view), 16);
        EXPECT_EQ(std::string(recv_message), messages_to_send[i]);
    }
    EXPECT_EQ(capi.is_healthy(), true);
}

TEST(MockClient, SendAndReceiveNTimes) {
    int n = 1'000;
    char recv_message[MESSAGE_MAX_SIZE] = {0};
    std::string messages_to_send[n] = {};

    std::unique_ptr<mock_network_api> capi = std::make_unique<mock_network_api>();
    mock_network_api& capi_ref = *capi;
    connection_view_t conn_view;

    EXPECT_CALL(capi_ref, is_healthy()).Times(n + 1).WillRepeatedly(Return(true));
    EXPECT_CALL(capi_ref, recv(recv_message, _)).Times(n).WillRepeatedly(Return(8));
    EXPECT_CALL(capi_ref, send(_)).Times(n).WillRepeatedly(Return(8));

    client_t client(std::move(capi));

    for (int i = 0; i < n; i++) {
        EXPECT_EQ(client.send(messages_to_send[i]), 8);
        EXPECT_EQ(client.receive(recv_message, conn_view), 8);
        EXPECT_EQ(std::string(recv_message), messages_to_send[i]);
        EXPECT_EQ(client.is_healthy(), true);
    }
}
