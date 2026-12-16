#include <iostream>
#include <algorithm>
#include <poll.h>
#include <cstdint>
#include <vector>
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
#include <fcntl.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <memory>
#include <cstdlib>
#include <cstdio>
#include "ring_buffer.h"
using namespace std;

const size_t BUFFER_CAPACITY = 8192;
const size_t MAX_MESSAGE_SIZE = BUFFER_CAPACITY - 4;

bool transfer(ring_buffer& input, ring_buffer& output) {
    while(true) {
        if (input.get_size() < 4)
            break;
        unsigned char header[4];
        if (!input.peek(header, 4))
            return false;
        uint32_t len = (uint32_t)header[0] | ((uint32_t)header[1] << 8) | ((uint32_t)header[2] << 16) | ((uint32_t)header[3] << 24);
        if (len > MAX_MESSAGE_SIZE) {
            cerr << "Message too large\n";
            return false;
        }
        if (input.get_size() < len + 4)
            break;
        if (output.available_space() < 4 + len)
            break;
        vector<unsigned char> payload(len);
        if (len > 0 && !input.peek(payload.data(), len, 4))
            return false;
        if (!output.push(header, 4))
            return false;
        if (len > 0 && !output.push(payload.data(), len))
            return false;
        if (!input.pop(len + 4))
            return false;
    }
    return true;
}

bool receive(int client_fd, ring_buffer& received, ring_buffer& send) {
    unsigned char temp[1024];
    while (true) {
        size_t available = received.available_space();
        if (available == 0)
            break;
        size_t x = min(available, sizeof(temp));
        ssize_t n = recv(client_fd, temp, x, 0);
        if (n > 0) {
            if (!received.push(temp, n))
                return false;
            if (!transfer(received, send))
                return false;
        }
        else if (n == 0) {
            return false;
        }
        else {
            if (errno == EINTR)
                continue;
            if (errno == EAGAIN || errno == EWOULDBLOCK)
                break;
            return false;
        }
    }
    return true;
}

bool send_data(int client_fd, ring_buffer& output) {
    unsigned char temp[1024];
    while (!output.isEmpty()) {
        size_t size = output.get_size();
        if (size > sizeof(temp))
            size = sizeof(temp);
        if (!output.peek(temp, size))
            return false;
        ssize_t n = send(client_fd, temp, size, MSG_NOSIGNAL);
        if (n > 0) {
            if (!output.pop(n))
                return false;
        }
        else if (n == -1) {
            if (errno == EINTR)
                continue;
            if (errno == EAGAIN || errno == EWOULDBLOCK)
                break;
            return false;
        }
        else {
            return false;
        }
    }
    return true;
}

struct Client {
    int fd;
    ring_buffer input;
    ring_buffer output;
    bool m;
    Client(int socket_fd) : fd(socket_fd), input(BUFFER_CAPACITY), output(BUFFER_CAPACITY), m(false) {}
};

bool non_b(int descriptor) {
    int flags = fcntl(descriptor, F_GETFL, 0);
    if (flags == -1)
        return false;
    if (fcntl(descriptor, F_SETFL, flags | O_NONBLOCK) == -1)
        return false;
    return true;
}

int main() {
    int socket_descriptor = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_descriptor == -1) {
        perror("Couldn't create socket");
        return 1;
    }
    int setting_value = 1;
    if (setsockopt(socket_descriptor, SOL_SOCKET, SO_REUSEADDR, &setting_value, sizeof(setting_value)) == -1) {
        perror("setsocketopt failed");
        close(socket_descriptor);
        return 1;
    }
    sockaddr_in s{};
    s.sin_family = AF_INET;
    s.sin_port = htons(1234);
    s.sin_addr.s_addr = INADDR_ANY;
    if (!non_b(socket_descriptor)) {
        perror("Socket is NOT non-blocking");
        close(socket_descriptor);
        return 1;
    }
    if (bind(socket_descriptor, (struct sockaddr*)&s, sizeof(s)) == -1) {
        perror("Couldn't bind");
        close(socket_descriptor);
        return 1;
    }
    if (listen(socket_descriptor, 10) == -1) {
        perror("listen failed");
        close(socket_descriptor);
        return 1;
    }
    vector<unique_ptr<Client>> clients;
    while(true) {
        vector<pollfd> fd;
        fd.push_back({socket_descriptor, POLLIN, 0});
        for (auto &client : clients) {
            short events = 0;
            if (!client->m && client->input.available_space() > 0)
                events |= POLLIN;
            if(!client->output.isEmpty())
                events |= POLLOUT;
            fd.push_back({client->fd, events, 0});
        }
        int p = poll(fd.data(), fd.size(), -1);
        if (p < 0) {
            if (errno == EINTR)
                continue;
            perror("poll failed");
            break;
        }
        if (fd[0].revents & POLLIN) {
            while(true) {
                sockaddr_in client_address {};
                socklen_t len = sizeof(client_address);
                int client_descriptor = accept(socket_descriptor, (struct sockaddr*)&client_address, &len);
                if (client_descriptor < 0) {
                    if (errno == EINTR)
                        continue;
                    if (errno == EAGAIN || errno == EWOULDBLOCK)
                        break;
                    perror("accept failed");
                    break;
                }
                if (!non_b(client_descriptor)) {
                    close(client_descriptor);
                    continue;
                }
                clients.push_back(make_unique<Client>(client_descriptor));
            }
        }
        vector<bool> d(clients.size(), 0);
        for (size_t i = 0; i < fd.size() - 1; i++) {
            short events = fd[i + 1].revents;
            if (events & (POLLERR | POLLNVAL)) {
                d[i] = true;
                continue;
            }
            if (events & (POLLIN | POLLHUP)) {
                if (!receive(clients[i]->fd, clients[i]->input, clients[i]->output)) {
                    d[i] = true;
                    continue;
                }
            }
            if (events & POLLOUT) {
                if (!send_data(clients[i]->fd, clients[i]->output)) {
                    d[i] = true;
                    continue;
                }
            }
            if (!transfer(clients[i]->input, clients[i]->output)) {
                    d[i] = true;
                    continue;
            }
            clients[i]->m = (clients[i]->input.available_space() == 0);
        }
        for (int i = (int)clients.size() - 1; i >= 0; i--) {
            if (d[i]) {
                close(clients[i]->fd);
                clients.erase(clients.begin() + i);
            }
        }
    }
    for (auto& client : clients)
        close(client->fd);
    close(socket_descriptor);
    return 0;
}
